#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 tint;

layout(std140,set=1,binding=0) uniform Course {
    mat4 projection;
    mat4 model; // unit hoop or reference quad, relative to the camera
    vec4 mark;  // start, current, alpha convention, eye height
};
layout(location=0) out vec3 local;
layout(location=1) out vec3 surface;
layout(location=2) out vec3 sight;
layout(location=3) out vec3 dye;
layout(location=4) flat out vec4 signal;

void main() {
    local=position;
    // The local basis is orthogonal and uniformly scaled.
    surface=normalize(mat3(model)*normal);
    sight=(model*vec4(position,1.)).xyz;
    dye=tint;
    signal=mark;
    gl_Position=projection*vec4(sight,1.);
}
