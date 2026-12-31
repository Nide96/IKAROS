#version 450
#extension GL_GOOGLE_include_directive : require
#include "transition.glsl"
#include "airlight.glsl"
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
    // Keep detail and twig weights tied to the real eye. Only atmospheric
    // attenuation and view-dependent scattering use the longer mirror ray.
    float detailDist=dist;
    if(!summer && options.y>.5)
        detailDist=length(delta+vec3(0.,2.*eyeTime.y,0.));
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
        if(!summer) {
            // Grazing cards can otherwise leave a long straight green sliver
            // against the sky. Fade only the most foreshortened projections.
            // The ratio cancels distance and is independent of screen rotation.
            vec2 ux=dFdx(st), uy=dFdy(st);
            float area=abs(ux.x*uy.y-ux.y*uy.x);
            float span=dot(ux,ux)+dot(uy,uy);
            mask*=smoothstep(.021,.116,area/max(span,1.e-12));
        }
        float leaf=mask.a*(1.-winter);
        float wood=mask.g*(1.+.94*smoothstep(7.,102.,detailDist));
        float a=clamp(leaf+(1.-leaf)*wood,0.,1.);
        if(tiles.x>1.5){
            // Preserve logarithmic depth for the temporal filter. Hardware
            // alpha-to-coverage would instead store opacity in that channel.
            int visible=lodMask & leafCoverage(a);
            if(visible==0) discard;
            gl_SampleMask[0]=visible;
        } else {
            float cutoff=summer?mix(.46,.29,smoothstep(42.,125.,dist)):mix(.46,.19,winter);
            if(a<cutoff) discard;
        }
        transmission=clamp(leaf/max(a,.001),0.,1.);
        vec3 bark=vec3(.308,.258,.204);
        float tissue=mask.r/max(mask.a,.01);
        // Keep a cooler green in the folds of a spray and warmer new
        // leaves at the rim, all derived from the existing leaflet atlas.
        vec3 blade=tint.rgb*(1.49*tissue);
        if(!summer) blade*=vec3(.96,1.,1.08)+vec3(.36,.09,-.24)*(tissue-.66);
        albedo=mix(bark,blade,transmission);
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
        if(detailDist<95.){
            // Repeat whole periods around Paris trunks so the grain and
            // flaking bark also join across the UV seam.
            vec2 bark=summer?vec2(pos.x+pos.z*.71,-pos.y)*.61:st*vec2(2.,1.3);
            // Slow drift of the fissures in the unwrapped wood. Both sides
            // of the seam have the same phase, including where a bough bends.
            if(!summer) bark.x+=.043*sin(6.283185*st.x+9.2*st.y)+.018*sin(19.4*st.y);
            vec4 grain=texture(materials,vec3(bark,7.));
            vec3 c=albedo*(.6+.86*grain.a);
            if(!summer && detailDist<55.) {
                // Pick out large olive scales and fresh cream patches on
                // the planes. A coarser mip keeps the flaking above grain size.
                float plate=texture(materials,vec3(st*vec2(1.,1.27),0.),1.45).a+.14*(grain.a-.48);
                float scales=(kind==0?.86:.40)*(1.-smoothstep(34.,55.,detailDist));
                vec3 warm=c*mix(vec3(.72,.79,.69),vec3(1.),smoothstep(.271,.341,plate));
                warm+=albedo*vec3(.435,.422,.35)*smoothstep(.347,.411,plate);
                c=mix(c,warm,scales);
            }
            albedo=mix(c,albedo,smoothstep(49.,95.,detailDist));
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
    if(night) rgb*=vec3(.463,.514,.63);
    rgb=max(vec3(.0),(rgb-.31)*(night?1.048:1.115)+.31);
    rgb+=vec3(.008,.015,.028)*(1.-smoothstep(.0,.43,rgb.g));
    vec3 shoulder=max(rgb-.704,0.);
    float depth=effects.z>.5?clamp((5.-log2(gl_FragCoord.w))/18.,4./255.,248./255.):1.;
    if(options.y>.5) depth=clamp(12.*pos.y*gl_FragCoord.w,0.,1.);
    // Match city.frag. Contrast belongs to the leaves, never to the
    // horizon radiance which must converge exactly to the sky at the rim.
    rgb=min(rgb,.704)+shoulder/(1.+shoulder*3.378);
    rgb=ikAir(rgb,delta/max(dist,.001),sun,night,options.zw,int(options.x),dist,
              .5*(pos.y+abs(eyeTime.y)),options.x==1.?ikParisMist(pos.xz,dist,options.zw):0.);
    color=vec4(rgb,depth);
}
