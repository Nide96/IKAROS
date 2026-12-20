#version 450
layout(location=0) in vec3 pos;
layout(location=1) in vec3 n;
layout(location=2) in vec3 c;
layout(location=3) flat in int surface;
layout(location=4) flat in float brake;
layout(location=5) flat in int vehicle;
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

void main() {
    if(options.y>.5 && pos.y<-.01) discard;
    if(surface==11) {
        float a=max(0.,1.-dot(n.xy,n.xy))*n.z;
        if(a<.03) discard;
        color=vec4(c*(sunLight.w>1.5?.6:1.),a);
        return;
    }
    if(surface==8) {
        color=vec4(clamp(c*(sunLight.w>1.5?1.18:1.04),0.,1.),1.);
        return;
    }
    if(surface==5) {
        color=vec4(c,.34);
        return;
    }
    vec3 delta=pos-eyeTime.xyz;
    float dist=length(delta);
    vec3 v=delta/max(.001,dist);
    vec3 h=normalize(n);
    if(dot(h,v)>0.)h=-h;
    vec3 q=(sunVP*vec4(pos+.12*h,1.)).xyz;
    q.xy=q.xy*vec2(.5,-.5)+.5;
    float shadow=1.;
    if(max(abs(q.x-.5),abs(q.y-.5))<.49 && q.z>0. && q.z<1.)
        shadow=texture(shade,vec3(q.xy,q.z-.00016));

    vec3 sun=sunLight.xyz;
    bool blue=sunLight.w>1.5;
    float day=blue?.48:1.;
    float weather=options.z+options.w;
    float ndl=max(0.,dot(h,sun))*shadow;
    float rim=pow(clamp(1.-abs(dot(v,h)),0.,1.),3.);
    vec3 ray=reflect(v,h);
    float spec=pow(max(0.,dot(ray,sun)),72.)*shadow;
    vec3 ambient=mix(vec3(.39,.375,.385),vec3(.65,.756,.89),.5+.5*h.y);
    vec3 rgb=c*(ambient+vec3(.77,.57,.35)*ndl*(1.-.84*weather));
    vec3 mist=blue?vec3(.26,.32,.49):vec3(.762,.79,.819);
    vec3 cloud=mix(vec3(.48,.57,.65),vec3(.784,.823,.859),options.w);
    mist=mix(mist,cloud*(blue?vec3(.43,.50,.66):vec3(1)),weather);
    if(surface==1 || surface==4) {
        vec3 horizon=blue?vec3(.86,.43,.33):vec3(.97,.79,.61);
        vec3 zenith=blue?vec3(.19,.28,.54):vec3(.47,.661,.924);
        vec3 reflected=mix(horizon,zenith,smoothstep(-.05,.51,ray.y));
        reflected=mix(vec3(.17,.18,.19),reflected,smoothstep(-.21,.05,ray.y));
        reflected=mix(reflected,cloud,weather);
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
    rgb*=mix(vec3(.72,.79,1.),vec3(1.),day)*day;
    rgb=mix(mist,rgb,exp(-dist*(.00068+weather*.00165)));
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
