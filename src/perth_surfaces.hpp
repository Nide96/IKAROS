#pragma once
#include "perth_materials.hpp"
#include "paris_rameaux.hpp"
#include "hardware.hpp"
#include "paris_traffic.hpp"

namespace ik {
// Mesa 22 llvmpipe can stall for minutes when filtering the city texture arrays.
// Keep mipmaps and trilinear filtering on CPU renderers, including the map check.
inline bool cityAnisotropy() {
    const auto *gpu = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
    return gpu && !softwareRenderer(gpu) &&
           (epoxy_has_gl_extension("GL_EXT_texture_filter_anisotropic") ||
            epoxy_has_gl_extension("GL_ARB_texture_filter_anisotropic"));
}

struct CitySurfaces {
    StreetMap streets;
    AerialMap air;
    TileMargin<8> roadMargin;
    TileMargin<4> airMargin;
    int hits = 0, misses = 0, copies = 0;
    bool warming = false, copySupported = false;
    GLuint roadReserve = 0, airReserve = 0;
    GLuint aerial = 0;
    GLuint surfaces = 0, roads = 0;
    bool enabled = true;
    int originX = -100, originZ = -100;
    void init(bool paris = false) {
        streets.open(paris ? "assets/paris/streets.iks" : "assets/perth/streets.iks");
        if (paris) {
            copySupported = epoxy_gl_version() >= 43 || epoxy_has_gl_extension("GL_ARB_copy_image");
            air.open("assets/paris/ortho.ikt");
            glGenTextures(1, &aerial);
            bindTexture(aerial, 9);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 4 * air.side, 4 * air.side, 0, GL_RGB, GL_UNSIGNED_BYTE,
                         nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            if (cityAnisotropy()) {
                GLfloat limit = 1.f;
                glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &limit);
                glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(limit, 4.f));
            }
        }
        SurfaceMaps maps;
        int layers = 2 * maps.layers;
        if (!paris) {
            // Same premultiplied leaf and twig masks as the Vulkan renderer.
            constexpr size_t stride = SurfaceMaps::pixels * 4;
            maps.data.resize((layers + 3) * stride);
            parisRameaux(maps.data.data() + layers * stride, maps.side);
            layers += 3;
        }
        layers = maps.appendShops(layers);
        glGenTextures(1, &surfaces);
        glActiveTexture(GL_TEXTURE14);
        glBindTexture(GL_TEXTURE_2D_ARRAY, surfaces);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, maps.side, maps.side, layers, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, maps.data.data());
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
        if (cityAnisotropy()) {
            GLfloat limit = 1.f;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &limit);
            glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(limit, 2.f));
        }
        glGenTextures(1, &roads);
        bindTexture(roads, 15);
        int size = (paris ? 8 : 4) * streets.side;
        glTexImage2D(GL_TEXTURE_2D, 0, paris ? GL_RGBA8 : GL_RGBA16F, size, size, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    }
    // Stage at most one tile per frame. Use a separate layer so a change of
    // neighbourhood never overwrites a road or aerial tile still on screen.
    bool stage(auto &archive, auto &margin, GLuint &reserve, GLenum format) {
        if (!copySupported)
            return margin.prepareOne(archive);
        auto *tile = margin.nextTile();
        if (!tile)
            return false;
        auto *pixels = archive.read(tile->x, tile->z);
        glActiveTexture(GL_TEXTURE9);
        if (!reserve) {
            glGenTextures(1, &reserve);
            glBindTexture(GL_TEXTURE_2D_ARRAY, reserve);
            glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, format == GL_RGB ? GL_RGB8 : GL_RGBA8, archive.side,
                         archive.side, margin.capacity, 0, format, GL_UNSIGNED_BYTE, nullptr);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        } else
            glBindTexture(GL_TEXTURE_2D_ARRAY, reserve);
        tile->layer = margin.freeLayer();
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, tile->layer, archive.side, archive.side, 1, format,
                        GL_UNSIGNED_BYTE, pixels);
        return true;
    }
    void clearMargin() {
        if (!warming)
            return;
        roadMargin = {};
        airMargin = {};
        glDeleteTextures(1, &roadReserve);
        glDeleteTextures(1, &airReserve);
        roadReserve = airReserve = 0;
        warming = false;
    }
    // Two toroidal caches centred on the same geographic tile. Keep a margin
    // of 3.5 road tiles and 1.5 aerial tiles before the first missing sample.
    void update(F eye, bool paris, bool anticipate) {
        hits = misses = copies = 0;
        if (!surfaces)
            init(paris);
        float pitch = paris ? 256.f : streets.metres;
        int x = int(floor(eye.x / pitch + (paris ? 8.5f : 16.5f)));
        int z = int(floor(eye.z / pitch + 16.5f));
        // Do this only once per frame, outside the two drawing passes. On a
        // cache miss (cold start, teleport) always load the correct map now.
        if (x == originX && z == originZ && anticipate == warming) {
            if (warming && !stage(air, airMargin, airReserve, GL_RGB))
                stage(streets, roadMargin, roadReserve, GL_RGBA);
            return;
        }
        auto fill = [&](auto &archive, auto &margin, int count, GLenum format, GLuint reserve, GLuint atlas) {
            int half = count / 2;
            for (int j = z - half; j < z + half; ++j)
                for (int i = x - half; i < x + half; ++i) {
                    if (i >= originX - half && i < originX + half && j >= originZ - half &&
                        j < originZ + half)
                        continue;
                    int dx = (i & (count - 1)) * archive.side, dz = (j & (count - 1)) * archive.side;
                    auto *tile = margin.ready(i, j);
                    if (tile && tile->layer >= 0) {
                        glCopyImageSubData(reserve, GL_TEXTURE_2D_ARRAY, 0, 0, 0, tile->layer, atlas,
                                           GL_TEXTURE_2D, 0, dx, dz, 0, archive.side, archive.side, 1);
                        ++hits;
                        ++copies;
                        continue;
                    }
                    auto pixels =
                        tile ? tile->pixels.data() : archive.readClamped(i, j);
                    tile ? ++hits : ++misses;
                    glTexSubImage2D(GL_TEXTURE_2D, 0, dx, dz, archive.side, archive.side, format,
                                    GL_UNSIGNED_BYTE, pixels);
                }
        };
        bindTexture(roads, 15);
        fill(streets, roadMargin, paris ? 8 : 4, GL_RGBA, roadReserve, roads);
        if (paris) {
            bindTexture(aerial, 9);
            fill(air, airMargin, 4, GL_RGB, airReserve, aerial);
            if (hits || misses)
                glGenerateMipmap(GL_TEXTURE_2D);
        }
        if (anticipate) {
            warming = true;
            roadMargin.center(x, z, true);
            airMargin.center(x, z, true);
        } else
            clearMargin();
        originX = x;
        originZ = z;
    }
    // Short, oriented contact shadows follow moving traffic, even between
    // rebuilds of the static shadow map. Only nearby cars affect the ground.
    static void traffic(const Shader &program, F eye, double elapsed, bool paris = false) {
        std::array<glm::vec4, 12> nearby;
        std::array<float, 12> distances;
        int n = 0;
        roadTraffic(paris).visit(eye, elapsed, 75.f, [&](const ParisTraffic::Pose &car, float d) {
            if (car.parked)
                return;
            F center = car.position;
            // File order follows the road network, not distance from the FPV
            // lens. Never drop the car under the drone in dense traffic.
            int slot = n;
            if (n == int(nearby.size())) {
                slot = int(std::max_element(distances.begin(), distances.end()) - distances.begin());
                if (distances[slot] <= d)
                    return;
            } else
                ++n;
            nearby[slot] = {center.x, center.z, car.axis.x, car.axis.z};
            distances[slot] = d;
        });
        program.set("cars", n);
        if (n)
            glUniform4fv(program.loc("contact[0]"), n, glm::value_ptr(nearby[0]));
    }
    void bind(const Shader &program, bool active) const {
        program.set("materialPass", int(active));
        program.set("materials", 14);
        program.set("streets", 15);
        if (active) {
            glActiveTexture(GL_TEXTURE14);
            glBindTexture(GL_TEXTURE_2D_ARRAY, surfaces);
            bindTexture(roads, 15);
        }
    }
};

