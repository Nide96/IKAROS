#version 450
layout(location=0) in vec2 uv;
layout(location=1) in float opacity;
layout(location=0) out vec4 color;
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
    float a=1.-smoothstep(.085,1.,dot(uv,uv));
    // Keep the temporal mask intact behind shelters and transparent corners.
    if (a*opacity<.001) discard;
    vec3 tint=options.w>0.?vec3(1.,1.,1.):vec3(.63,.77,.89);
    color=vec4(tint*(sunLight.w>1.5?.68:1.),a*opacity);
}
