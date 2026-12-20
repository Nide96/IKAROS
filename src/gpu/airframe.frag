#version 450
layout(location=0) in vec3 relativePos;
layout(location=1) in vec3 n;
layout(location=2) in vec3 c;
layout(location=3) in vec3 local;
layout(location=4) flat in float material;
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
    vec3 pos=eyeTime.xyz+relativePos;
    bool mirror=options.y>.5;
    if(mirror && pos.y<0.) discard;
    vec3 v=normalize(relativePos), h=normalize(n);
    if(dot(h,v)>0.) h=-h;
    vec3 q=(sunVP*vec4(pos+.045*h,1.)).xyz;
    q.xy=q.xy*vec2(.5,-.5)+.5;
    float shadow=1.;
    if(max(abs(q.x-.5),abs(q.y-.5))<.49 && q.z>0. && q.z<1.)
        shadow=texture(shade,vec3(q.xy,q.z-.00016));

    // The IK04 shares its graphite, aluminium, copper and emissive
    // navigation lights with the cockpit model in the GL renderer.
    vec3 sun=sunLight.xyz, reflected=reflect(v,h);
    bool dusk=sunLight.w>1.5;
    float direct=shadow*(1.-.84*clamp(options.z+options.w,0.,1.));
    float diffuse=max(dot(h,sun),0.);
    float rim=pow(clamp(1.+dot(v,h),0.,1.),3.);
    vec3 ambient=vec3(.38,.47,.57)+vec3(.26,.26,.23)*max(h.y,0.);
    vec3 rgb=c*(ambient+vec3(1.06,.80,.52)*diffuse*direct)+vec3(.26,.32,.4)*rim;
    float ao=.59+.41*smoothstep(-.017,.041,local.y+max(0.,abs(local.x)-.028)*.53);
    rgb*=ao;
    float dark=1.-smoothstep(.15,.43,max(c.r,c.g));
    float env=smoothstep(-.28,.73,reflected.y);
    rgb+=mix(vec3(.016,.052,.065),vec3(.185,.254,.332),env)*(.17+.37*dark+.42*rim);
    float sheen=pow(max(0.,dot(reflected,sun)),30.);
    rgb+=vec3(1.,.61,.39)*(.94*sheen+.28*rim*diffuse)*direct;
    rgb+=vec3(.16,.18,.224)*exp(-abs(reflected.y)*13.)*(.44+dark*.44);
    if(dusk) rgb*=vec3(.68,.74,.91);
    if(material==3.) rgb=c*(dusk?2.16:1.94);
    rgb=max(vec3(.0),(rgb-.31)*(dusk?1.048:1.115)+.31);
    vec3 shoulder=max(rgb-.704,0.);
    float alpha=mirror?clamp(12.*pos.y*gl_FragCoord.w,0.,1.):1.;
    color=vec4(min(rgb,.704)+shoulder/(1.+shoulder*3.378),alpha);
}
