#version 450
#extension GL_GOOGLE_include_directive : require
#include "airlight.glsl"
layout(location=0) in vec3 pos;
layout(location=1) in vec3 n;
layout(location=2) in vec3 c;
layout(location=3) flat in int surfaceCode;
layout(location=4) flat in float brake;
layout(location=5) flat in int vehicle;
layout(location=6) flat in float roadFade;
layout(location=7) in vec4 seat;
layout(location=0) out vec4 color;
layout(set=2,binding=0) uniform sampler2DShadow shade;
layout(std140,set=3,binding=0) uniform Scene {
    mat4 vp;
    vec4 eyeTime;
    vec4 sunLight;
    vec4 options;
    mat4 sunVP;
    vec4 tiles;
    vec4 effects;
};
layout(set=2,binding=1) uniform sampler2DShadow nearShade;
layout(set=2,binding=2) uniform sampler2DArray bounceMap;
layout(set=2,binding=3) uniform sampler2DShadow movingShade;
layout(set=2,binding=4) uniform sampler3D localLight;
layout(set=2,binding=5) uniform sampler2DArray stoneMaps;
#include "lighting.glsl"

// At dusk the upper branches on the opposite bank are 125-165 m along
// the sun ray from the waterline at Iéna. A 0.53 degree solar disc subtends
// a 0.58-0.76 m radius there. Integrate the static map over that footprint
// in light space. The same samples follow the boat in the planar mirror.
float hullVisibility(vec3 p,vec3 N,float dist) {
    float cosine=dot(N,sunLight.xyz);
    vec3 receiver=p+N*mix(.07,.22,1.-cosine);
    vec3 q=(sunVP*vec4(receiver,1.)).xyz;
    float edge=max(abs(q.x),abs(q.y));
    if(edge>1. || q.z<0. || q.z>1.) return 1.;
    q=vec3(.5+q.x*.5,.5-q.y*.5,q.z-.00011);
    // Two equal-area quadrature rings, bilinearly filtered. The fixed
    // cascade is 640 m wide. No screen-space or time-varying rotation.
    const vec2 taps[6]=vec2[6](vec2(.255,0.),vec2(0.,.255),
        vec2(.50,.207),vec2(-.207,.50),vec2(.207,.50),vec2(-.50,.207));
    float fixedLight=0.;
    for(int i=0;i<6;++i) {
        vec3 delta=vec3(taps[i]/640.,0.);
        fixedLight+=textureLod(shade,q+delta,0.)+textureLod(shade,q-delta,0.);
    }
    fixedLight=mix(fixedLight/12.,1.,smoothstep(.85,1.,edge));
    if(dist>=32. || fixedLight==0.) return fixedLight;

    // Rub rails, fenders and moorings are close to the plating. Retain
    // their small receiver-plane footprint in the separate dynamic map.
    q=(nearSunVP*vec4(p+N*(.012+.043*(1.-cosine)),1.)).xyz;
    q=vec3(.5+q.x*.5,.5-q.y*.5,q.z-.000008);
    vec2 slope=(mat3(nearSunVP)*N).xy*vec2(48.,-48.);
    slope*=96./(2600.*max(.18,cosine));
    vec2 a=vec2(.65,.27)/vec2(textureSize(movingShade,0));
    vec2 b=vec2(-a.y,a.x);
    vec3 dx=vec3(a,dot(a,slope)),dy=vec3(b,dot(b,slope));
    float moving=.25*(textureLod(movingShade,q+dx,0.)+textureLod(movingShade,q-dx,0.)+
                      textureLod(movingShade,q+dy,0.)+textureLod(movingShade,q-dy,0.));
    return mix(min(fixedLight,moving),fixedLight,smoothstep(22.,32.,dist));
}
// Dark fabric behind the glass. Both rows fade to the ordinary tinted
// material before their projected size is too small to resolve.
float upholstery(vec4 seat) {
    vec2 p=seat.xy/max(.04,seat.z);
    vec2 q=vec2(abs(abs(p.x)-seat.w),p.y);
    // Keep headrest widths in metres even as the row spacing changes.
    vec2 pad=max(vec2(q.x,abs(q.y-.05))-vec2(.064,.046),vec2(0.));
    float rest=1.-smoothstep(.00045,.0041,dot(pad,pad));
    float shoulder=1.-smoothstep(.17,.254,q.x+1.8*max(0.,q.y+.12));
    return max(shoulder,rest);
}

