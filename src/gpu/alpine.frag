#version 450
#extension GL_GOOGLE_include_directive : require
#include "airlight.glsl"
layout(location=0) in vec3 pos;
layout(location=1) in vec3 n;
layout(location=2) in vec3 c;
layout(location=3) flat in int surface;
layout(location=0) out vec4 color;
layout(set=2,binding=0) uniform sampler2DShadow shade;
layout(set=2,binding=1) uniform sampler2DArray materials;
layout(std140,set=3,binding=0) uniform Scene {
    mat4 vp; vec4 eyeTime; vec4 sunLight; vec4 options; mat4 sunVP; vec4 tiles; vec4 effects;
    vec4 race; vec4 stations[2];
};
layout(set=2,binding=2) uniform sampler2DShadow nearShade;
layout(set=2,binding=3) uniform sampler2DArray bounceMap;
layout(set=2,binding=4) uniform sampler2DShadow movingShade;
layout(set=2,binding=5) uniform sampler3D localLight;
#include "lighting.glsl"

float hash(vec2 p) {
    vec3 a=fract(p.xyx*vec3(.1031,.103,.0973));
    a+=dot(a,a.yzx+33.33);
    return fract((a.x+a.y)*a.z);
}
float noise2d(vec2 p) {
    vec2 i=floor(p), f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1.,0.)),f.x),
               mix(hash(i+vec2(0.,1.)),hash(i+1.),f.x),f.y);
}

// A broad colour field breaks up the repeated tiles. Project the rock
// along the face of the slopes to keep detail on the near-vertical banks.
vec3 mountain(inout vec3 N,inout float gloss,out vec2 finish) {
    vec2 p=pos.xz;
    float field=noise2d(p*.018);
    vec2 strata=vec2(p.x*.86+p.y*.6,pos.y*.91+p.x*.23-p.y*.18);
    float bands=noise2d(strata*vec2(.045,.28));
    vec3 w=N*N;
    w=w*w/max(.001,dot(w,w));
    float stone=texture(materials,vec3(pos.zy*.189,0)).a*w.x+
                texture(materials,vec3(p*.211,0)).a*w.y+
                texture(materials,vec3(pos.xy*.194,0)).a*w.z;
    vec4 meadow=texture(materials,vec3(p*.127,2));
    float variation=.55*field+.45*bands+.42*(stone-.31);
    float slope=N.y+.22*(variation-.5);
    float grass=smoothstep(.47,.80,slope)*(1.-smoothstep(22.,106.,pos.y+28.*(field-.5)));
    float shore=smoothstep(.42,2.7,pos.y+.92*(variation-.5));
    float snowline=smoothstep(120.,165.,pos.y+81.*(variation-.5));
    float frost=max(snowline,options.w)*smoothstep(.36,.79,slope);
    vec3 rock=mix(vec3(.21,.237,.263),vec3(.584,.55,.49),variation);
    rock*=.71+.93*stone;
    vec3 lawn=meadow.rgb*mix(vec3(.59,.79,.78),vec3(1.05,1.,.86),field);
    vec3 base=mix(rock,lawn,grass*shore);
    base*=mix(vec3(.51,.55,.59),vec3(1.),smoothstep(.04,.77,pos.y));
    vec3 snow=mix(vec3(.69,.75,.81),vec3(.935,.963,1.),variation);
    base=mix(base,snow,frost);
    gloss=mix(.06+.31*(1.-shore)+.21*options.z,.12,frost);
    // Mip-filtered tangent slopes from the same material array as the
    // other maps. Keep the snow softer and the aggregate rougher.
    vec4 gravel=texture(materials,vec3(p*.211,8));
    vec4 turf=texture(materials,vec3(p*.127,10));
    vec4 grain=mix(gravel,turf,grass*shore);
    vec2 bump=(grain.rg-128./255.)*mix(.74,.12,frost);
    finish=mix(vec2(grain.b-.34*gloss,grain.a),vec2(.81,.985),frost);
    N=normalize(N+vec3(bump.x,0.,bump.y));
    return base;
}

vec3 cabinLight(vec3 q) {
    q.z=abs(q.z);
    vec3 door=q-vec3(-3.44,2.57,0.);
    vec3 lamp=q-vec3(-6.4,1.16,3.78);
    vec3 window=q-vec3(-3.26,1.6,1.9);
    float glow=.34/(.48+dot(door,door))+.41/(.66+dot(lamp,lamp))+.18/(.8+dot(window,window));
    return vec3(1.,.53,.17)*glow;
}

