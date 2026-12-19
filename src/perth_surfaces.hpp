#pragma once
#include "perth_materials.hpp"
#include "hardware.hpp"

namespace ik {
// Mesa 22 llvmpipe can stall for minutes when filtering the city texture arrays.
// Keep mipmaps and trilinear filtering on CPU renderers, including the map check.
inline bool cityAnisotropy() {
    const auto *gpu = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
    return gpu && !softwareRenderer(gpu) && (epoxy_has_gl_extension("GL_EXT_texture_filter_anisotropic") ||
                                             epoxy_has_gl_extension("GL_ARB_texture_filter_anisotropic"));
}

struct CitySurfaces {
    StreetMap streets;
    AerialMap air;
    GLuint aerial = 0;
    GLuint surfaces = 0, roads = 0;
    bool enabled = true;
    int originX = -100, originZ = -100;
    void init(bool paris = false) {
        streets.open(paris ? "assets/paris/streets.iks" : "assets/perth/streets.iks");
        if (paris) {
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
        glGenTextures(1, &surfaces);
        glActiveTexture(GL_TEXTURE14);
        glBindTexture(GL_TEXTURE_2D_ARRAY, surfaces);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, maps.side, maps.side, 2 * maps.layers, 0, GL_RGBA,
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
    // Two toroidal caches centred on the same geographic tile. Keep a margin
    // of 3.5 road tiles and 1.5 aerial tiles before the first missing sample.
    void update(F eye, bool paris = false) {
        if (!surfaces)
            init(paris);
        float pitch = paris ? 256.f : streets.metres;
        int x = int(floor(eye.x / pitch + (paris ? 8.5f : 16.5f)));
        int z = int(floor(eye.z / pitch + 16.5f));
        if (x == originX && z == originZ)
            return;
        auto fill = [&](auto &archive, int count, GLenum format) {
            int half = count / 2;
            for (int j = z - half; j < z + half; ++j)
                for (int i = x - half; i < x + half; ++i) {
                    if (i >= originX - half && i < originX + half && j >= originZ - half &&
                        j < originZ + half)
                        continue;
                    auto pixels = archive.read(std::clamp(i, 0, 31), std::clamp(j, 0, 31));
                    glTexSubImage2D(GL_TEXTURE_2D, 0, (i & (count - 1)) * archive.side,
                                    (j & (count - 1)) * archive.side, archive.side, archive.side, format,
                                    GL_UNSIGNED_BYTE, pixels);
                }
        };
        bindTexture(roads, 15);
        fill(streets, paris ? 8 : 4, GL_RGBA);
        if (paris) {
            bindTexture(aerial, 9);
            fill(air, 4, GL_RGB);
            glGenerateMipmap(GL_TEXTURE_2D);
        }
        originX = x;
        originZ = z;
    }
    // Short, oriented contact shadows follow moving traffic, even between
    // rebuilds of the static shadow map. Only nearby cars affect the ground.
    static void traffic(const Shader &program, F eye, double elapsed, bool paris = false) {
        std::array<glm::vec4, 12> nearby;
        int n = 0;
        for (auto &car : perthMap(paris).metro.cars) {
            if (car.barge())
                continue;
            F center = car.center + car.shift(elapsed);
            F delta = eye - center;
            if (glm::dot(delta, delta) > sq(75.f))
                continue;
            nearby[n++] = {center.x, center.z, car.direction.x, car.direction.z};
            if (n == int(nearby.size()))
                break;
        }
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
float slab(vec2 p,vec2 size,float width,float aa) {
    vec2 inset=abs(fract(p/size+.5)-.5)*size;
    return band(min(inset.x,inset.y),width,aa);
}
vec3 streetSurface(vec3 base,vec2 p,vec3 viewDir,float dist,float lit,int quality,inout float gloss,inout vec3 localLight) {
    float footprint=max(length(dFdx(p)),length(dFdy(p)));
    float aa=clamp(.67*footprint,.012,2.1);
    vec4 route=texture(streets,paris==1?p/2048.:p/1950.)*255.;
    float edge=(route.r-64.)/16.;
    float lateral=length((route.gb-128.)/16.);
    float confidence=smoothstep(105.,206.,route.a);
    float around=1.-smoothstep(545.,715.,dist);
    float asphalt=smoothstep(-aa,aa,edge);
    float pavement=smoothstep(-1.72-aa,-1.47+aa,edge);
    // Away from the kerb, GB encodes proximity to walls and tree roots.
    vec2 proximity=route.gb*(1.-smoothstep(-2.,-.36,edge))*(around/255.);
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
    vec3 slabs=base*(1.+(paving-.70)*1.6+patch*.65);
    vec3 turf=mix(base,grass.rgb*vec3(1.,1.02,1.08),.45)*(.92+.84*(grass.a-.42));
    turf*=1.+tufts*.62+patch*.62;
    vec3 ground=mix(slabs,turf,lawn);
    ground=mix(base,ground,reach);
    ground*=1.-.49*proximity.x-.32*proximity.y;
    float kerb=band(edge+.13,.118,aa);
    float gutter=band(edge-.105,.115,aa);
    float gutterShade=band(edge-.08,.31,aa);
    vec3 concrete=mix(base,vec3(.555,.534,.498),.77)*(.97+1.28*(paving-.69)+patch);
    concrete*=1.-.33*slab(p,vec2(1.42,.82),.012,aa);
    concrete+=kerb*(.12+(.13*noise21(floor(p*1.6))));
    float middle=band(lateral,.087,aa)*confidence*smoothstep(1.3,2.5,edge);
    float dash=band(fract((p.x+p.y)/9.)-.5,.157,aa/9.);
    float stripe=band(edge-.42,.06,aa)*smoothstep(82.,156.,route.a);
    float paint=max(stripe,middle*dash);
    float ruts=band(lateral-1.,.165,aa+.22)+band(lateral-2.55,.18,aa+.22);
    vec3 bitumen=vec3(.258,.261,.265)*(.965+1.05*(chip-.308)+.64*wear+.68*patch);
    bitumen*=1.-.24*ruts*confidence-.16*gutterShade-.28*gutter;
    float glint=pow(max(0.,dot(reflect(viewDir,vec3(0.,1.,0.)),solar)),32.);
    bitumen+=vec3(.18,.123,.07)*lit*glint*(.62+chip+.9*wear);
    bitumen=mix(bitumen,vec3(.84,.823,.747)*(.93+wear*1.5+(chip-.31)*.39),paint*.92);
    vec3 road=mix(concrete,bitumen,asphalt);
    if(quality==1 && dist<75.){
        vec2 bumps=mix(slope(pavingUV,1.),slope(turfUV,2.),lawn*(1.-pavement));
        bumps=mix(bumps,slope(chipUV,0.),asphalt);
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
        float fresnel=pow(1.-clamp(-viewDir.y,0.,1.),3.);
        gloss=sheen*(.27+.62*fresnel);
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
            shade=max(shade,1.-smoothstep(.0,.68,dot(outside,outside)));
            if(lighting==2 && abs(q.x)<17. && abs(q.y)<6.){
                float radius=.21+.235*max(0.,q.x);
                float lateral=abs(abs(q.y)-.66);
                float beams=smoothstep(1.85,3.54,q.x)*(1.-smoothstep(3.,16.,q.x));
                lamps+=vec3(.32,.33,.346)*beams*(1.-smoothstep(.0,radius,lateral));
                lamps+=vec3(.29,.021,.006)*exp(-1.9*abs(q.x+2.25)-2.4*lateral);
            }
        }
        float visible=1.-smoothstep(52.,72.,dist);
        result*=1.-.71*shade*visible;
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
        grad=slope(st,m)*micro;
        stain=(layer(r*.062,1.).a-.69)*micro;
    }
    vec2 bumps=side*grad.x+down*grad.y;
    vec3 N=normalize(n+vec3(bumps.x,0.,bumps.y)*.65);
    float diffuse=dot(N-n,solar);
    float glint=pow(max(0.,dot(reflect(ray,N),solar)),42.);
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
    vec2 g=slope(st,m);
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
    float slat=band(fract(inner.y*22.)-.5,.36,aa.y*22.);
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
