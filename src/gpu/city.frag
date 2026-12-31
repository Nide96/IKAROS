#version 450
#extension GL_GOOGLE_include_directive : require
#ifdef IK_OPAQUE
// Both views send cutout surfaces to a separate pipeline. Hidden
// samples can be rejected before the much more expensive material calls.
layout(early_fragment_tests) in;
#else
#define IK_MASK_ONLY
#include "transition.glsl"
#endif
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 tint;
layout(location=3) in vec2 st;
layout(location=4) flat in int kind;
layout(location=0) out vec4 color;

// Shaders are compiled with dead resources stripped. SDL requires a
// dense descriptor set for the surviving samplers (Renderer::trimSlots).
#ifdef IK_TRIM
#define IK_SLOT(full,compact) compact
#else
#define IK_SLOT(full,compact) full
#endif
layout(set=2,binding=IK_SLOT(0,0)) uniform sampler2DShadow shade;
layout(set=2,binding=1) uniform sampler2D regional;
layout(set=2,binding=2) uniform sampler2D land;
layout(set=2,binding=3) uniform sampler2D streets;
layout(set=2,binding=IK_SLOT(4,1)) uniform sampler2DArray materials;
layout(set=2,binding=5) uniform sampler2DArray facadePhotos;
#define IK_FACADE_PHOTOS facadePhotos
layout(set=2,binding=6) uniform sampler2DArray monumentMaps;
layout(set=2,binding=IK_SLOT(7,2)) uniform sampler2D roofs;
layout(std140,set=3,binding=0) uniform Scene {
    mat4 vp;
    vec4 eyeTime;
    vec4 sunLight;
    vec4 options;
    mat4 sunVP;
    vec4 tiles;
    vec4 effects;
};
layout(set=2,binding=IK_SLOT(8,3)) uniform sampler2DShadow nearShade;
layout(set=2,binding=IK_SLOT(9,4)) uniform sampler2DArray bounceMap;
layout(set=2,binding=IK_SLOT(10,5)) uniform sampler2DShadow movingShade;
layout(set=2,binding=11) uniform sampler2DArray elevations;
layout(set=2,binding=IK_SLOT(12,6)) uniform sampler2DArray rivoliMaps;
layout(set=2,binding=IK_SLOT(13,7)) uniform sampler3D localLight;
#undef IK_SLOT
#include "lighting.glsl"
#include "airlight.glsl"
#include "district_pbr.glsl"

// Keep the coordinates, palettes and antialiasing of the OpenGL material
// library. Reuse its exact UVs and filtered material samples.
#define IK_PBR
vec4 surfaceDetail=vec4(128./255.,128./255.,.74,1.);
float surfaceMetal=0.;
float legacyWeight(float d) { return 1.-districtWeight(d,options.y>.5); }
#define PARIS_IRON
#define solar sunLight.xyz
#define time eyeTime.w
#define lighting int(sunLight.w)
#define paris int(options.x)
#define closeVP nearSunVP
#define closeShade nearShade
#include "lamps.glsl"
#include "rivoli.glsl"
const int materialPass=1,parisDetail=1,cars=0;
const vec4 contact[1]=vec4[1](vec4(0.));

float noise21(vec2 p) {
    vec3 a=fract(p.xyx*vec3(.1031,.103,.0973));
    a+=dot(a,a.yzx+33.33);
    return fract((a.x+a.y)*a.z);
}

vec3 horizon(vec3 ray) {
    if(options.x==1.)return ikParisRim(ray,solar,lighting==2,options.zw);
    return ikRim(ray,solar,lighting==2,options.zw);
}
vec3 atmosphere(vec3 ray) {
    vec3 high=lighting==2?vec3(.088,.136,.277):vec3(.353,.573,.839);
    return mix(horizon(ray),high,(1.-options.z-options.w)*smoothstep(.0,.68,ray.y));
}

// "patch" is an identifier in GLSL 330, a tessellation qualifier in 450.
#define patch surfaceVariation
#define PARIS_NOEL
// The high bit marks the resident monument meshes. They have their own
// material conventions, even where an ID coincides with a street facade.
bool festiveFacade() { return effects.w>.5 && (kind&64)==0; }
#include "generated.glsl"
#undef patch

vec3 groundColor(vec3 ray,float dist,float vis,inout float gloss) {
    vec2 p=pos.xz;
    vec3 c;
    if(paris==1) {
        c=p.x>=6144.?tint.rgb:texture(regional,(p-vec2(2048.,0.))/8192.+.5).rgb;
        if(dist<380.) c=mix(texture(land,p/1024.).rgb,c,smoothstep(243.,372.,dist));
        float lawn=smoothstep(.03,.13,c.g-.5*(c.r+c.b));
        c=mix(vec3(.52,.477,.393),c,smoothstep(.39,.89,abs(normal.y)));
        c=clamp(c*mix(vec3(1.),vec3(.88,1.12,.87),lawn)*1.03+.013,0.,1.);
        c=parisGroundPalette(c,lawn);
        if(dist<475.) c=concordeGround(c,p,dist);
    } else {
        vec2 local=p/5850.;
        c=mix(texture(land,local+.5).rgb,texture(regional,p/15600.+.5).rgb,
              smoothstep(.45,.495,max(abs(local.x),abs(local.y))))*1.08;
    }
    if(dist<720.) {
        vec3 localLight=vec3(0.);
        float carShade=1.;
        c=streetSurface(c,p,ray,dist,vis,1,gloss,localLight,carShade,int(round(tint.a*255.)),st.x);
    }
    if(paris==1 && dist<410.) {
        c=parisPaving(c,p,dist,gloss);
        c=rivoliStreet(c,p,dist,gloss);
        c=quaisPaving(c,pos,dist,gloss);
        c=rambuteauPaving(c,pos,dist,gloss);
    }
    return c;
}

