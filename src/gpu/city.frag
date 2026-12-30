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
    bool paved=mat==5||mat==20;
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
        color=vec4(ikBackdrop(base,ray,solar,lighting==2,options.zw,dist,
                              .5*(pos.y+abs(eyeTime.y))),a);
        return;
    }
#endif
    if(paris==1 && mat==20) n=petitPontReturn(pos,n);
    if(dot(ray,n)>0.&&mat!=5) n=-n;
    float vis=sceneVisibility(pos,n,dist);
    vec3 fillTransfer=skyTransfer(pos,n,dist);
    vec3 c=tint.rgb;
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
    if(mat>=45 && mat<=49 && !mirror)
        rgb=streetFront(rgb,st,mat,tag,pos,n,ray,dist,lighting,gloss);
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
    rgb=ikAir(displayColor(rgb),ray,solar,lighting==2,options.zw,paris,dist,
              .5*(pos.y+abs(eyeTime.y)),ikCityFade(dist,eyeTime.y,paris));
    color=vec4(rgb,coverage);
}