// The glass reflects a projection of the opposite platform screen. Intersect
// the reflected ray with its plane and the strip light above the platform.
// Both are locked to the actual station bays, not the carriage or the camera.
vec3 m2Gallery(vec3 ray,float dist) {
    if(dist>57. || pos.z< -3034. || pos.z> -2947.) return vec3(0.);
    bool west=abs(pos.x-4473.)<48.;
    if(!west && abs(pos.x-5198.5)>46.) return vec3(0.);
    vec3 d=pos-(west?vec3(4473.,39.38,-2962.41):vec3(5198.5,33.42,-3022.64));
    vec2 axis=west?vec2(.994838,-.101474):vec2(.999901,.014099);
    vec2 along=quayFrame(d.xz,axis),view=quayFrame(ray.xz,axis);
    float facing=view.y*sign(along.y);
    float fade=smoothstep(.15,.43,facing)*(1.-smoothstep(27.,57.,dist));
    if(fade<=0.) return vec3(0.);
    float end=west?39.8:37.8,bay=end*.1;
    float width=west?8.149:7.626;
    vec2 wall=vec2(along.x,d.y)+vec2(view.x,ray.y)*(width-abs(along.y))/facing;
    float span=1.-smoothstep(end-.7,end+.8,abs(wall.x));
    float post=abs(mod(wall.x+bay*.25,bay*.5)-bay*.25);
    float beam=1.-smoothstep(.038,.148,post);
    float pane=smoothstep(1.93,2.1,wall.y)*(1.-smoothstep(5.,5.18,wall.y));
    float bar=1.-smoothstep(.024,.092,min(abs(wall.y-2.67),abs(wall.y-3.92)));
    vec3 reflected=mix(vec3(.029,.031,.047),vec3(.012,.036,.094),pane);
    reflected+=vec3(.087,.087,.095)*max(beam,bar);
    float t=(4.699-d.y)/max(ray.y,.015);
    vec2 fixture=along+view*t;
    float run=abs(mod(fixture.x+.5*bay,2.*bay)-bay);
    float lamp=(1.-smoothstep(bay*.5-.51,bay*.5-.32,run))*
               (1.-smoothstep(.048,.15,abs(abs(fixture.y)-5.41)))*
               (1.-smoothstep(end-.4,end,abs(fixture.x)));
    return fade*(span*reflected+lamp*vec3(.45,.44,.38));
}

// Two depths inside the car, with the opposite pane behind the closer
// grab rails. Fixed widths in metres. The door leaves have no fixed poles.
vec3 m2Interior(float dist,float rim,vec3 ray) {
    vec2 slope=vec2(seat.z,pos.y-eyeTime.y)/max(.01,max(.22*dist,seat.w));
    vec2 farWall=seat.xy+2.25*slope;
    vec2 rail=seat.xy+.63*slope;
    float detail=(1.-smoothstep(27.,64.,dist))*smoothstep(.16,.39,seat.w/max(.01,dist));
    float pad=.018+.0015*min(dist,45.);
    float x=abs(mod(farWall.x+.88,1.76)-.88);
    vec2 q=abs(vec2(x,farWall.y-2.12))-vec2(.62,.36);
    float edge=length(max(q,0.))-.09;
    float pane=1.-smoothstep(-pad,pad,edge);
    float trim=1.-smoothstep(.021,.021+pad,abs(edge));
    float railX=mod(rail.x+.88,1.76)-.88;
    float pole=1.-smoothstep(.018,.021+pad,abs(railX));
    float ceiling=smoothstep(2.27,2.65,seat.y);
    vec3 glow=mix(vec3(.227,.192,.15),vec3(.54,.496,.408),ceiling);
    float shade=1.-smoothstep(1.73,2.,farWall.y);
    glow+=vec3(.108,.094,.069)*smoothstep(1.64,2.1,seat.y);
    vec3 cabin=mix(glow,vec3(.062,.085,.097),shade*.68);
    cabin=mix(cabin,vec3(.043,.069,.094)+.13*glow,.81*pane);
    cabin*=1.-.49*trim;
    cabin=mix(cabin,mix(vec3(.076,.097,.116),vec3(.48,.445,.384),
                        smoothstep(-.02,.024,railX)),pole*.86);
    return mix(glow,cabin,detail)*(1.-.86*rim)+m2Gallery(ray,dist);
}