vec3 surfaceNormal(vec3 n,vec4 detail,bool horizontal) {
    vec2 g=(detail.rg-128./255.)*1.14;
    vec3 offset=horizontal?vec3(g.x,0.,g.y):vec3(n.z*g.x,-g.y,-n.x*g.x);
    return normalize(n+offset-n*dot(n,offset));
}
// Parallax only on opaque stone, in material coordinates. The alpha
// channel of the stone scan supplies the relief; the photo, windows and
// structural edges are kept at their measured location. Mip gradients
// are evaluated before offsets, not from discontinuous parallax steps.
vec2 stoneRelief(vec2 wall,vec3 n,vec3 ray,float dist) {
    if(filmQuality.x<.5 || options.y>.5 || dist>=29.) return wall;
    vec2 scale=vec2(.276,-.29);
    vec2 coord=wall*scale;
    vec2 dx=dFdx(coord),dy=dFdy(coord);
    vec2 along=abs(n.y)>.68?ray.xz:vec2(dot(ray.xz,vec2(n.z,-n.x)),ray.y);
    vec2 shift=along*(.018*(1.-smoothstep(8.,29.,dist))/max(.36,abs(dot(n,ray))));
    float depth=0.;
    for(int i=0;i<3;++i) {
        float h=textureGrad(materials,vec3(coord+scale*shift*depth,1.),dx,dy).a;
        depth=clamp(2.1*(.69-h),-.46,.54);
    }
    return wall+shift*depth;
}

#include "window_light.glsl"

vec3 office(vec3 base,vec3 n,vec3 ray,vec3 light,float dist,float vis,int mat,int bits,
            vec3 ambient,vec3 incident) {
    vec2 size=max(vec2(1.05,2.4),vec2(float(bits&15)*.25,float(bits>>4)/3.));
    vec2 cell=st/size;
    vec2 gap=abs(fract(cell)-.5);
    vec2 footprint=fwidth(cell);
    vec2 aa=clamp(footprint*.56,.002,.25);
    vec2 paneSize=mat==1?vec2(.446,.412):vec2(.371,.302);
    vec2 trim=smoothstep(-aa,aa,paneSize-gap);
    trim=mix(trim,2.*paneSize,smoothstep(vec2(.26),vec2(.88),footprint));
    float panes=mat==3?1.:trim.x*trim.y;
    vec2 building=floor(n.xz*4.)+floor(tint.rg*127.+.5)+vec2(bits,0.);
    float bay=noise21(floor(cell)+building);
    float suite=noise21(windowSuite(cell)+building);
    float resolved=1.-smoothstep(.22,.91,max(footprint.x,footprint.y));
    vec3 r=reflect(ray,n);
    float edge=pow(1.-clamp(-dot(ray,n),0.,1.),3.);
    vec3 glass=mix(vec3(.09,.16,.22),atmosphere(r),smoothstep(-.21,.23,r.y));
    glass*=.65+.21*edge+.24*mix(.5,bay,resolved);
    vec3 broad=glass;
    if(lighting==1) broad+=vec3(.89,.56,.27)*pow(max(0.,dot(r,solar)),156.)*vis;
    float weight=districtWeight(dist,options.y>.5);
    if(weight>0.) {
        // Zero diffuse albedo leaves only the dielectric GGX highlight.
        // Add that energy to the reflected sky, replacing the painted sun.
        vec3 sun=pbrLight(vec3(0.),n,-ray,vec3(0.),incident,perthFinish(3).x,0.,1.);
        glass=mix(broad,sqrt(glass*glass+sun*sun),weight);
    } else glass=broad;
    if(mat==3) return mix(glass,base,.36);
    vec3 rgb=mix(base,glass,panes);
    if(dist<265.) {
        float brick=mat==2&&tint.r>tint.b+.065?1.:0.;
        vec3 stone=wallFinish(tint.rgb,st,brick,vis);
        vec3 wall=stone*light;
        if(weight>0.) {
            vec3 N=surfaceNormal(n,surfaceDetail,false);
            vec3 lit=pbrLight(stone,N,-ray,ambient,incident,surfaceDetail.b,0.,surfaceDetail.a);
            wall=mix(wall,lit,weight);
        }
        wall*=.68+.32*smoothstep(0.,1.16,st.y);
        vec3 finish=windowFinish(wall,glass,cell,aa,n,ray,vis,bay,suite,edge,mat==1);
        // The clipped AA width used for the near recess cannot represent
        // multiple windows per pixel on a wall seen almost edge-on. Return
        // to the integrated pane coverage, independently of camera range.
        rgb=mix(rgb,finish,resolved*(1.-smoothstep(146.,265.,dist)));
    }
    if(lighting==2) {
        vec3 lamp=windowLight(cell,footprint,paneSize,bay,suite);
        rgb+=mix(vec3(1.,.629,.302)*(.13*panes),lamp,resolved);
    }
    return rgb;
}

// The same top-down, 80 m roof map keeps both flakes and ground snow
// outside the Rivoli arcade, independent of the direction of sunlight.
vec3 weather(vec3 rgb,vec3 n,vec3 ray,float vis,int mat,float gloss) {
    float exposure=smoothstep(.35,.91,n.y);
    if(paris==1 && mat==20 && quayCourses(pos))
        exposure=min(exposure,.105);
    else if(paris==1 && mat==5 && tint.a>0. && tint.a<.76)
        exposure=quaisExposure(tint.a,exposure);
    if(mat==6) exposure=.22+.47*max(0.,n.y);
    if(exposure<=0.) return rgb;
    vec2 offset=(pos.xz-tiles.yz)/80.;
    float edge=max(abs(offset.x),abs(offset.y));
    if(edge<.5) {
        float roof=512.-544.*textureLod(roofs,offset+.5,0.).x;
        float shelter=smoothstep(.31,1.,roof-pos.y);
        exposure*=1.-shelter*(1.-smoothstep(.415,.5,edge));
    }
    float wear=textureLod(materials,vec3(pos.xz*.052,0.),2.2).a;
    float puddle=smoothstep(.23,.42,wear+.044*sin(pos.x*.47+pos.z*.21));
    bool paved=mat==5||mat==20||(paris==1 && mat==0 && pos.z<=-4096. && tint.a<3.5/255.);
    float wet=exposure*options.z;
    rgb*=1.-wet*(paved?.31:.12);
    if(paved) {
        float fres=pow(max(0.,1.-abs(dot(n,ray))),3.);
        vec3 reflection=atmosphere(reflect(ray,n));
        rgb=mix(rgb,reflection,wet*(.043+.29*fres+.22*gloss)*(.5+puddle));
    }
    float snow=options.w*exposure*(paved?.26+.54*puddle:mat==6?.61:1.);
    vec3 frost=vec3(.8,.87,.94)*(.83+.175*vis+.065*wear);
    if(lighting==2) frost*=vec3(.48,.55,.69);
    return mix(rgb,frost,clamp(snow,0.,.97));
}

vec3 displayColor(vec3 c) {
    c=max(vec3(.0),(c-.31)*(lighting==2?1.048:1.115)+.31);
    c+=vec3(.008,.015,.028)*(1.-smoothstep(.0,.43,c.g));
    c=mix(vec3(dot(c,vec3(.21,.72,.07))),c,1.055);
    vec3 shoulder=max(c-.704,0.);
    return min(c,.704)+shoulder/(1.+shoulder*3.378);
}

