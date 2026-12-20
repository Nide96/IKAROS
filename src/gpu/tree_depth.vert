#version 450
layout(location=0) in vec3 position;
layout(location=4) in vec4 base;
layout(location=5) in vec4 rotationTint;
layout(std140,set=1,binding=0) uniform Depth { mat4 transform; };
void main() {
    float c=base.w, s=rotationTint.x;
    mat2 xz=mat2(c,-s,s,c);
    float scale=length(vec2(c,s));
    vec3 pos=base.xyz+vec3(xz*position.xz,position.y*scale).xzy;
    gl_Position=transform*vec4(pos,1.);
}