void main(){
    if(options.y>.5 && pos.y<-.01) discard;
    vec3 ray=pos-eyeTime.xyz;
    float dist=max(.001,length(ray));
    ray/=dist;
    bool night=sunLight.w==2.;
    float storm=options.z+options.w;
    vec3 N=normalize(n), base=c, emission=vec3(0.);
    float vis=storm<.99?sceneVisibility(pos,N,dist):1.;
    vec2 finish=vec2(.67,1.);
    float metal=0.;
    float gloss=.15+.29*options.z, occ=1.;
    if(surface==1) {
        occ=c.r;
        vis*=c.g;
        base=mountain(N,gloss,finish);
    } else if(surface==7) {
        gloss=.02;
        base=mix(c,vec3(.78,.83,.88),.86*options.w);
    } else if(surface==3 || surface==9 || surface==16) {
        emission=c*(night?1.46:.77);
    } else if(surface>=10 && surface<=12) {
        int ring=surface-10;
        emission=ring<int(race.x)?vec3(.08,.99,.82):
                 ring==int(race.x)?vec3(1.,.861,.435):vec3(.78,.393,.18);
        base=emission*.32;
    } else if(surface==15) {
        base=mix(vec3(.11,.18,.23),vec3(.69,.79,.9),smoothstep(-.15,.42,reflect(ray,N).y));
        emission=night?c*.96:c*.12;
        gloss=.56;
    } else {
        vec3 q=pos-stations[pos.x>0.?0:1].xyz;
        q.x*=sign(pos.x);
        if(surface==8) {
            vec2 uv=abs(N.y)>.75?q.zx:vec2(abs(N.x)>.7?q.z:q.x,q.y);
            if(filmQuality.x>.5 && dist<32. && options.y<.5) {
                vec3 r=ray;
                r.x*=sign(pos.x);
                vec2 along=abs(N.y)>.75?r.zx:vec2(abs(N.x)>.7?r.z:r.x,r.y);
                float height=texture(materials,vec3(uv*vec2(.18,.83),7)).a;
                uv+=along*(.019*(.55-height)/max(.4,abs(dot(N,ray))))*(1.-smoothstep(8.,32.,dist));
            }
            float grain=texture(materials,vec3(uv*vec2(.18,.83),7)).a;
            base*=.77+.63*grain;
            vec4 detail=texture(materials,vec3(uv*vec2(.18,.83),15));
            finish=detail.ba;
            vec2 g=(detail.rg-128./255.)*.8;
            vec3 offset=abs(N.y)>.75?vec3(g.y,0.,g.x):
                        abs(N.x)>.7?vec3(0.,g.y,g.x):vec3(g,0.);
            offset.x*=sign(pos.x);
            N=normalize(N+offset-N*dot(offset,N));
            occ=.83+.17*smoothstep(.0,.63,q.y);
            occ*=1.-.24*smoothstep(1.7,3.32,q.y)*(1.-abs(N.y));
        }
        if(surface==8 || surface==0) {
            if(night) emission=cabinLight(q);
            float snow=options.w*smoothstep(.54,.91,N.y)*smoothstep(.06,.68,pos.y);
            base=mix(base,vec3(.76,.826,.894),snow);
            finish=mix(finish,vec2(.82,1.),snow);
        }
        if(surface==4 || surface==14) {
            gloss=.09+.27*options.z;
            finish.x=.44;
            metal=.54;
        }
    }

    float sky=.5+.5*N.y;
    vec3 ambient=mix(vec3(.32,.30,.29),vec3(.54,.65,.82),sky)*occ;
    ambient=mix(ambient,vec3(.58,.65,.72)*(.9+.16*N.y)*occ,.85*storm);
    ambient*=skyTransfer(pos,N,dist);
    float cloud=noise2d(pos.xz*.005+eyeTime.w*vec2(.012,-.005));
    float direct=vis*(1.-storm)*(.78+.22*smoothstep(.12,.59,cloud));
    vec3 sun=vec3(.91,.66,.42);
    vec3 rgb=base*(ambient+sun*direct*max(dot(N,sunLight.xyz),0.));
    float highlight=max(0.,dot(reflect(ray,N),sunLight.xyz));
    rgb+=sun*gloss*direct*pow(highlight,32.);
    if(options.y<.5 && dist<95. && (surface==0 || surface==1 || surface==4 ||
                                    surface==8 || surface==14)) {
        vec3 physical=pbrLight(base,N,-ray,ambient,sunEnergy(sun)*direct,
                               finish.x-.19*options.z,metal,finish.y);
        rgb=mix(physical,rgb,smoothstep(53.,95.,dist));
    }
    if(night) rgb*=vec3(.46,.53,.69);
    rgb+=emission;
    if(surface==16) rgb=mix(rgb,vec3(.2,.14,.08),smoothstep(42.,90.,dist));
    rgb=ikAir(rgb,ray,sunLight.xyz,night,options.zw,2,dist,.5*(pos.y+abs(eyeTime.y)),
              smoothstep(2560.,3050.,dist));
    rgb=max(vec3(.0),(rgb-.31)*(night?1.048:1.115)+.31);
    rgb+=vec3(.008,.015,.028)*(1.-smoothstep(.0,.43,rgb.g));
    vec3 shoulder=max(rgb-.704,0.);
    float depth=effects.z>.5 && surface!=7?clamp((5.-log2(gl_FragCoord.w))/18.,4./255.,248./255.):1.;
    if(options.y>.5) depth=clamp(12.*pos.y*gl_FragCoord.w,0.,1.);
    color=vec4(min(rgb,.704)+shoulder/(1.+shoulder*3.378),depth);
}