// Warm uplighting, attached to masonry rather than the camera. Preserve
// the stone detail and the dark glazing in the baked landmark materials.
vec3 festiveStone(vec3 rgb,int tag,vec3 n) {
    int site=(tag-1)%33, finish=(tag-1)/33;
    if(finish==2 || finish==6 || site>=29) return rgb;
    float wall=1.-smoothstep(.48,.98,abs(n.y));
    vec3 fill=vec3(.998,.672,.361);
    float power=.54*wall;
    if(site==26) {
        // Sacré-Cœur. Paired grazers at the piers, then a cooler light
        // on the flanks of the domes. The terrace remains in blue shade.
        vec2 local=mat2(.99762,.06894,-.06894,.99762)*(pos.xz-vec2(3923.236,-3298.349));
        float y=max(0.,pos.y-96.65);
        float key=max(0.,dot(n,vec3(-.413,-.29,.862)));
        float dx=min(abs(abs(local.x)-3.5),abs(abs(local.x)-10.5));
        float width=1.62+.19*y;
        float beams=1./(1.+dx*dx/(width*width));
        float porch=beams*smoothstep(39.,47.,local.y)*(1.-smoothstep(12.,34.,y));
        float dome=smoothstep(26.,49.,y);
        fill=mix(vec3(1.,.616,.305),vec3(1.,.817,.547),dome);
        power=(.79+1.07*key+1.66*porch+.62*dome)*(.21+.79*wall)*smoothstep(.35,2.4,y);
    } else if(site==3 && pos.x<5824.) {
        // July Column, including its patinated bronze and the gilded Genius.
        fill=vec3(1.,.756,.464);
        power=finish==4 ? 2.85 : (.86+1.07*max(0.,dot(n,vec3(-.8,-.4,.44))))*wall;
    } else if(finish==1 || finish==3) return rgb;
    return rgb+rgb*fill*power;
}

// A recessed counter meets the bottom of the stock atlas. Project it at
// streetFront's near plane, not on the pane, so the lip moves with the
// display and disappears into the side jambs when viewed obliquely.
vec3 clignancourtGlass(vec3 base, vec2 uv, vec3 ray, vec3 n, float dist, float glass) {
    float incidence=max(.105,-dot(ray,n));
    vec2 tangent=vec2(n.z,-n.x);
    vec2 shift=vec2(dot(ray.xz,tangent),-ray.y)*vec2(.342,.607)/max(.18,incidence);
    vec2 shelf=uv+.19*shift;
    float aa=clamp(.00041*dist/max(.38,incidence),.0014,.065);
    float edge=.5-abs(shelf.x-.5);
    float inset=smoothstep(-aa,.058+aa,edge);
    float lip=shelf.y-(.42+1./2.65);
    float resolved=1.-smoothstep(27.,64.,dist);
    float cabinet=smoothstep(-aa,aa,lip)*inset;
    float bevel=band(lip-.006,.008,aa)*inset;
    float shadow=(1.-smoothstep(.013,.109,lip))*cabinet;
    float reveal=smoothstep(-.012,.084,.5-abs(uv.x-.5));
    float bounce=smoothstep(0.,.20,edge)*cabinet;
    vec3 brass=vec3(.86,.548,.24);
    vec3 counter=base*(.71+.29*reveal-.45*shadow)+brass*(.129*bounce+.51*bevel);
    base=mix(base,counter,glass*resolved);

    // From a drone most reflected rays meet the pavement first. Avoid
    // building a whole opposite elevation for them, or the sky below it.
    vec3 r=reflect(ray,n);
    bool east=pos.x>4000.;
    float depth=east?(abs(n.z)>.8?9.5:10.4):19.8;
    vec3 hit=pos+r*(depth/incidence);
    float above=hit.y-(east?25.25:28.84);
    vec3 stone=lighting==2?vec3(.143,.17,.22):vec3(.696,.651,.58);
    vec3 reflected=stone*.47;
    if(above> -1. && above<22.) {
        vec2 origin=east?vec2(4128.,-4186.):vec2(3481.,-4175.);
        vec2 bay=vec2(dot(tangent,hit.xz-origin),above)/vec2(2.84,3.21);
        float soft=min(.26,.021+.00035*(dist+depth/(incidence*incidence)));
        vec2 window=1.-smoothstep(vec2(.20,.302)-soft,vec2(.20,.302)+soft,abs(fract(bay)-.5));
        vec3 wall=mix(stone,lighting==2?vec3(.69,.362,.165):vec3(.272,.323,.34),window.x);
        if(above>2.5) {
            vec3 pane=vec3(.154,.226,.312);
            if(lighting==2) {
                float warm=smoothstep(.57,.76,noise21(floor(bay)))*(1.-smoothstep(.085,.244,soft));
                pane=mix(vec3(.033,.06,.113),vec3(.98,.55,.215),warm);
            }
            vec3 upper=mix(stone,pane,.84*window.x*window.y);
            wall=mix(wall,upper,smoothstep(2.5,3.1,above));
        }
        reflected=mix(reflected,wall,smoothstep(-1.,.52,above));
    }
    if(above>17.)reflected=mix(reflected,atmosphere(r),smoothstep(17.,22.,above));
    float rim=1.-incidence;
    float weight=(.118+.39*rim*rim)*(1.-smoothstep(41.,78.,dist));
    return mix(base,reflected,glass*weight);
}

