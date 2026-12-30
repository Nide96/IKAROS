#version 450
#extension GL_GOOGLE_include_directive : require
#include "cinema.glsl"
layout(set=2,binding=2) uniform sampler2D contacts;
layout(set=2,binding=3) uniform sampler2D reflectedLight;

// A depth-guided joint upsample keeps the dark side of a stone moulding
// against the wall instead of leaking a fringe onto the sky.
vec4 contactAt(vec2 uv,float z) {
    if(z>120.)return vec4(0.);
    ivec2 size=textureSize(contacts,0);
    vec2 q=uv*vec2(size)-.5;
    ivec2 corner=ivec2(floor(q));
    vec2 f=fract(q);
    // Gather the four guide depths at the centre of their footprint,
    // a half-texel from any change of neighbourhood. CLAMP_TO_EDGE also
    // duplicates border texels. Recover the original row-major order.
    vec2 centre=vec2(corner+1)/vec2(size);
    vec4 depth=textureGather(contacts,centre,3).wzxy;
    vec4 dz=(depth-z)/(.026+.024*z);
    vec4 w=vec4(1.-f.x,f.x,1.-f.x,f.x)*vec4(1.-f.y,1.-f.y,f.y,f.y)/(1.+dz*dz);
    ivec2 a=clamp(corner,ivec2(0),size-1);
    ivec2 b=clamp(corner+1,ivec2(0),size-1);
    vec4 sum=w.x*texelFetch(reflectedLight,a,0);
    sum+=w.y*texelFetch(reflectedLight,ivec2(b.x,a.y),0);
    sum+=w.z*texelFetch(reflectedLight,ivec2(a.x,b.y),0);
    sum+=w.w*texelFetch(reflectedLight,b,0);
    float weight=w.x+w.y+w.z+w.w;
    return sum/(.028+weight);
}
void main() {
    vec2 uv=gl_FragCoord.xy*viewport.xy;
    // Four bilinear sub-pixel samples integrate a display pixel in the
    // supersampled scene. Keep the resolve in linear light on bright edges.
    vec2 h=.25*viewport.xy;
    vec3 a=textureLod(sceneColour,uv-h,0.).rgb;
    vec3 b=textureLod(sceneColour,uv+h,0.).rgb;
    vec3 c=textureLod(sceneColour,uv+vec2(h.x,-h.y),0.).rgb;
    vec3 d=textureLod(sceneColour,uv+vec2(-h.x,h.y),0.).rgb;
    vec3 rgb=sqrt(.25*(a*a+b*b+c*c+d*d));
    float z=distanceAt(ivec2(uv*extent.xy));
    vec4 surface=contactAt(uv,z);
    float occ=surface.a;
    vec2 stepUV=extent.zw*vec2(2.4,2.4);
    // Shafts and bloom share the same five inner samples. Their weights
    // and the four wider bloom samples remain independent.
    vec3 centre=textureLod(contacts,uv,0.).xyz;
    vec2 bloom=centre.yz*.28;
    float beam=centre.x*.4;
    // Clarity fades completely at 230 m. Distant buildings and sky
    // need bloom and shafts, but no second set of scene-colour taps.
    vec3 avg=vec3(0.);
    const vec2 axis[4]=vec2[4](vec2(1,0),vec2(-1,0),vec2(0,1),vec2(0,-1));
    for(int i=0;i<4;++i){
        vec2 tap=uv+axis[i]*stepUV;
        vec3 inner=textureLod(contacts,tap,0.).xyz;
        bloom+=inner.yz*.105;
        bloom+=textureLod(contacts,uv+axis[i]*stepUV*4.8,0.).yz*.075;
        beam+=inner.x*.15;
        if(z<230.) avg+=textureLod(sceneColour,uv+axis[i]*extent.zw,0.).rgb*.25;
    }
    vec3 delta=rgb-avg;
    float y=dot(rgb,luma);
    float blue=solarDisc.w;
    float mist=viewport.z;
    // Keep fine joints and grain. Limit high-frequency gain near silhouettes
    // and cables. No motion blur or sharpened HUD.
    float clarity=(1.-smoothstep(.04,.19,abs(dot(delta,luma))))*(1.-smoothstep(45.,230.,z));
    rgb+=clamp(delta,vec3(-.035),vec3(.035))*(.36*clarity);
    // The light reaching the occluded side carries the colour of the
    // neighbouring receiver. Blend in approximate linear light.
    rgb*=1.-occ*vec3(.88,.81,.76);
    vec3 diffuse=surface.rgb*(.077+.56*rgb)*(.95+.22*blue);
    rgb=sqrt(rgb*rgb+diffuse);
    float shadows=(1.-smoothstep(.11,.54,y))*smoothstep(.0,.11,y);
    float bright=smoothstep(.33,.85,y);
    vec3 tint=mix(vec3(1.,.817,.615),vec3(.833,.865,1.),blue);
    rgb=rgb+shadows*vec3(-.009,.002,.013)*(1.-.62*blue);
    rgb+=vec3(.018,.004,-.009)*bright*(1.-mist)*(1.-blue);
    // Soft shoulder rather than white clipping on facades, metal and lamps.
    vec3 emission=tint*((.129+.12*blue)*bloom.x+.129*bloom.y+.098*beam);
    rgb+=emission*(1.-clamp(rgb,0.,1.));
    rgb+=.284*(rgb-.407)*rgb*(1.-rgb);
    rgb=mix(vec3(dot(rgb,luma)),rgb,1.067);
    result=vec4(clamp(rgb,0.,1.),1.);
}