void main() {
    bool hull=surfaceCode==13 || surfaceCode==14;
    int surface=hull ? (surfaceCode==13 ? 0 : 4) : (surfaceCode==15 ? 0 : surfaceCode);
    if(surfaceCode==16) surface=1;
    if(options.y>.5 && pos.y<-.01) discard;
    // Fixed screen-door pattern, also in reflections. No per-frame noise
    // or alpha blending that could corrupt the temporal motion tag.
    if(roadFade>0. && roadFade>=fract(52.982*fract(dot(floor(gl_FragCoord.xy),vec2(.06711,.005837)))))
        discard;
    if(surface==11) {
        float a=max(0.,1.-dot(n.xy,n.xy))*n.z;
        if(a<.03) discard;
        color=vec4(c*(sunLight.w>1.5?.6:1.),a);
        return;
    }
    if(surface==8) {
        vec3 paint=c;
        if(abs(n.z)>1.5) {
            // Tuileries murals. The cone broadens towards the plinth.
            float x=mod(n.x+1.09,4.)-2.;
            float high=smoothstep(.32,4.27,n.y);
            float pool=exp2(-x*x*(.56+1.48*high));
            vec3 strip=n.z>0.?vec3(1.,.844,.63):vec3(.67,.872,1.);
            paint*=.86+strip*(.16+(.36+.51*high)*pool);
        }
        color=vec4(clamp(paint*(sunLight.w>1.5?1.18:1.04),0.,1.),1.);
        return;
    }
    if(surface==5) {
        // Figure::shadow interpolates an ellipse in the local walking frame.
        // Leave the ordinary upwards-facing vehicle shadows alone.
        float a=.34;
        if(abs(n.y+.6)<.001) {
            vec2 uv=n.xz*1.25;
            float radius=dot(uv,uv);
            vec2 feet=vec2(abs(uv.x)-.32,uv.y);
            a=.21*(1.-smoothstep(.0,.88,radius))+
              .26*(1.-smoothstep(.0,.29,dot(feet,feet)));
            // A stride extends beyond the two standing heel centres.
            // Soften the contact lengthwise while crossing the warning strip.
            vec2 stepFoot=feet*vec2(1.,.62);
            a+=.135*seat.w*(1.-smoothstep(.0,.37,dot(stepFoot,stepFoot)));
            // The street and mirror passes still write fragment depth.
            if(a<.012) discard;
        }
        color=vec4(c,a);
        return;
    }
    vec3 delta=pos-eyeTime.xyz;
    float dist=length(delta);
    vec3 v=delta/max(.001,dist);
    vec3 h=normalize(n);
    if(dot(h,v)>0.)h=-h;
    vec3 sun=sunLight.xyz;
    bool blue=sunLight.w>1.5;
    float shadow;
    if(hull && blue && dot(h,sun)>0.)
        shadow=hullVisibility(pos,h,dist);
    else
        shadow=sceneVisibility(pos,h,dist);
    float day=blue?.48:1.;
    float weather=options.z+options.w;
    float ndl=max(0.,dot(h,sun))*shadow;
    float rim=pow(clamp(1.-abs(dot(v,h)),0.,1.),3.);
    vec3 ray=reflect(v,h);
    float spec=pow(max(0.,dot(ray,sun)),72.)*shadow;
    vec3 ambient=mix(vec3(.39,.375,.385),vec3(.65,.756,.89),.5+.5*h.y);
    ambient*=skyTransfer(pos,h,dist);
    vec3 warm=vec3(.77,.57,.35)*(1.-.84*weather);
    vec3 rgb=c*(ambient+warm*ndl);
    bool closeBody=options.y<.5 && dist<95. && (surface==0 || surface==1 || surface==4);
    float blend=closeBody?1.-smoothstep(54.,95.,dist):0.;
    if(closeBody) {
        float roughness=surface==1?.25:surface==4?.36:.8;
        vec3 physical=pbrLight(c,h,-v,ambient,sunEnergy(warm)*shadow,roughness,
                               surface==4?.26:0.,1.);
        rgb=mix(rgb,physical,blend);
        spec*=1.-blend;
    }
    vec3 cloud=mix(vec3(.48,.57,.65),vec3(.784,.823,.859),options.w);
    if(surface==1 || surface==4) {
        vec3 horizon=blue?vec3(.86,.43,.33):vec3(.97,.79,.61);
        vec3 zenith=blue?vec3(.19,.28,.54):vec3(.47,.661,.924);
        vec3 reflected=mix(horizon,zenith,smoothstep(-.05,.51,ray.y));
        reflected=mix(vec3(.17,.18,.19),reflected,smoothstep(-.21,.05,ray.y));
        reflected=mix(reflected,cloud,weather);
        if(surfaceCode==1 && dist<43. && seat.z>.1) {
            float contrast=(1.-smoothstep(27.,43.,dist))*smoothstep(.10,.27,seat.z);
            float fabric=contrast*upholstery(seat);
            rgb*=1.+.10*contrast-.45*fabric;
            reflected*=1.-.19*fabric*(1.-rim);
        }
        rgb=surface==1
           ? mix(rgb*.72,reflected,.21+.61*rim)+.82*spec*(1.-weather)
           : mix(rgb,reflected,.14+.27*rim)+.67*spec*(1.-weather);
    } else if(surface==2 || surface==3) {
        // Parked vehicles retain a dark lens and a small sun reflection.
        if(brake<0.) rgb=rgb*.27+spec*.18*(1.-weather);
        else rgb=c*(surface==2?1.63:1.04+brake*1.1)/day;
    } else if(surface==0) {
        rgb+=.135*spec+.06*rim;
        rgb=mix(rgb,vec3(.8,.87,.94),options.w*.45*smoothstep(.82,.99,h.y));
    }
    if(surfaceCode==15) {
        // The real limestone atlas has prefiltered mips. Unwrap the
        // underside of each arch in metres. Near the piers an equal step
        // along the deck spans a longer distance on the steep soffit.
        vec2 st=quayFrame(pos.xz-vec2(95.98,-375.43),vec2(.703092,.711099));
        float u=mod(st.x,31.166)-15.583;
        vec2 stone=vec2(st.y,u*(1.+.00142*u*u));
        float grain=texture(stoneMaps,vec3(stone*.327,1.)).a-.67;
        float patina=texture(stoneMaps,vec3(stone*.079,1.)).a-.67;
        rgb*=1.+(.52*grain+.36*patina)*(1.-smoothstep(27.,60.,dist));
    }
    if(surface==12) {
        // A metre-based frame for the vertical facing and the flat coping.
        // Match neighbouring blocks. Use the fixed normal, never the view.
        bool top=abs(n.y)>.68;
        vec2 st=top ? pos.xz : vec2(abs(n.z)>abs(n.x)?pos.x:pos.z,pos.y);
        float grain=texture(stoneMaps,vec3(st*.327,1.)).a-.67;
        float patina=texture(stoneMaps,vec3(st*.088,1.)).a-.67;
        float runoff=texture(stoneMaps,vec3(st*vec2(.132,.017),0.)).a-.32;
        float streak=smoothstep(.04,.185,-runoff-.63*patina);
        float tide=pos.y+1.17*patina+.74*grain-.27*streak;
        float wet=top?0.:1.-smoothstep(.10,.82,tide);
        float moss=wet*smoothstep(-.044,.097,-runoff-.51*patina);
        float salt=top?0.:1.-smoothstep(.012,.124,abs(tide-.66));
        float grit=1.054+.86*grain+.59*patina-.125*streak+.091*salt;
        vec3 hue=mix(vec3(1.),vec3(.71,.91,.60),moss);
        rgb*=mix(vec3(1.),hue*max(.44,grit),1.-smoothstep(42.,105.,dist));
    }
    rgb*=mix(vec3(.72,.79,1.),vec3(1.),day)*day;
    if(surfaceCode==16) rgb+=m2Interior(dist,rim,ray);
    if(blue && (surface==0 || surface==4)) rgb+=c*m2PlatformLight(pos,h.y);
    if(surface==0 || surface==12) rgb+=c*seineLight(pos,h.y,dist);
    rgb=ikAir(rgb,v,sun,blue,options.zw,int(options.x),dist,.5*(pos.y+abs(eyeTime.y)),options.x==1.?ikParisMist(pos.xz,dist,options.zw):0.);
    rgb=max(vec3(.0),(rgb-.31)*(blue?1.048:1.115)+.31);
    vec3 shoulder=max(rgb-.704,0.);
    float tag=1.;
    if(effects.z>.5 && options.y<.5) {
        // Parked cars use scene reprojection. Leave spinning wheels and
        // variable-intensity brake lights out of the moving-body history.
        if(brake<0.) tag=clamp((5.-log2(gl_FragCoord.w))/18.,4./255.,248./255.);
        else if(vehicle>0 && surface!=3 && surface!=6 && surface!=7)
            tag=float(248+vehicle)/255.;
    }
    color=vec4(min(rgb,.704)+shoulder/(1.+shoulder*3.378),tag);
}