// Diffuse spill from a finite luminous strip, measured in metres from
// the glazing. The opening is above the floor, so illuminance fades at the
// plinth. The projected penumbra widens away from the recess and mullions.
float windowPool(vec3 p,vec3 centre,vec2 outwards,float halfWidth,float pitch) {
    vec3 d=p-centre;
    float x=dot(d.xz,vec2(outwards.y,-outwards.x));
    float z=dot(d.xz,outwards);
    float reach=clamp(z,0.,4.);
    float soft=.093+.37*reach;
    float aperture=1.-smoothstep(halfWidth-soft,halfWidth+soft,abs(x));
    float shade=abs(fract(x/pitch)-.5)*pitch;
    aperture*=1.-.56*(1.-smoothstep(.015,.05+soft,shade))/(1.+reach*reach*4.);
    float spread=1./(1.+.47*reach*reach);
    float height=1.-smoothstep(.40,.79,abs(d.y));
    return aperture*height*smoothstep(-.075,.46,z)*(1.-smoothstep(2.24,4.35,z))*spread;
}
vec3 clignancourtPavement(vec3 p) {
    // Select the nearest aperture before evaluating the penumbra. Only
    // the Zinc corner and the market/pastry overlap need extra strips.
    vec4 opening; // centre, half width
    vec3 frame;   // outward normal, mullion pitch
    float pool=0., gain=1.;
    if(p.x>4098. && p.x<4139.) {
        if(p.z< -4170. && p.x>4119.) {
            pool+=windowPool(p,vec3(4131.4,24.91,-4184.74),vec2(.356,-.934),3.78,2.526);
            pool+=windowPool(p,vec3(4125.4,25.24,-4180.22),vec2(-.939,-.344),3.12,2.093);
        }
        // Au Levain, wine merchant, bookshop, florist and alterations.
        if(p.z< -4180.) {
            opening=vec4(4116.04,25.26,-4189.32,3.63);
            frame=vec3(.939,.344,2.44);
        } else if(p.z< -4164.) {
            if(p.x<4116.) {
                opening=vec4(4110.72,25.45,-4174.74,2.86);
                frame=vec3(.939,.344,1.91);
                gain=.40;
            } else {
                opening=vec4(4122.01,25.46,-4170.97,2.93);
                frame=vec3(-.939,-.344,1.96);
            }
        } else if(p.z> -4158.) {
            if(p.x<4108.) {
                opening=vec4(4101.66,25.94,-4149.74,2.62);
                frame=vec3(.939,.344,1.76);
                gain=.40;
            } else {
                opening=vec4(4114.16,25.78,-4149.28,3.92);
                frame=vec3(-.939,-.344,2.73);
            }
        } else return vec3(0.);
    } else if(p.x>3475. && p.x<3507.) {
        // Damrémont. The pastry window slightly overlaps the market.
        const vec4 pastry=vec4(3496.25,28.89,-4159.69,2.57);
        const vec3 framing=vec3(-.903,-.43,1.73);
        if(p.x<3490.) {
            opening=vec4(3481.49,28.86,-4174.71,3.98);
            frame=vec3(.959,.282,2.66);
        } else if(p.z< -4164.) {
            opening=vec4(3501.96,28.59,-4171.66,4.20);
            frame=vec3(-.903,-.43,2.81);
            if(p.z> -4167.)
                pool=windowPool(p,pastry.xyz,framing.xy,pastry.w,framing.z);
        } else {
            opening=pastry;
            frame=framing;
        }
    } else return vec3(0.);
    pool+=gain*windowPool(p,opening.xyz,frame.xy,opening.w,frame.z);
    return vec3(.481,.238,.091)*pool;
}

// Short washes on six surveyed elevations. Constrain lateral spill to the
// front plane so the opposite block, street and roof remain in shadow.
float xiWash(vec3 p, vec3 n, vec3 base, vec2 outwards, vec3 limits, float spacing) {
    vec3 d=p-base;
    vec2 local=vec2(dot(d.xz,vec2(outwards.y,-outwards.x)),dot(d.xz,outwards));
    float face=1.-smoothstep(limits.z*.45,limits.z,abs(local.y));
    float rim=1.-smoothstep(limits.x-1.6,limits.x,abs(local.x));
    float fade=smoothstep(-.2,1.9,d.y)*(1.-smoothstep(.76*limits.y,limits.y,d.y));
    float cone=abs(fract(local.x/spacing+.5)-.5);
    float beam=1.-smoothstep(.04,min(.54,.18+.026*max(0.,d.y)),cone);
    float light=.25+.75*abs(dot(n,normalize(vec3(outwards.x,-.52,outwards.y))));
    return face*rim*fade*light*(.21+.26*beam);
}
vec3 xiEvening(vec3 p,vec3 n,vec3 tint0) {
    float a=0.;
    if (p.z < -1040.)
        a=xiWash(p,n,vec3(6171.1,20.67,-1322.9),vec2(.833,-.553),vec3(13.1,44.,5.3),4.7);
    else if (p.z < -535.) {
        if(p.x<5800.)
            a=xiWash(p,n,vec3(5677.2,8.64,-669.56),vec2(-.968,.251),vec3(16.,18.,5.9),6.42);
        else
            a=xiWash(p,n,vec3(5948.40,9.3,-646.8),vec2(.673,-.74),vec3(13.75,19.,1.62),3.76);
    } else if (p.z < -251.)
        a=xiWash(p,n,vec3(6289.8,11.42,-421.83),vec2(-.822,.57),vec3(18.,58.,7.6),5.4);
    else if (p.z < 35.)
        a=xiWash(p,n,vec3(6576.1,11.02,-131.6),vec2(.593,.805),vec3(15.6,24.,3.8),4.22);
    else
        a=xiWash(p,n,vec3(6680.49,9.,499.47),vec2(-.928,.373),vec3(10.,19.5,3.8),3.5);
    return tint0*vec3(1.,.693,.391)*a;
}

