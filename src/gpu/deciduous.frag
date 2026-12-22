#version 450
#extension GL_GOOGLE_include_directive : require
#include "transition.glsl"
layout(location=0) in vec3 pos;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 tint;
layout(location=3) in vec2 st;
layout(location=4) flat in int kind;
layout(location=0) out vec4 color;
layout(set=2,binding=0) uniform sampler2DShadow shade;
layout(set=2,binding=1) uniform sampler2DArray materials;
layout(std140,set=3,binding=0) uniform Scene {
    mat4 vp;
    vec4 eyeTime;
    vec4 sunLight;
    vec4 options;
    mat4 sunVP;
    vec4 tiles;
    vec4 effects;
};

void main(){
    if(options.y>.5 && pos.y<-.005) discard;
    vec3 n=normalize(normal+vec3(.00001));
    vec3 delta=pos-eyeTime.xyz;
    float dist=length(delta);
    vec3 sun=sunLight.xyz;
    bool night=sunLight.w>1.5;
    float storm=options.z+options.w;
    bool summer=options.x<.5;
    float winter=summer?0.:smoothstep(.03,.93,options.w);
    vec3 albedo=tint.rgb;
    float transmission=0.;
    float frost=0.;
    int lodMask=treeCoverage();
    gl_SampleMask[0]=lodMask;
    if(kind>=32) {
        // Mips average the independent leaf and twig masks. Reconstruct the
        // brightness only where the corresponding surface covers a sample.
        vec4 mask=texture(materials,vec3(st,float(kind-32+16)));
        if(summer && tint.a>.5)
            mask*=1.-smoothstep(27.,54.,dist*(options.y>.5?2.:1.));
        float leaf=mask.a*(1.-winter);
        float wood=mask.g*(1.+.94*smoothstep(7.,102.,dist));
        float a=clamp(leaf+(1.-leaf)*wood,0.,1.);
        if(tiles.x>1.5){
            // Preserve logarithmic depth for the temporal filter. Hardware
            // alpha-to-coverage would instead store opacity in that channel.
            int samples=int(4.*a+.5);
            if(samples==0) discard;
            gl_SampleMask[0]=lodMask & (samples==4 ? 15 : samples==3 ? 13 : samples==2 ? 9 : 1);
        } else {
            float cutoff=summer?mix(.46,.29,smoothstep(42.,125.,dist)):mix(.46,.19,winter);
            if(a<cutoff) discard;
        }
        transmission=clamp(leaf/max(a,.001),0.,1.);
        vec3 bark=vec3(.308,.258,.204);
        albedo=mix(bark,tint.rgb*(mask.r/max(mask.a,.01)*1.49),transmission);
        frost=(1.-transmission)*clamp(mask.b/max(.01,mask.g)*1.65,0.,1.);
    } else if(summer && kind==6) {
        // Keep the imported palm fronds and low shrubs. Their coordinates
        // are not mapped onto the cutout atlas.
        vec3 w=n*n;
        vec4 leaf=texture(materials,vec3(pos.zy*.53,3.))*w.x+
                  texture(materials,vec3(pos.xz*.53,3.))*w.y+
                  texture(materials,vec3(pos.xy*.53,3.))*w.z;
        float detail=1.-smoothstep(54.,152.,dist);
        albedo=mix(albedo,mix(albedo,leaf.rgb,.25)*(.97+.91*(leaf.a-.264)),detail);
        transmission=.54;
    } else {
        if(dist<95.){
            // Fine grooves and flaking patches remain in the local bark UVs.
            vec2 bark=summer?vec2(pos.x+pos.z*.71,-pos.y)*.61:st*vec2(1.52,1.3);
            vec4 grain=texture(materials,vec3(bark,7.));
            vec4 mottling=texture(materials,vec3(st*vec2(1.87,2.24),0.));
            vec3 c=albedo*(.6+.86*grain.a);
            if(!summer && kind==0) c+=vec3(.18,.17,.126)*smoothstep(.38,.47,mottling.a+.22*(grain.a-.5));
            albedo=mix(c,albedo,smoothstep(49.,95.,dist));
        }
        frost=smoothstep(.24,.86,n.y);
    }
    vec3 q=(sunVP*vec4(pos+.1*n,1.)).xyz;
    float edge=max(abs(q.x),abs(q.y));
    float vis=1.;
    if(edge<1. && q.z>0. && q.z<1. && storm<.97){
        q.xy=q.xy*vec2(.5,-.5)+.5;
        vis=mix(textureLod(shade,vec3(q.xy,q.z-.00016),0.),1.,smoothstep(.85,1.,edge));
    }
    float nl=dot(sun,n);
    float fill=.5+.5*n.y;
    vec3 ambient=mix(vec3(.39,.34,.268),vec3(.57,.71,.85),fill);
    vec3 key=vec3(.946,.683,.395)*max(0.,nl);
    if(summer) {
        key=vec3(1.17,.738,.353)*max(0.,nl);
        ambient*=vec3(.96,1.04,.96);
    }
    float scatter=max(0.,dot(sun,delta/max(dist,.001)));
    key+=transmission*vec3(.43,.39,.134)*max(0.,-nl)*(.6+1.6*scatter*scatter);
    ambient=mix(ambient,vec3(.584,.659,.728)*(.94+.18*n.y),.85*storm);
    vec3 rgb=albedo*(ambient+key*vis*(1.-.9*storm));
    rgb=mix(rgb,vec3(.74,.816,.904),frost*options.w);
    rgb*=1.-.13*options.z;
    vec3 mist=mix(vec3(.762,.79,.819),mix(vec3(.48,.57,.65),vec3(.784,.823,.859),options.w),storm);
    if(night) {
        mist=mix(vec3(.26,.32,.49),vec3(.43,.5,.66)*mist,storm);
        rgb*=vec3(.463,.514,.63);
    }
    float density=(.00043+.00165*options.z+.00205*options.w)*(1.+.65*smoothstep(380.,1840.,dist));
    if(summer) density=(options.y>.5?.00053:.00043)+options.z*.00165;
    rgb=mix(mist,rgb,exp(-density*dist));
    rgb=max(vec3(.0),(rgb-.31)*(night?1.048:1.115)+.31);
    rgb+=vec3(.008,.015,.028)*(1.-smoothstep(.0,.43,rgb.g));
    vec3 shoulder=max(rgb-.704,0.);
    float depth=effects.z>.5?clamp((5.-log2(gl_FragCoord.w))/18.,4./255.,248./255.):1.;
    color=vec4(min(rgb,.704)+shoulder/(1.+shoulder*3.378),depth);
}
