#version 450
#extension GL_GOOGLE_include_directive : require
#include "cinema.glsl"
layout(set=2,binding=2) uniform sampler2DShadow solarDepth;
layout(location=1) out vec4 bounce;

// Reconstruct view-space offsets using the actual focal length. Work
// with positive forward Z; a normal facing the pilot has negative Z.
vec3 offsetAt(ivec2 p,ivec2 stepPx,vec2 slope,float depth) {
    float z=distanceAt(p+stepPx);
    return vec3(vec2(stepPx)*(z/projection.x)+(z-depth)*slope,z-depth);
}
vec3 tangent(vec3 a,vec3 b) {
    // Never estimate a normal across a doorway or railing if the other
    // neighbour belongs to the centre surface.
    return abs(a.z)<abs(b.z)?a:-b;
}
// Only newly visible solid angle brings more light. Keep the same
// horizon and colour summation order for every pixel of a moving shot.
void accumulate(ivec2 at, vec3 v, vec3 n, float bias, float radius2,
                inout float horizon, inout vec3 radiance) {
    float d2=max(dot(v,v),.0000001);
    float attenuation=clamp(1.-d2/radius2,0.,1.);
    float angle=(dot(n,v)-bias)*inversesqrt(d2)-.075;
    float added=max(0.,angle*attenuation-horizon);
    if(added>.0001){
        vec2 tap=(vec2(at)+.5)*extent.zw;
        vec3 source=textureLod(sceneColour,tap,0.).rgb;
        vec2 edge=min(tap,1.-tap);
        radiance+=source*source*added*smoothstep(.0,.017,min(edge.x,edge.y));
    }
    horizon+=added;
}
float contacts(ivec2 p,float z,out vec3 indirect) {
    indirect=vec3(0.);
    if(z>120.) return 0.;
    vec2 slope=(vec2(p)+.5-.5*extent.xy)/projection.x;
    vec3 dx=tangent(offsetAt(p,ivec2(1,0),slope,z),offsetAt(p,ivec2(-1,0),slope,z));
    vec3 dy=tangent(offsetAt(p,ivec2(0,1),slope,z),offsetAt(p,ivec2(0,-1),slope,z));
    vec3 n=cross(dy,dx);
    n*=inversesqrt(max(dot(n,n),1.e-16));
    if(n.z>0.)n=-n;
    float radius=clamp(.27+.029*z,.3,1.55);
    float pixels=clamp(radius*projection.x/z,4.,90.);
    // Paired samples, fixed in screen space. A stochastic kernel
    // would sparkle at idle and at the edge of moving silhouettes.
    const vec2 axes[8]=vec2[8](vec2(1,0),vec2(.707,.707),vec2(0,1),vec2(-.707,.707),
                               vec2(-1,0),vec2(-.707,-.707),vec2(0,-1),vec2(.707,-.707));
    vec4 reach=vec4(max(1.6,pixels*.064),pixels*vec3(.217,.51,.92));
    float bias=max(.0022,z*.00027),radius2=radius*radius;
    float ao=0.;
    for(int i=0;i<8;++i) {
        vec2 axis=axes[i];
        float horizon=0.;
        vec3 radiance=vec3(0.);
        // Issue the independent depth taps together. Only the four
        // horizon updates depend on the result of the preceding tap.
        ivec2 a=ivec2(round(reach.x*axis)), b=ivec2(round(reach.y*axis));
        ivec2 c=ivec2(round(reach.z*axis)), d=ivec2(round(reach.w*axis));
        vec3 va=offsetAt(p,a,slope,z), vb=offsetAt(p,b,slope,z);
        vec3 vc=offsetAt(p,c,slope,z), vd=offsetAt(p,d,slope,z);
        accumulate(p+a,va,n,bias,radius2,horizon,radiance);
        accumulate(p+b,vb,n,bias,radius2,horizon,radiance);
        accumulate(p+c,vc,n,bias,radius2,horizon,radiance);
        accumulate(p+d,vd,n,bias,radius2,horizon,radiance);
        ao+=horizon;
        indirect+=radiance;
    }
    float fade=1.-smoothstep(66.,120.,z);
    indirect*=.125*fade;
    return min(.82,ao*.163)*fade;
}

// Integrate illuminated dust along the view ray, including when the sun
// is off screen. Stop at the opaque wall. Use the actual light depth map
// so an arcade, canopy or tower blocks the beam before it reaches us.
float airBeam(vec2 uv,float z) {
    if(solarDisc.w>.5 || z<1. || viewport.z>.92)return 0.;
    vec3 screen=vec3(uv*vec2(2.,-2.)+vec2(-1,1),1.);
    float metres=length(vec3((uv-.5)*extent.xy/projection.x,1.));
    float cosine=clamp(dot(screen,lightAxis.xyz)/metres,0.,1.);
    float angular=.14+.46*pow(cosine,4.)+1.65*pow(cosine,15.);
    float path=min(z*metres,118.);
    vec3 origin=rayToSun[3].xyz;
    vec3 segment=(mat3(rayToSun)*screen)*(path/metres);
    float integrated=0.;
    for(int i=0;i<16;++i) {
        float u=(float(i)+.5)/16.;
        vec3 q=origin+segment*u;
        float sky=textureLod(solarDepth,vec3(q.xy*vec2(.5,-.5)+.5,q.z-.00016),0.);
        float edge=max(abs(q.x),abs(q.y));
        integrated+=mix(sky,.69,smoothstep(.92,.99,edge))*(1.-.33*u);
    }
    return angular*(1.-viewport.z)*(integrated/13.36)*(1.-exp2(-.018*path));
}

void main() {
    vec2 uv=gl_FragCoord.xy/ceil(extent.xy*.5);
    ivec2 p=ivec2(uv*extent.xy);
    float z=distanceAt(p);
    vec3 reflected;
    float occlusion=contacts(p,z,reflected);
    // Keep the four depth-guided terms together. The second buffer
    // holds the three linearly filtered terms and the guide depth.
    bounce=vec4(reflected,occlusion);
    float shafts=airBeam(uv,z);
    // Diffuse bright areas using a small two-scale kernel. Preserve
    // highlight colour in the final full-resolution image.
    float glow=0.;
    const vec2 circle[6]=vec2[6](vec2(1,0),vec2(.5,.866),vec2(-.5,.866),vec2(-1,0),
                                   vec2(-.5,-.866),vec2(.5,-.866));
    for(int i=0;i<6;++i) {
        vec2 d=circle[i]*extent.zw*clamp(extent.y/1200.,.5,2.);
        vec3 a=textureLod(sceneColour,uv+d*3.4,0.).rgb;
        vec3 b=textureLod(sceneColour,uv+d*10.4,0.).rgb;
        float y=dot(luma,mix(a,b,.38));
        glow+=smoothstep(.72,.995,y);
    }
    // Sun occlusion uses the real depth buffer. Rays rotate with the
    // camera and disappear when the light goes behind it or under cover.
    float scatter=0.;
    if(solarDisc.z>0.) {
        vec2 toSun=solarDisc.xy-uv;
        float d2=dot(toSun,toSun);
        float beam=exp2(-6.5*d2)*solarDisc.z;
        if(beam>.007) {
            for(int i=0;i<12;++i) {
                vec2 at=uv+toSun*(float(i)+.5)/12.;
                float open=float(zbuffer(ivec2(at*extent.xy))<1.e-7);
                scatter+=open*(1.-.048*float(i));
            }
            scatter*=beam/8.832*smoothstep(2.,24.,z);
        }
    }
    result=vec4(shafts,glow/6.,scatter,z);
}