void main() {
#ifdef IK_REFLECTED
    const bool mirror=true;
#elif defined(IK_OPAQUE)
    const bool mirror=false;
#else
    bool mirror=options.y>.5;
    if(mirror && pos.y<-.005) discard;
    gl_SampleMask[0]=15;
#endif
#ifdef IK_TRIM
    // CPU checks the three opaque materials and the zero parameter byte.
    // Share stone, lighting, weather and logarithmic TAA depth verbatim.
    int mat=kind;
    const int tag=0;
    const bool resident=false;
#else
    int mat=kind&63;
    int tag=int(round(tint.a*255.));
    bool resident=(kind&64)!=0;
#endif
    vec3 n=normalize(normal+vec3(.00001));
    vec3 delta=pos-eyeTime.xyz;
    float dist=length(delta);
    vec3 ray=delta/max(.001,dist);
#ifndef IK_TRIM
    if(mat==57 || mat==58) {
        float a=1.;
        if(mirror) a=clamp(12.*pos.y*gl_FragCoord.w,0.,1.);
        else if(effects.z>.5) a=clamp((5.-log2(gl_FragCoord.w))/18.,4./255.,248./255.);
        vec3 base=mat==58?ikBlockColour(tint.rgb,pos,ray,solar,lighting==2,options.zw,st):tint.rgb;
        color=vec4(ikBackdrop(base,pos.xz,ray,solar,lighting==2,options.zw,dist,
                              .5*(pos.y+abs(eyeTime.y))),a);
        return;
    }
#endif
    if(paris==1 && mat==20) n=petitPontReturn(pos,n);
    if(dot(ray,n)>0.&&mat!=5) n=-n;
    float vis=sceneVisibility(pos,n,dist);
    vec3 fillTransfer=skyTransfer(pos,n,dist);
    vec3 c=tint.rgb;
    if(paris==1 && pos.z<=-4096. && mat==0 && tag>=1 && tag<=5 && n.y>.55)
        c=ornanoFinish(c,pos.xz,tag,dist);
#ifndef IK_TRIM
    if(paris==1 && mat>=39 && mat<=41) beaubourgSurvey(mat,tag,st,dist,c,n);
    if(paris==1 && mat==33) parisArc(pos,st,tag,dist,c,n);
    if(paris==1 && (mat==38 || (mat==35 && tag==2) || (mat==37 && tag==1)))
        hallesSurvey(mat,tag,st,dist,c,n);
    if(resident && tag==9 && abs(n.y)<.52 && dist<210.) parisArc(pos,st,12,dist,c,n);
#endif
    float storm=options.z+options.w;
    float gloss=0.;
    float coverage=1.;
    vec3 ambient=mix(vec3(.395,.318,.266),vec3(.503,.655,.882),.5+.5*n.y);
    ambient+=vec3(.093,.077,.054)*(.5-.5*dot(n,solar));
    vec3 sunlight=vec3(1.17,.738,.353);
    if(lighting==2) {
        ambient*=vec3(.445,.489,.607);
        sunlight*=vec3(.138,.125,.212);
    } else if(paris==1) {
        sunlight*=vec3(.752,.827,.93);
        ambient+=vec3(.023,.021,.014);
    }
    vec3 direct=sunlight*max(0.,dot(n,solar))*vis;
    float pier=0., woodPanel=0.;
#ifndef IK_TRIM
    if(mat==5) {
        float w=0.;
        if(paris==1 && (tag==210 || petitPontApron(pos))) {
            c=petitPontPaving(pos,n,dist,gloss,w);
        } else {
            c=groundColor(ray,dist,vis,gloss);
            if(paris==1 && tag>0 && tag<=192)
                w=quaisShoulder(c,pos,n,dist,tint.a,gloss);
        }
        direct*=1.-.28*w;
        sunlight*=1.-.28*w;
    } else if(mat==6) {
        // Triplanar foliage keeps branch colours coherent between views.
        if(dist<300.) {
            vec3 w=n*n;
            vec4 leaf=layer(pos.zy*.53,3.)*w.x+layer(pos.xz*.53,3.)*w.y+layer(pos.xy*.53,3.)*w.z;
            float cluster=layer(vec2(pos.x+.32*pos.z,pos.z+.46*pos.y)*.142,3.).a;
            vec3 tissue=mix(c,leaf.rgb,.37)*(.93+1.08*(leaf.a-.264)+1.2*(cluster-.264));
            c=mix(tissue,c,smoothstep(86.,300.,dist));
        }
        ambient*=vec3(.89,1.07,.88);
        direct+=vec3(.37,.28,.13)*max(0.,-dot(n,solar))*vis*(lighting==2?.16:1.);
    } else if((mat==4 || mat==10) && dist<495. && !(paris==1 && mat==10 && tag>127)) {
        c=mix(roofFinish(c,pos,n,ray,vis,mat==10,dist),c,smoothstep(330.,495.,dist));
    } else if(mat==0 && tag==255 && dist<150.) {
        vec4 wood=layer(vec2(pos.x+pos.z*.71,-pos.y)*.61,7.);
        vec3 grain=mix(c,wood.rgb,.39)*(.94+1.48*(wood.a-.51));
        c=mix(grain,c,smoothstep(104.,150.,dist));
    } else
#endif
    if((mat==0||mat==8||mat==12) && !resident && dist<150.) {
        vec2 wall=abs(n.y)>.68 ? pos.xz : vec2(dot(pos.xz,vec2(n.z,-n.x)),pos.y);
        if(paris==1 && mat==8 && dist<55.) pier=rvMask(rvLocal(pos.xz),dist);
        if(paris==1 && mat==0 && tag>=251 && tag<=254 && dist<55.)
            woodPanel=rvMask(rvLocal(pos.xz),dist);
        // Near stone and oak replace both base colour and surface detail.
        // Keep the three original samples through the entire fade and with no IKM1.
        if(max(pier,woodPanel)<1.) c=mix(wallFinish(c,stoneRelief(wall,n,ray,dist),0.,vis),c,smoothstep(85.,150.,dist));
        if(pier>.002)rvPier(c,wall,pier);
        if(woodPanel>.002)rvTimber(c,wall,woodPanel,tag>=252 || abs(n.y)>.68);
    } else if(mat==20 && paris==1) {
        c=vec3(.575,.539,.478);
        direct*=.72;
        sunlight*=.72;
    }
    ambient=mix(ambient,vec3(.61,.676,.737)*(.91+.14*n.y)*(lighting==2?.48:1.),.78*storm);
    ambient*=fillTransfer;
    vec3 light=ambient+direct*(1.-.88*storm);
    vec3 rgb=c*light;
    // Keep the glass, illuminated signs and survey textures on their own
    // paths. Fade to the original broad lighting before losing detail.
    vec3 incident=sunEnergy(sunlight)*vis*(1.-.88*storm)*(lighting==2?.48:1.);
#ifdef IK_TRIM
    const bool pitch=false, hardware=false;
    if(dist<75. && mat!=32) {
        bool horizontal=abs(n.y)>.68;
#else
    bool pitch=paris==1 && mat==10 && (tag&128)!=0;
    bool hardware=paris==0 && (mat==9 || mat==13);
    if(!mirror && dist<75. && (mat==0 || mat==4 || mat==5 || mat==8 || mat==10 ||
       mat==12 || mat==15 || mat==16 || mat==20 || mat==21 || mat==24 || mat==26 || mat==27 || mat==33 || hardware)) {
        bool horizontal=abs(n.y)>.68 || mat==4 || mat==10 || mat==5;
        vec2 wall=horizontal?pos.xz:vec2(dot(pos.xz,vec2(n.z,-n.x)),pos.y);
        if(paris==1 && (mat==20 || (mat==5 && tag>0 && tag<=192)) && quayCourses(pos)) {
            wall=quayUV(pos);
            horizontal=false;
        }
        if(mat==0 && tag==255)
            surfaceDetail=layer(vec2(pos.x+pos.z*.71,-pos.y)*.61,15.);
        else if(!resident && paris==1 && (pitch || (mat==10 && tag<=4) || mat==15 || mat==16 || mat==27)) {
            // Samples use the measured metre UVs on surveyed roofs. The
            // wall UVs count storeys, so use world metres for their grain.
            vec4 finish=parisFinish(mat,tag);
            vec2 uv=pitch ? st*vec2(.282,.305) : wall*vec2(.276,-.29);
            // Unsurveyed roofs already sampled their slope in roofFinish.
            if(pitch || mat!=10) surfaceDetail=layer(uv,finish.x);
            surfaceDetail=districtDetail(surfaceDetail,finish);
            surfaceMetal=finish.z;
        } else if(hardware) {
            vec2 finish=perthFinish(mat);
            surfaceDetail.b=finish.x;
            surfaceMetal=finish.y;
        } else if((mat>=15 && mat!=24 && mat!=33) || (resident && (mat==0 || mat==8 || mat==12)))
            surfaceDetail=layer(wall*vec2(.276,-.29),9.);
        else if(mat==24) {
            surfaceDetail.b=.46;
            surfaceMetal=.64;
        }
#endif
        vec3 N=pitch ? pitchNormal(n,surfaceDetail) : surfaceNormal(n,surfaceDetail,horizontal);
        vec3 physical=pbrLight(c,N,-ray,ambient,incident,surfaceDetail.b,surfaceMetal,surfaceDetail.a);
        float blend=districtWeight(dist,mirror);
#ifndef IK_TRIM
        if(hardware && mat==13) {
            float rim=pow(clamp(1.-abs(dot(ray,n)),0.,1.),3.);
            vec3 sky=atmosphere(reflect(ray,n))*(lighting==2?.39:1.);
            physical=mix(physical,sky,.09+.18*rim);
        }
#endif
        rgb=mix(rgb,physical,blend);
#ifndef IK_TRIM
        // Surveyed facades replace the base colour with their own albedo.
        if(mat==26) light=mix(light,pbrLight(vec3(1.),N,-ray,ambient,incident,
                                             surfaceDetail.b,0.,surfaceDetail.a),blend);
#endif
    }
#ifndef IK_TRIM
    if(mat==1 || mat==2 || (paris==0 && mat==3))
        rgb=office(rgb,n,ray,light,dist,vis,mat,tag,ambient,incident);
    if(mat>=45 && mat<=49 && !mirror) {
        vec2 uv=st;
        bool north=mat==45 && paris==1 && pos.z< -4145. && pos.z> -4200. &&
                   ((pos.x>4103. && pos.x<4139.) || (pos.x>3475. && pos.x<3507.));
        // The left bay already has the espresso machine. Reframe the right
        // bay on the stacked cups and menus. The stock atlas stays put.
        if(north && tag==5 && pos.x>4127. && pos.x<4131. && pos.z< -4184.)
            uv.x=.045+.636*uv.x;
        rgb=streetFront(rgb,uv,mat,tag,pos,n,ray,dist,lighting,gloss);
        if(north && dist<78.)
            rgb=clignancourtGlass(rgb,uv,ray,n,dist,clamp(5.*gloss,0.,1.));
    }
    if(paris==1 && mat==7 && tag==234)
        rgb=parisLantern(st,c,n,ray,light,lighting,options.zw);
    else if(mat==7 || mat==14) rgb=pow(c,vec3(1.68))*(lighting==2?3.9:2.55);
    if(mat==9) rgb+=vec3(.45,.38,.27)*pow(max(0.,dot(reflect(ray,n),solar)),34.)*vis*
                    (hardware?legacyWeight(dist):1.);
    if(paris==1) {
        if(mat==15 || mat==16) rgb=parisWall(rgb,c,pos,n,ray,st,mat,tag,dist,vis,gloss);
        if(woodPanel>.002 && tag>=252)rgb=rvSign(rgb,st,tag,woodPanel);
        if(mat==3) rgb=parisTower(st,tag,c,pos,ray,n,light,vis,dist,gloss);
        if(mat==26) rgb=surveyedWall(st,float(tag),pos,ray,n,light,vis,dist,gloss);
        if(mat==27 && dist<220.) rgb=parisGable(rgb,pos,n,dist);
#else
    {
#endif
        if(mat==32) rgb=parisRailing(c,light,ray,dist);
#ifndef IK_TRIM
        if((mat>=39 && mat<=44) || (mat==24 && (tag==241 || tag==242)))
            rgb=beaubourgFinish(mat,tag,st,pos,c,rgb,n,ray,vis,dist,gloss);
        if(mat>=34 && mat<=37) rgb=parisHalles(mat,tag,st,c,rgb,light,n,ray,vis);
#endif
        if(!resident && lighting==2 && (mat==21 || mat==38 || mat==0))
            rgb=coeurNight(pos,n,c,rgb,rgb);
#ifndef IK_TRIM
        if(mat==33 && lighting==2) rgb+=c*vec3(.244,.146,.071)*
            (.54+.46*cos(dot(pos.xz,vec2(.59,.43))))*(1.-smoothstep(50.,110.,pos.y));
        if(mat==10 || mat==22) rgb=parisRoof(rgb,pos,n,ray,dist,vis,mat==10?tag:0,st);
#ifndef IK_OPAQUE
        if(mat==24) coverage=tag==240?hallesGlass(n,ray,dist):
            (tag==241 || tag==242)?beaubourgGlass(tag,n,ray,dist):
            tag==243?netCoverage(st,dist):ironCoverage(st,dist);
#endif
        if(mat==25) rgb=glassPyramid(pos,n,ray,vis,gloss);
        if(mat==28) {
            float aa=max(.001,fwidth(st.x)*2.1);
            float stripe=1.-smoothstep(.235-aa,.235+aa,abs(fract(st.x*2.9)-.5));
            rgb=mix(rgb,light*vec3(.84,.789,.69),stripe*.67*(1.-smoothstep(.2,.52,aa)));
            if(lighting==2) rgb+=vec3(.25,.113,.048)*st.y;
        }
        if(mat==29) rgb=poolSurface(pos,ray,st,tag,dist,vis,gloss);
#ifndef IK_OPAQUE
        if(mat==30) {
            vec4 spray=fountainSpray(st,pos,ray,n,dist,tag,vis);
            coverage=spray.a;
            if (paris==1 && abs(pos.x-7972.)<6. && abs(pos.z+831.42)<6.) {
                coverage=min(.88,coverage*(tag==2 ? 1.95 : 1.55));
                spray.rgb+=vec3(.076,.097,.108)*(lighting==2 ? .82 : 1.);
            }
            rgb=spray.rgb;
        }
#endif
        if(mat==31 && tag==22) rgb=mandelaGrass(pos,rgb,light,dist);
        else if(mat==31 && tag==23) rgb=clippedHedge(pos,rgb,n,dist);
        else if(mat==31 && dist<187.) {
            vec4 turf=layer(pos.xz*.31,2.);
            rgb=mix(rgb,turf.rgb*light,.44*(1.-smoothstep(66.,187.,dist)));
        }
        if(mat==17 && lighting==2)
            rgb+=ironFloodlight(pos,n);
        if(mat==19) {
            vec3 r=reflect(ray,n);
            float rim=pow(1.-clamp(-dot(ray,n),0.,1.),3.);
            rgb=mix(rgb*.69,atmosphere(r)*vec3(.67,.83,.97),.16+.28*smoothstep(-.06,.37,r.y)+.34*rim);
        }
#endif
        if(!resident && (mat==8||mat==20||(mat==21 && tag!=250)) && dist<220.) {
            if(pier<.999)rgb=mix(parisStone(rgb,pos,n,dist,mat==20),rgb,pier);
            // IKP2 detail group 6 sits above the resident bit range.
            if(mat==8 && tag==216 && dist<178.) rgb=westPortal(rgb,pos,n,6,dist);
            if(mat==8 && dist<85.) rgb=galleryStone(rgb,pos,n,dist);
        }
#ifndef IK_TRIM
        if(resident && mat<39 && mat!=25 && mat!=29) {
            rgb=monumentFinish(rgb,pos,n,ray,st,tag,dist,vis,gloss);
            if(effects.w>.5 && tag>0 && mat!=17 && mat!=14) rgb=festiveStone(rgb,tag,n);
        }
#endif
    }
#ifdef IK_REFLECTED
    // The refraction filter needs the projected height, even for an
    // opaque surface. Never put the main view's temporal depth here.
    coverage=clamp(12.*pos.y*gl_FragCoord.w,0.,1.);
#elif defined(IK_GLAZING)
    // Keep continuous Fresnel coverage on the entire pane. MSAA still
    // covers actual geometric edges, including each iron glazing bar.
    coverage=beaubourgGlass(tag,n,ray,dist);
#elif defined(IK_OPAQUE)
    // Store logarithmic view depth in the resolved alpha channel only
    // during temporal filtering. Keep the water and vehicle codes reserved.
    if (effects.z>.5) {
        // The visible shelf may be behind the pane. Only reproject that
        // virtual point. Do not write gl_FragDepth or move the glass itself.
        float eyeW=gl_FragCoord.w;
        if(rvTravel>0.) eyeW*=dist/(dist+rvTravel);
        coverage=clamp((5.-log2(eyeW))/18.,4./255.,248./255.);
    }
#else
    if(coverage<=0.) discard;
    if(coverage<1.) {
        if(tiles.x>1.5) {
            // Screen-fixed phase, shared by every frame. Reserve alpha for
            // temporal depth and the reflected height at the water's edge.
            float phase=fract(52.982*fract(dot(floor(gl_FragCoord.xy),vec2(.06711056,.00583715))));
            int mask=areaMask4(coverage,phase,0);
            if(mask==0) discard;
            gl_SampleMask[0]=mask;
        } else if(coverage<.48 && (mirror || !(mat==24 && (tag==241 || tag==242)))) discard;
    }
    if(mirror) coverage=clamp(12.*pos.y*gl_FragCoord.w,0.,1.);
    else if(effects.z>.5)
        coverage=mat==30 ? 0. : clamp((5.-log2(gl_FragCoord.w))/18.,4./255.,248./255.);
#endif
    if (lighting==2 && paris==1 && pos.x>5650. && pos.x<6710. && pos.z> -1350. && pos.z<530.) {
        if (mat==21 || mat==0 || mat==8 || mat==38)
            rgb+=xiEvening(pos,n,c)*(1.-.52*storm);
        if (mat==33 && abs(pos.x-6585.)<22. && abs(pos.z+122.)<20. && pos.y<16.)
            rgb+=vec3(1.09,.696,.292);
    }
    // Bell tower, tympanum and civic entrance at Jules Joffrin.
    if (lighting==2 && paris==1 && pos.x>4015. && pos.x<4102. && pos.z> -4046. && pos.z< -3905. &&
        (mat==21 || mat==0 || mat==8 || mat==38)) {
        float a=xiWash(pos,n,vec3(4044.38,31.,-3918.37),vec2(.34,-.94),vec3(18.,30.,5.4),5.5);
        a+=xiWash(pos,n,vec3(4061.42,30.,-3961.28),vec2(-.371,.928),vec3(14.,25.,5.4),5.8);
        vec3 t=pos-vec3(4088.82,46.,-4030.84);
        a+=.29*(1.-smoothstep(5.,8.,length(t.xz)))*smoothstep(-2.,4.,t.y)*(1.-smoothstep(13.,20.,t.y));
        rgb+=c*vec3(.89,.59,.35)*a*(1.-.52*storm);
    }
    if(lighting==2 && mat!=14) rgb+=c*m2PlatformLight(pos,n.y);
    // Warm grazers along the west front, belfry and civic portico.
    if (lighting==2 && paris==1 && pos.x>7090. && pos.x<8040. && pos.z> -1270. && pos.z< -260. &&
        (mat==21 || mat==0 || mat==8 || mat==38)) {
        float a=0.;
        if (pos.z< -1190. && pos.x<7150.) {
            a=xiWash(pos,n,vec3(7124.,39.,-1234.),vec2(-.93674,.35),vec3(15.,31.,4.),5.64);
            vec3 t=pos-vec3(7129.62,65.,-1236.1);
            a+=.29*(1.-smoothstep(7.5,10.,length(t.xz)))*smoothstep(-2.,5.,t.y)*
               (1.-smoothstep(20.,46.,t.y));
        } else if (pos.x>7980. && pos.z< -800.)
            a=xiWash(pos,n,vec3(8009.,59.45,-851.85),vec2(-.885,.466),vec3(29.,34.,5.),4.48);
        else if (pos.x<7320. && pos.z> -312.)
            a=xiWash(pos,n,vec3(7296.,28.,-292.),vec2(-.885,.465),vec3(16.,13.,4.),4.);
        else if (pos.x>7525. && pos.x<7580. && pos.z> -453. && pos.z< -384.)
            a=.57*xiWash(pos,n,vec3(7548.,56.,-423.),vec2(-.885,.465),vec3(24.,20.,6.),5.);
        rgb+=c*vec3(1.,.693,.391)*a*(1.-.52*storm);
    }
    // Two glazed sheds above the platforms. Filtered light under the
    // skylights and warm pools under the pendants share the same local axes.
    if(paris==1 && pos.x>6010. && pos.x<6750. && pos.z>850. && pos.z<1690. && pos.y<36.) {
        bool night=lighting==2;
        float diffuse=0.;
        if(pos.z>1300.) {
            vec2 d=pos.xz-vec2(6086.5,1414.1);
            vec2 uv=vec2(dot(d,vec2(.646,-.763)),dot(d,vec2(.763,.646)));
            float span=abs(mod(uv.x,43.6)-21.8);
            float under=1.-smoothstep(33.9,34.49,pos.y+.428*span);
            float end=(1.-smoothstep(195.,201.,uv.y))*smoothstep(-16.,1.,uv.y);
            float mask=smoothstep(-.8,1.,uv.x)*(1.-smoothstep(86.7,88.,uv.x));
            float pane=1.-smoothstep(8.,20.,span);
            float pools=.5+.5*cos(.314159*uv.y-3.21);
            diffuse=mask*under*end*(night ? .18+.085*pools+.07*pane : .19+.145*pane);
            if(mat==0 && (tag==232 || tag==233)) {
                // Painted metal and the continuous train windows have no stone grain.
                float rim=1.-clamp(abs(dot(ray,n)),0.,1.);
                vec3 r=reflect(ray,n);
                vec3 sheen=vec3(.29,.387,.5)*(.4+.56*smoothstep(-.22,.58,r.y));
                sheen*=night ? .37 : 1.;
                rgb=tint.rgb*light+sheen*(tag==233 ? .36+.4*rim*rim : .061+.22*rim*rim);
                c=tint.rgb;
            }
            if(mat==0 && tag==235) {
                vec3 transmission=night ? vec3(.115,.151,.22) : vec3(.665,.764,.855);
                rgb=transmission*(1.-.4*storm)*(.86+.14*pane);
            }
            if(mat==0 && tag==234) rgb+=vec3(.7,.04,.01);
        } else if(pos.x>6400. && pos.x<6476. && pos.z<957.) {
            vec2 d=pos.xz-vec2(6437.75,920.5);
            vec2 uv=abs(vec2(dot(d,vec2(.470,-.883)),dot(d,vec2(.883,.470))));
            float mask=(1.-smoothstep(22.,24.5,uv.x))*(1.-smoothstep(15.,17.25,uv.y));
            diffuse=mask*(1.-smoothstep(13.45,17.1,pos.y))*(night ? .227 : .288);
        }
        rgb+=c*(night ? vec3(1.,.823,.609) : vec3(1.,.955,.897))*diffuse*
             (.81+.19*n.y)*(1.-.24*storm);
        if(mat==0 && tag==231)
            rgb+=night ? vec3(.68,.57,.39) : vec3(.34,.36,.38);
    }
    // Gare de Lyon, Ledru-Rollin and Aligre. Use material tags only inside
    // this district, preserving the original lighting of the rest of Paris.
    if (lighting==2 && paris==1 && pos.x>6010. && pos.x<6750. && pos.z>850. && pos.z<1690.) {
        if(mat==0 && tag==229) rgb+=vec3(.90,.90,.76);
        else if(mat==0 && tag==230) rgb+=vec3(.38,.17,.046);
        else if(mat==0 && tag==236) rgb+=vec3(.124,.064,.023);
        else if(mat==21 || mat==0 || mat==8 || mat==38) {
            float a=0.;
            if(pos.z>1310. && pos.x<6160.) {
                a=xiWash(pos,n,vec3(6102.56,12.,1370.56),vec2(-.763,-.646),vec3(43.,32.,5.4),7.61);
                vec3 d=pos-vec3(6078.3,11.7,1401.69);
                float r=length(d.xz);
                a+=smoothstep(1.,9.,d.y)*(1.-smoothstep(6.6,10.2,r))*
                   (.21+.21*smoothstep(23.,35.,d.y))*(.63+.37*abs(n.y));
            } else if(pos.z<994. && pos.x<6200.)
                a=xiWash(pos,n,vec3(6178.5,6.6,964.),vec2(.879,.477),vec3(11.,33.,5.),3.42);
            else if(pos.z<985. && pos.x>6390.)
                a=xiWash(pos,n,vec3(6452.6,8.15,929.6),vec2(.883,.470),vec3(16.,16.,3.),4.);
            rgb+=c*vec3(1.,.693,.391)*a*(1.-.52*storm);
        }
    }
    if(paris==1 && lighting==2 && mat==0 && tag==2 && n.y>.68 &&
       pos.z< -4140. && pos.z> -4200. && dist<124.) {
        rgb+=c*clignancourtPavement(pos)*(1.-smoothstep(75.,124.,dist));
    }
    vec3 bare=rgb;
    if(storm>0.) rgb=weather(rgb,n,ray,vis,mat,gloss);
#ifndef IK_TRIM
#ifndef IK_GLAZING
    // Footings that cross the waterline use this pass in the mirror too.
    if(paris==1 && (mat==5 || mat==20 || mat==8 || mat==21)) rgb+=c*seineLight(pos,n.y,dist);
#endif
    if(effects.x>.5 && (mat==5 || (paris==1 && mat==20)) && n.y>.55 && dist<174.) {
        // Pont Neuf: the wall gradually turns towards the street lamps.
        // Fade in at the slope cutoff instead of drawing a hard orange edge.
        float spill=mat==20 && tag==233 ? smoothstep(.55,.82,n.y) : 1.;
        rgb+=spill*roadLights(pos,ray,dist,gloss,rgb,bare);
    }
    if(paris==1 && ((mat==20 && tag==226) || (mat==43 && (tag==227 || tag==228))))
        rgb=etoileBore(tag,st,tint.rgb,rgb);
#endif
    // Apply the same display transform as the near pass before adding
    // sky radiance. Otherwise contrast and the shoulder wash out proxies.
    float extinction=ikCityFade(dist,eyeTime.y,paris);
    if(paris==1) extinction=max(extinction,ikParisMist(pos.xz,dist,options.zw));
    rgb=ikAir(displayColor(rgb),ray,solar,lighting==2,options.zw,paris,dist,
              .5*(pos.y+abs(eyeTime.y)),extinction);
    color=vec4(rgb,coverage);
}