// All dimensions below are in metres. Use the same coordinates on both sides
// of sector boundaries, independent of the aircraft or the shadow camera.
constexpr char surfaceFS[] = R"GL(
uniform sampler2DArray materials;
uniform sampler2D streets;
uniform int materialPass,cars,paris;
uniform vec4 contact[12];
float noise21(vec2 p);
vec4 layer(vec2 p,float m) {
    return texture(materials,vec3(p,m));
}
vec2 slope(vec2 p,float m) {
    return (layer(p,m+8.).rg-vec2(128./255.))*2.;
}
float band(float x,float halfWidth,float aa) {
    float a=max(aa,.0001);
    return clamp((halfWidth+a-abs(x))/(2.*a),0.,min(1.,halfWidth/a));
}
// Use the same continuous forecast as the later rain and snow overlays.
// The two renderers bind it differently. Perth keeps its original palette.
float parisDryStone() {
#ifdef IK_PBR
    vec2 precipitation=options.zw;
#else
    vec2 precipitation=climate;
#endif
    return paris==1 ? clamp(1.-precipitation.x-precipitation.y,0.,1.) : 0.;
}
// The height texture doubles as colour grain. Keep recesses and joints,
// but limit the extra light on raised grains before applying sunlight.
float stoneGrain(float gain,float dry) {
    return gain-(.48*dry)*max(gain-1.,0.);
}
// Shared by the two city renderers. Position is in metres, UV runs down
// the shop window. The sign, near stock and back wall have separate planes.
float stripeCoverage(float x,float width,float footprint);
vec3 streetFront(vec3 lit,vec2 coord,int mat,int tag,vec3 p,vec3 n,vec3 ray,float dist,int day,inout float gloss) {
    float width=max(.0001,fwidth(coord.x));
    float height=max(.0001,fwidth(coord.y));
    vec3 gold=vec3(1.,.773,.428);
    vec3 sky=mix(vec3(.29,.375,.412),vec3(.71,.782,.858),smoothstep(-.22,.46,ray.y));
    if(day==2)sky*=.36;
    float shine=pow(1.-clamp(-dot(n,ray),0.,1.),3.);
    float fine=1.-smoothstep(27.,64.,dist);
    if(mat==47) {
#ifdef IK_RIVOLI
        // Include both neighbouring stripes once the period is subpixel.
        float between=stripeCoverage(coord.x*15.-.5,.464,width*15.);
#else
        float between=band(fract(coord.x*15.)-.5,.232,width*15.);
#endif
        float trim=band(coord.y-.89,.015,height);
        float thread=cos(coord.x*942.)*(1.-smoothstep(.0008,.0033,width));
        float amount=tag%3==0?.23:.76;
        vec3 cloth=mix(lit,vec3(.91,.814,.627)*(day==2?.59:.93),amount*between);
        return mix(cloth*(.84+.16*coord.y+.029*thread),gold*.81,.82*trim);
    }
    if(mat==49) {
        gloss=.55;
#ifdef IK_RIVOLI
        // A 26 mm handle becomes a single pixel sooner in a side view.
        // Keep its diffuse colour, taper the small polished highlight.
        float resolved=1.-smoothstep(.013,.052,length(fwidth(p)));
        return lit*(1.12+.32*shine*resolved)+gold*(.117+.143*resolved);
#else
        return lit*(1.12+.32*shine)+.26*gold;
#endif
    }
    if(mat==48 || mat==46) {
        vec2 plane=vec2(dot(p.xz,vec2(n.z,-n.x)),-p.y);
#ifdef IK_RIVOLI
        bool sill=mat==48 && coord.y>1.5;
        if(sill)plane=plane.yx;
#endif
        float grain=0.;
        if(materialPass==1 && fine>.001) {
#ifdef IK_RIVOLI
            if(paris==1 && textureSize(rivoliMaps,0).x==1024)
                grain=texture(rivoliMaps,vec3((mat==46?plane.yx:plane)*vec2(1.38,.67),1.)).r-.502;
            else
#endif
                grain=layer((mat==46?plane.yx:plane)*vec2(1.84,.63),7.).a-.51;
        }
        gloss=.13;
        lit=lit*(.96+fine*grain*.81)+.059*shine*sky;
#ifdef IK_RIVOLI
        if(sill && fine>.001)
            return mix(lit,rvKickboard(lit,gold*(day==2?.39:.67),coord,3.),fine);
#endif
        if(mat==48)return lit;
    }
    if(materialPass==0 || dist>99.)return lit;
    int slices=textureSize(materials,0).z;
    if(slices<21)return lit;
    float slice=float(slices-5+tag/8);
    if(mat==46) {
        vec2 span=vec2(.497,.0605);
        vec2 q=(coord-vec2(.5,.485))*vec2(1.18,1.52)+.5;
        vec2 label=vec2(.0015+.5*float(tag%2),paris==1?0.:.0605)+span*clamp(q,0.,1.);
        vec4 glyph=textureGrad(materials,vec3(label,slice),dFdx(q)*span,dFdy(q)*span);
        float ink=band(q.x-.5,.478,width)*band(q.y-.5,.46,height)*(1.-smoothstep(39.,92.,dist));
#ifdef IK_RIVOLI
        // Two columns and two languages share one atlas. Fade only the
        // name once the pixel footprint spans a large part of that cell.
        ink*=1.-smoothstep(.085,.29,max(1.18*width,1.52*height));
#endif
        vec2 rose=(abs(coord-.5)-vec2(.438,0.))*vec2(6.51,1.);
        float dotSize=abs(rose.x)+abs(rose.y);
        vec3 enamel=mix(lit,gold*.94,band(dotSize,.042,6.*width));
        // One independent sign per channel and column. The shop name
        // stays fixed when the camera or time of day changes.
        return mix(enamel,vec3(1.,.863,.568)*(day==2?1.19:1.),glyph[(tag%8)/2]*ink);
    }
    // Clip the oblique ray before sampling the edge of a neighbouring shop.
    vec2 shift=vec2(dot(ray.xz,vec2(n.z,-n.x)),-ray.y)*vec2(.342,.607)/max(.18,-dot(n,ray));
    vec2 stop=(.5-sign(shift)*(coord-.5))/max(abs(shift),vec2(.0001));
    float reach=clamp(min(stop.x,stop.y),0.,1.);
    vec2 back=coord+shift*reach;
    vec2 scale=vec2(.961,.561);
    // Shift by entire bays, keeping the lettering on the menu readable.
    // Derivatives come from the continuous projection, never from fract.
    vec2 bay=vec2(fract(back.x+.25*float(tag%4)),clamp(back.y,0.,1.));
    vec2 uv=vec2(.0195,.138)+bay*scale;
    vec2 grad=coord+shift;
    vec3 room=textureGrad(materials,vec3(uv,slice),dFdx(grad)*scale,dFdy(grad)*scale).rgb;
    vec3 jamb=mix(vec3(.199,.105,.052),vec3(.351,.213,.086),reach);
    room=mix(jamb,room,smoothstep(.92,1.,reach));
    vec2 show=coord+shift*min(reach,.19);
    if((tag&4)!=0)show.x=1.-show.x;
    vec2 shelf=vec2(show.x,(show.y-.42)*2.65);
    vec2 display=vec2(.02,.728)+clamp(shelf,0.,1.)*vec2(.96,.256);
    vec4 stock=textureGrad(materials,vec3(display,slice),dFdx(shelf)*vec2(.96,.256),dFdy(shelf)*vec2(.96,.256));
    float mask=band(shelf.y-.5,.485,2.65*height)*smoothstep(.16,.19,reach);
    mask*=1.-band(show.x-.5,.148,width);
    room=room*(1.-mask*stock.a)+mask*stock.rgb;
    room*=(day==2?1.11:.93)*mix(vec3(1.034,.93,.865),vec3(.895,.99,1.08),float(tag%3)*.5);
    float post=band(coord.x-.5,.005,width);
    float glass=band(coord.y-.49,.478,height)*(1.-post);
    float rail=band(coord.y-.262,.004,height);
    vec3 interior=mix(room,sky,clamp(.142+.54*shine,.093,.78));
    gloss=(.2+.49*shine)*glass;
    return mix(lit,mix(interior,gold*.69,.87*rail),glass*(1.-smoothstep(55.,99.,dist)));
}
// Integrate a periodic stripe over the pixel, including fractional periods.
// Drop the integer part first to retain precision kilometres from the origin.
float stripeCoverage(float x,float width,float footprint) {
    float w=clamp(footprint,.0002,16.);
    vec2 e=fract(x)+width*.5+vec2(-.5,.5)*w;
    vec2 area=floor(e)*width+min(fract(e),vec2(width));
    return clamp((area.y-area.x)/w,0.,1.);
}
float slab(vec2 p,vec2 size,float width,float aa) {
    vec2 inset=abs(fract(p/size+.5)-.5)*size;
    return band(min(inset.x,inset.y),width,aa);
}
// In Paris a unit of R represents 6.25 cm. Rounding the result of a
// hardware RGBA8 lookup can move a 12 cm line by half its width. Interpolate
// the four source samples in float instead, even across a rolling atlas seam.
vec4 parisRoad(vec2 p,out vec2 across,out float axisConfidence) {
    vec2 grid=p-.5;
    ivec2 cell=ivec2(floor(grid)), wrap=textureSize(streets,0)-1;
    vec2 t=fract(grid);
    vec4 a=texelFetch(streets,cell&wrap,0)*255.;
    vec4 b=texelFetch(streets,(cell+ivec2(1,0))&wrap,0)*255.;
    vec4 c=texelFetch(streets,(cell+ivec2(0,1))&wrap,0)*255.;
    vec4 d=texelFetch(streets,(cell+ivec2(1,1))&wrap,0)*255.;
    vec4 r=mix(mix(a,b,t.x),mix(c,d,t.x),t.y);
    // On a straight segment the offset gradient is the projection onto
    // the road normal. Ignore its tangential quantisation error. Suppress
    // invented wheel tracks between unrelated segments at intersections.
    vec2 dx=((b.gb-a.gb)+(d.gb-c.gb))/32.;
    vec2 dz=((c.gb-a.gb)+(d.gb-b.gb))/32.;
    across=dot(dx,dx)>dot(dz,dz)?dx:dz;
    float len=length(across);
    across/=max(len,.001);
    axisConfidence=smoothstep(.24,.57,len)*(1.-smoothstep(1.21,1.83,len));
    // At a narrow median the samples belong to opposite kerbs. Project both
    // onto their common normal instead of interpolating through that crease.
    // The difference cancels the quantisation bias of the offset channels.
    // Values below 43 use GB for trees and walls, not distances.
    if(len>1.3 && abs(r.r-64.)<16. && min(min(a.r,b.r),min(c.r,d.r))>=43.) {
        vec4 side=sign(vec4(dot(a.gb-126.,across),dot(b.gb-126.,across),
                            dot(c.gb-126.,across),dot(d.gb-126.,across)));
        vec4 delta=dot(t,across)-vec4(0.,across.x,across.y,across.x+across.y);
        vec4 plane=vec4(a.r,b.r,c.r,d.r)-16.*side*delta;
        float e=max(max(plane.x,plane.y),max(plane.z,plane.w));
        r.r-=max(0.,r.r-e)*smoothstep(1.3,1.8,len)*(1.-smoothstep(10.,16.,abs(r.r-64.)));
    }
    return r;
}
// Use the existing mip-filtered samples for both cities and the surveyed
// stretch of Rivoli. Edge is positive on the carriageway, in metres.
void streetFinish(inout vec3 road,inout vec3 sidewalk,float edge,float aa,
                  float grit,float grain,float wear,float patina,float paint,float dist,float footprint) {
    float close=1.-smoothstep(42.,75.,dist);
    float fine=close*(1.-smoothstep(.028,.16,footprint));
    // The stone flecks showing through tar and the voids in the paint
    // share the aggregate underneath. Keep large stains when grit recedes.
    float aggregate=grit-.028;
    float age=wear-.028;
    float exposed=smoothstep(.026,.21,-aggregate-.55*age);
    road*=1.+fine*(.49*aggregate*(1.-paint)-paint*(.034+.21*exposed));
    road+=close*age*vec3(.081,.042,.016)*(1.-paint);
    // A dressed stone lip catches the light above the dark contact line.
    // The drainage strip collects warmer dust in irregular patches.
    float lip=band(edge+.047,.028,aa);
    float contactLine=band(edge-.035,.039,aa);
    float channel=band(edge-.145,.109,aa);
    float dust=clamp(.42+3.1*patina-1.6*age,0.,1.);
    road*=1.-close*(.41*contactLine+.12*channel);
    road+=close*channel*dust*vec3(.114,.083,.051);
    sidewalk*=1.+close*(.15*lip-.16*band(edge+.246,.016,aa))+.48*fine*grain;
    sidewalk+=close*patina*vec3(.14,.062,.015);
}
// The avenue is cut into the original terrain by paris_champs_sol.py.
// Work in metres along/across the Arc--Concorde axis. Use each street's
// local transverse coordinate for zebras, including the oblique side roads.
vec3 champsSurface(int zone,vec2 p,float transverse,float chip,float paving,
                   float patch,float wear,vec4 grass,out float paint,out float ruts) {
    vec2 delta=p-vec2(392.22036,-1881.3108);
    vec2 axis=vec2(.89684878,.44233728);
    vec2 q=vec2(dot(delta,axis),dot(delta,vec2(-axis.y,axis.x)));
    vec2 span=fwidth(q);
    float s=q.x,t=abs(q.y);
    float aa=clamp(.6*span.y,.015,1.8);
    float zebra=stripeCoverage(transverse, .50, fwidth(transverse));
    float fine=1.-smoothstep(.056,.25,max(span.x,span.y));
    float dust=chip-.31, grit=paving-.69;
    float dry=parisDryStone();
    paint=0.;
    ruts=0.;
    if(zone==205) return vec3(.33,.438,.194)*(.96+.8*(grass.a-.42)+.64*patch);
    if(zone==204) {
        vec3 gravel=vec3(.703,.645,.53)-dry*vec3(.072,.081,.075);
        return gravel*stoneGrain(.98+1.16*dust+grit+patch,dry);
    }
    if(zone==209) return vec3(.152,.163,.175)*(1.+.73*grit+.29*patch);
    if(zone==203||zone==206||zone==207) {
        bool lip=zone!=203;
        vec2 stepSize=lip?vec2(1.13,.34):vec2(.92,.51);
        vec2 uv=q/stepSize;
        vec2 pixel=span/stepSize;
        float offset=.5*mod(floor(uv.y),2.)*(1.-smoothstep(.4,1.,pixel.y));
        float a=stripeCoverage(uv.x+offset,.016/stepSize.x,pixel.x);
        float b=stripeCoverage(uv.y,.016/stepSize.y,pixel.y);
        float seam=a+b-a*b;
        float inlay=lip?0.:max(band(t-18.10,.18,aa),band(t-23.35,.18,aa));
        vec3 stone=lip?vec3(.69,.66,.602):vec3(.552,.542,.527);
        stone-=dry*(lip?vec3(.08,.091,.099):vec3(.035,.047,.061));
        return stone*(stoneGrain(1.+1.06*grit+.71*patch+.54*dust,dry)-.27*inlay-.35*seam);
    }
    if(zone==208) {
        paint=.82*band(q.y+21.05,.053,aa)*stripeCoverage(s/5.,.45,span.x/5.);
        return mix(vec3(.197,.21,.217)*(1.+dust+patch),vec3(.77,.74,.66),paint);
    }
    // Dark setts with alternating courses and pale worn tops. The joint
    // filter tends to its area average at shallow FPV viewing angles.
    vec2 uv=q/vec2(.156,.225);
    float shift=.5*mod(floor(uv.x),2.);
    float joint=stripeCoverage(uv.x,.057,span.x/.156);
    float jointB=stripeCoverage(uv.y+shift,.044,span.y/.225);
    float seam=mix(.098,joint+jointB-joint*jointB,fine);
    vec2 centre=q-vec2(1228.35,-.07);
    float radius=length(centre);
    float way=smoothstep(29.,34.,abs(centre.x))*(1.-smoothstep(13.45,14.,t));
    float track=band(t-12.47,1.015,aa)*way;
    float lane=abs(mod(t+1.82,3.64)-1.82);
    ruts=(1.-smoothstep(.115,.47+aa,abs(lane-.93)))*way*(1.-track);
    float dash=stripeCoverage(s/13.,.232,span.x/13.);
    float line=max(band(t,.074,aa),band(lane,.053,aa)*dash);
    float bus=band(t-7.28,.116,aa)*smoothstep(1260.,1265.,s);
    float edge=band(t-11.06,.075,aa);
    paint=max(edge,max(bus,line))*way;
    // The central disc is painted flush. Preserve the six approaches.
    float ringAA=clamp(.58*fwidth(radius),.026,2.);
    float hatch=stripeCoverage((centre.x-.37*centre.y)/1.21,.49,(span.x+.37*span.y)/1.21);
    paint=max(paint,max(band(radius-4.77,.112,ringAA),hatch*(1.-smoothstep(4.44-ringAA,4.44+ringAA,radius))));
    if(zone==202) paint=zebra;
    paint*=1.-smoothstep(.76,2.4,max(span.x,span.y));
    vec3 surface=mix(vec3(.290,.287,.28),vec3(.33,.318,.293),track);
    surface*=1.+.84*dust+.51*grit+.61*wear+.68*patch-.29*seam-.137*ruts;
    return mix(surface,vec3(.845,.829,.769)*(.935+.64*dust+wear),.9*paint);
}
// The survey stops at the two portals. Light the vaulted passage in
// metric tunnel coordinates so the strips also work in the shadow of
// the roundabout and do not require a set of dynamic point lights.
vec3 etoileBore(int tag,vec2 coord,vec3 base,vec3 lit) {
    vec2 f=max(fwidth(coord),vec2(.002));
    float pool=.5+.5*cos(coord.x*.897598);
    float stripe=abs(coord.y);
    float light=.27+.14*pool;
    vec3 fill=vec3(1.,.884,.727);
    vec3 colour=base*fill*light+lit*.23;
    if(tag==226) {
        float dash=stripeCoverage(coord.x*.25,.53,f.x*.25);
        float mark=band(stripe,.067,f.y*.61)*dash;
        colour+=vec3(.39,.358,.294)*mark;
        colour+=.07*fill*pool*band(stripe-2.42,.54,f.y+.47);
    } else if(tag==227) {
        float joint=max(stripeCoverage(coord.x/1.125,.016,f.x/1.125),
                        stripeCoverage(coord.y/.34,.043,f.y/.34));
        colour*=1.-.26*joint-.36*(1.-smoothstep(.07,.62,coord.y));
        colour=mix(colour,vec3(.047,.178,.208),band(coord.y-.86,.121,.61*f.y));
        colour+=vec3(.36,.271,.093)*band(coord.y-1.08,.032,.61*f.y);
    } else {
        float lamps=stripeCoverage(coord.x/7.,.38,f.x/7.);
        float tube=band(stripe-2.42,.087,f.y*.62);
        colour+=fill*lamps*(2.45*tube+.31*band(stripe-2.42,.29,f.y+.28));
    }
    return colour;
}
vec3 streetSurface(vec3 base,vec2 p,vec3 viewDir,float dist,float lit,int quality,
                   inout float gloss,inout vec3 localLight,inout float carShade,int zone,float transverse) {
    float footprint=max(length(dFdx(p)),length(dFdy(p)));
    vec2 pavingSpan=fwidth(p);
    float aa=clamp(.67*footprint,.012,2.1);
    vec2 across=vec2(0.);
    float axisConfidence=1.;
    vec4 route=paris==1?parisRoad(p,across,axisConfidence):texture(streets,p/1950.)*255.;
    float edge=(route.r-64.)/16.;
    float lateral=paris==1?abs(dot(route.gb-126.,across))/16.:length((route.gb-128.)/16.);
    float kerbAA=clamp(max(.62*fwidth(edge),.13*footprint),.016,2.1);
    float confidence=axisConfidence*smoothstep(105.,206.,route.a);
    float around=1.-smoothstep(545.,715.,dist);
    float asphalt=smoothstep(-kerbAA,kerbAA,edge);
    float pavement=smoothstep(-1.72-kerbAA,-1.47+kerbAA,edge);
    // Away from the kerb, GB encodes proximity to walls and tree roots.
    vec2 proximity=route.gb*(1.-smoothstep(paris==1?-2.65:-2.,paris==1?-1.35:-.36,edge))*(around/255.);
    float lawn=smoothstep(.016,.073,base.g-.5*(base.r+base.b));
    lawn=max(lawn,.64*smoothstep(.045,.65,proximity.y));
    float reach=1.-smoothstep(210.,430.,dist);
    // Keep the road network, sidewalks and contact shading after stone,
    // grass and paint grain have fallen below the pixel footprint.
    float micro=1.-smoothstep(42.,116.,dist);
    vec2 chipUV=p*.74;
    vec2 pavingUV=p*.289;
    vec2 turfUV=mat2(.8,.6,-.6,.8)*p*.50;
    float chip=.31, paving=.69, patch=0., tufts=0., wear=0.;
    vec4 grass=vec4(.38,.451,.19,.42);
    if(dist<116.){
        chip=mix(chip,layer(chipUV,0.).a,micro);
        paving=mix(paving,layer(pavingUV,1.).a,micro);
        grass=mix(grass,layer(turfUV,2.),micro);
        // Larger patches keep the three repeating detail maps from lining up.
        patch=(layer(p*.036,1.).a-.69)*micro;
        tufts=(layer(p*.073,2.).a-.42)*micro;
        wear=(layer(p*.096,0.).a-.31)*micro;
    }
    float dry=parisDryStone();
    vec3 slabs=base*stoneGrain(1.+(paving-.70)*1.6+patch*.65,dry);
    vec3 turf=mix(base,grass.rgb*vec3(1.,1.02,1.08),.45)*(.92+.84*(grass.a-.42));
    turf*=1.+tufts*.62+patch*.62;
    vec3 ground=mix(slabs,turf,lawn);
    ground=mix(base,ground,reach);
    ground*=1.-.49*proximity.x-.32*proximity.y;
    float kerb=band(edge+.13,.118,kerbAA);
    float gutter=band(edge-.105,.115,kerbAA);
    float gutterShade=band(edge-.08,.31,kerbAA);
    vec3 cement=vec3(.555,.534,.498)-dry*vec3(.035,.044,.051);
    vec3 concrete=mix(base,cement,paris==1?.91:.77)*stoneGrain(.97+1.28*(paving-.69)+patch,dry);
    // Integrate each direction independently, so a long grazing footprint
    // blurs the transverse joints without erasing seams along the flight.
    vec2 tile=vec2(1.42,.82);
    vec2 joint=.024/tile;
    if(dist<116. && pavement>0. && asphalt<1.){
        vec2 coverage=vec2(stripeCoverage(p.x/tile.x,joint.x,pavingSpan.x/tile.x),
                           stripeCoverage(p.y/tile.y,joint.y,pavingSpan.y/tile.y));
        joint=mix(joint,coverage,micro);
    }
    concrete*=1.-.33*(joint.x+joint.y-joint.x*joint.y)*(1.-kerb);
    concrete+=kerb*(.16-.08*dry+.065*patch);
    // Filter across a line separately from its length. At grazing angles a
    // pixel can span metres along a road and only centimetres across it.
    float span=abs(dot(across,dFdx(p)))+abs(dot(across,dFdy(p)));
    float laneAA=paris==1?clamp(max(.62*span,.13*footprint),.03,2.1):aa;
    float middle=band(lateral,.087,laneAA)*confidence*smoothstep(2.4,2.96,edge);
    float dash=stripeCoverage((p.x+p.y)/9.-.5,.314,fwidth(p.x+p.y)/9.);
    if(paris==1){
        float other=stripeCoverage((p.x-p.y)/9.-.5,.314,fwidth(p.x-p.y)/9.);
        dash=mix(dash,other,smoothstep(.22,.38,across.x*across.y));
    }
    float stripe=band(edge-.42,.06,kerbAA)*smoothstep(82.,156.,route.a);
    float paint=max(stripe,middle*dash)*(1.-smoothstep(.8,2.6,footprint));
    float ruts=band(lateral-1.,.165,aa+.22)+band(lateral-2.55,.18,aa+.22);
    ruts*=smoothstep(.58,1.38,edge);
    vec3 bitumen=vec3(.258,.261,.265)*(.965+1.05*(chip-.308)+.64*wear+.68*patch);
    bitumen*=1.-.24*ruts*confidence-.16*gutterShade-.28*gutter;
    float glint=pow(max(0.,dot(reflect(viewDir,vec3(0.,1.,0.)),solar)),32.);
#ifdef IK_PBR
    glint*=legacyWeight(dist);
#endif
    // Grade only the unpainted aggregate, before adding traffic markings.
    bitumen*=1.-.045*dry;
    bitumen+=vec3(.18,.123,.07)*lit*glint*(1.-.43*dry)*(.62+chip+.9*wear);
    bitumen=mix(bitumen,vec3(.84,.823,.747)*(.93+wear*1.5+(chip-.31)*.39),paint*.92);
    bool champs=paris==1 && zone>=201 && zone<=209;
    if(!champs && dist<75. && pavement>0.)
        streetFinish(bitumen,concrete,edge,kerbAA,chip-.31,paving-.69,wear,patch,paint,dist,footprint);
    vec3 road=mix(concrete,bitumen,asphalt);
    if(champs) {
        road=champsSurface(zone,p,transverse,chip,paving,patch,wear,grass,paint,ruts);
        pavement=1.;
        gutterShade=0.;
        asphalt=(zone<=202 || zone==208)?1.:0.;
        lawn=zone==205?1.:0.;
    }
    if(quality==1 && dist<75.){
#ifdef IK_PBR
        vec4 finish=mix(layer(pavingUV,9.),layer(turfUV,10.),lawn*(champs?1.:1.-pavement));
        surfaceDetail=mix(finish,layer(chipUV,8.),asphalt);
        vec2 bumps=(surfaceDetail.rg-128./255.)*2.*legacyWeight(dist);
#else
        vec2 bumps=mix(slope(pavingUV,1.),slope(turfUV,2.),lawn*(champs?1.:1.-pavement));
        bumps=mix(bumps,slope(chipUV,0.),asphalt);
#endif
        float relief=1.+(.16+.51*lit)*dot(bumps,solar.xz)*(1.-smoothstep(39.,75.,dist));
        ground*=relief;
        road*=relief;
    }
    vec3 result=mix(ground,road,pavement*around*(1.-smoothstep(1.8,5.,footprint)));
    if(lighting!=0 && dist<112.){
        float water=smoothstep(-.09,.046,wear-.28*patch+.045*gutterShade-.054*ruts);
        // Dry daylight in Paris. Reserve the full wet sheen for blue hour.
        if(paris==1 && lighting!=2)water*=.31+.14*gutterShade;
        float sheen=(lighting==2?.91:.58)*water*asphalt*micro*(1.-.65*paint);
        sheen*=1.-.38*dry*(1.-paint);
        float fresnel=pow(1.-clamp(-viewDir.y,0.,1.),3.);
        gloss=sheen*(.16+.37*fresnel)*(1.-smoothstep(.18,.94,footprint));
        result*=1.-.35*sheen;
        result+=vec3(.113,.173,.235)*gloss;
    }
    if(dist<75. && cars>0) {
        float shade=0.;
        vec3 lamps=vec3(0.);
        for(int i=0;i<cars;i++){
            vec2 r=p-contact[i].xy;
            vec2 t=contact[i].zw;
            vec2 q=vec2(dot(t,r),dot(vec2(t.y,-t.x),r));
            vec2 outside=max(abs(q)-vec2(1.61,.64),vec2(0.));
            vec2 wheel=abs(q)-vec2(1.33,.79);
            shade=max(shade,.85*(1.-smoothstep(.0,.68,dot(outside,outside)))+
                           .15*(1.-smoothstep(.0,.096,dot(wheel,wheel))));
            if(lighting==2 && abs(q.x)<17. && abs(q.y)<6.){
                float radius=.21+.235*max(0.,q.x);
                float lateral=abs(abs(q.y)-.66);
                float beams=smoothstep(1.85,3.54,q.x)*(1.-smoothstep(3.,16.,q.x));
                lamps+=vec3(.32,.33,.346)*beams*(1.-smoothstep(.0,radius,lateral));
                lamps+=vec3(.29,.021,.006)*exp(-1.9*abs(q.x+2.25)-2.4*lateral);
            }
        }
        float visible=1.-smoothstep(52.,72.,dist);
        carShade=1.-.76*shade*visible;
        // Headlights illuminate the road independently of the blue skylight.
        localLight+=lamps*visible*pavement*min(1.48,.29+result.g*3.5);
    }
    return result;
}
vec3 roofFinish(vec3 c,vec3 p,vec3 n,vec3 ray,float light,bool pitched,float dist) {
    float aa=.60*max(length(dFdx(p)),length(dFdy(p)));
    float clay=pitched && c.r>c.b+.078 ? 1.:0.;
    float metal=pitched?1.-clay:0.;
    vec2 side=length(n.xz)>.02 ? normalize(vec2(n.z,-n.x)) : vec2(.93,.36756);
    vec2 down=vec2(-side.y,side.x);
    vec2 r=vec2(dot(side,p.xz),dot(down,p.xz)/max(.4,abs(n.y)));
    vec2 st=pitched ? r/vec2(3.55,3.28) : r/3.62;
    float m=pitched ? mix(6.,4.,clay) : 1.;
    vec4 tile=layer(st,m);
    vec2 grad=vec2(0.);
    float stain=0.;
    if(dist<144.){
        float micro=1.-smoothstep(54.,144.,dist);
#ifdef IK_PBR
        surfaceDetail=layer(st,m+8.);
        grad=(surfaceDetail.rg-128./255.)*2.*micro;
        surfaceDetail.rg=(side*grad.x+down*grad.y)*.5+128./255.;
        surfaceMetal=.72*metal;
#else
        grad=slope(st,m)*micro;
#endif
        stain=(layer(r*.062,1.).a-.69)*micro;
    }
    vec2 bumps=side*grad.x+down*grad.y;
    vec3 N=normalize(n+vec3(bumps.x,0.,bumps.y)*.65);
    float diffuse=dot(N-n,solar);
    float glint=pow(max(0.,dot(reflect(ray,N),solar)),42.);
#ifdef IK_PBR
    glint*=legacyWeight(dist);
    diffuse*=legacyWeight(dist);
#endif
    if(pitched){
        vec3 zinc=mix(c,tile.rgb,.24)*(1.+1.82*(tile.a-.628));
        vec3 terra=mix(c,tile.rgb,.52)*(.91+1.2*(tile.a-.44));
        c=mix(zinc,terra,clay);
        c+=vec3(.34,.243,.16)*glint*light*(.21+metal);
    } else {
        vec2 panel=vec2(1.45,2.9);
        float seam=slab(r,panel,.015,aa);
        float lip=slab(r+.031,panel,.011,aa);
        float tint=noise21(floor(r/panel));
        c*=1.+1.78*(tile.a-.69)+.118*(tint-.5)*(1.-smoothstep(.17,.95,aa));
        c*=1.-.39*seam+.145*lip;
        c+=vec3(.052,.038,.023)*glint*light;
    }
    return c*(1.+stain*1.08+diffuse*(.33+.94*light));
}
vec3 wallFinish(vec3 c,vec2 wall,float brick,float light){
    vec2 st=wall*vec2(.276,-.29);
    float m=brick>.5 ? 5.:1.;
    vec4 t=layer(st,m);
#ifdef IK_PBR
    surfaceDetail=layer(st,m+8.);
    vec2 g=(surfaceDetail.rg-128./255.)*2.*legacyWeight(distance(eyeTime.xyz,pos));
#else
    vec2 g=slope(st,m);
#endif
    float stain=layer(wall*vec2(.22,-.052),1.).a-.69;
    float grey=t.a-mix(.69,.51,brick);
    vec3 stone=mix(c,t.rgb,.36*brick);
    return stone*(1.+grey*1.25+stain*.84+(.18+.52*light)*dot(g,vec2(.61,-.77)));
}
// Window reveal, spandrel, reflected skyline and room behind the outer glazing.
// The inner plane shifts with the eye, the masonry and frame remain anchored.
vec3 windowFinish(vec3 wall,vec3 glass,vec2 tile,vec2 aa,vec3 n,vec3 d,float lit,float random,float offices,float facing,bool office) {
    vec2 q=fract(tile)-.5;
    float near=1.-smoothstep(.075,.39,max(aa.x,aa.y));
    vec2 extent=office?vec2(.473,.437):vec2(.394,.324);
    vec2 w=extent-abs(q);
    vec2 border=smoothstep(-aa,aa,w);
    vec2 inside=smoothstep(-aa,aa,w-vec2(.024,.022));
    float opening=border.x*border.y;
    float pane=inside.x*inside.y;
    vec2 sight=vec2(dot(d,vec3(n.z,0.,-n.x)),d.y)/max(.34,abs(dot(n,d)));
    vec2 inner=q+.19*sight;
    float reveal=smoothstep(.28,.50,max(abs(inner.x),abs(inner.y)*1.24));
    float curtain=(1.-smoothstep(-.31,.37,inner.x))*.53;
    float blind=smoothstep(.22-.55*random,.24-.55*random,inner.y)*step(.38,offices);
    float slat=stripeCoverage(inner.y*22.-.5,.72,aa.y*39.);
    float column=band(inner.x-.18,.036,aa.x);
    vec3 room=mix(vec3(.062,.075,.092),vec3(.42,.33,.23),random*.45+curtain*.52);
    room*=1.-.48*reveal-.3*column;
    room+=vec3(.23,.209,.163)*blind*(.55+.45*slat);
    if(random>.928)room+=vec3(.86,.49,.185)*(1.-.63*reveal);
    vec3 r=reflect(d,n);
    float block=atan(r.x,-r.z)*9.;
    float roof=.35*noise21(vec2(floor(block),3.7))-.104;
    float city=(1.-smoothstep(roof-.026,roof+.026,r.y))*smoothstep(-.37,-.03,r.y);
    float horizon=smoothstep(-.08,.27,r.y);
    vec3 sky=mix(vec3(.171,.243,.314),glass,horizon*.58+.42);
    sky=mix(sky,vec3(.128,.194,.244)*(.67+.33*offices),city*.66);
    vec3 window=mix(room,sky,clamp(.41+.36*facing+.17*lit,.0,.93));
    window*=1.-.27*band(q.x,.011,aa.x)*near;
    window*=1.-.39*(1.-smoothstep(.023,.081,w.y))*step(.0,q.y)*near;
    float sill=band(q.y+extent.y+.024,.017,aa.y)*border.x;
    float lintel=band(q.y-extent.y-.019,.023,aa.y)*border.x;
    wall*=1.+near*(sill*.35-lintel*.36);
    vec3 frame=vec3(.137,.157,.181)*(.72+.48*lit);
    vec3 result=mix(mix(wall,frame,opening),window,pane);
    return mix(mix(wall,glass,office?.76:.51),result,near);
}
)GL";
} // namespace ik
