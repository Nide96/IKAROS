// Separate from temporal history: contacts, shafts and diffusion never
// feed back into camera reprojection, motion masks or the pilot's HUD.
layout(set=2,binding=0) uniform sampler2D sceneColour;
#ifdef IK_CINEMA_SINGLE
layout(set=2,binding=1) uniform sampler2D sceneDepth;
#else
layout(set=2,binding=1) uniform sampler2DMS sceneDepth;
#endif
layout(std140,set=3,binding=0) uniform CinemaFrame {
    vec4 extent;    // scene dimensions, reciprocal dimensions
    vec4 projection; // pixel focal length, near, near/far, half-field scale
    vec4 solarDisc; // uv, contribution, blue hour
    vec4 viewport;  // output reciprocal dimensions, wetness, alpine
    mat4 rayToSun;  // reconstruct shadow coordinates from camera rays
    vec4 lightAxis; // dot(ray, sun) in clip basis, camera height
};
layout(location=0) out vec4 result;
const vec3 luma=vec3(.2126,.7152,.0722);
float zbuffer(ivec2 p) {
    // Reversed Z, independent of the quantised *temporal* depth in alpha.
    // One fixed MSAA sample per location: never combine foreground and sky.
    return texelFetch(sceneDepth,clamp(p,ivec2(0),ivec2(extent.xy)-1),0).r;
}
float distanceAt(ivec2 p) {
    return projection.y/(zbuffer(p)*(1.-projection.z)+projection.z);
}
