#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 tint;
layout(location=3) in float kind;
layout(std140,set=1,binding=0) uniform Transform {
    mat4 projection;
    mat4 model;
    vec4 motors; // half span in X/Z, rotation, reserved, reserved
};
layout(location=0) out vec3 relativePos;
layout(location=1) out vec3 n;
layout(location=2) out vec3 c;
layout(location=3) out vec3 local;
layout(location=4) flat out float material;

void main() {
    local=position;
    vec3 axis=normal;
    if(kind<0.) {
        int i=gl_InstanceIndex%4;
        float phase=(i%2==0?-1.:1.)*(motors.y+.76*float(i)+.325*float(gl_InstanceIndex/4));
        float r=cos(phase),s=sin(phase);
        mat2 spin=mat2(r,-s,s,r);
        local.xz=spin*local.xz;
        axis.xz=spin*axis.xz;
        local+=vec3((i==0||i==3)?-motors.x:motors.x,.019,i<2?-motors.x:motors.x);
    }
    relativePos=(model*vec4(local,1.)).xyz;
    n=mat3(model)*axis;
    material=kind;
    c=tint;
    gl_Position=projection*vec4(relativePos,1.);
}
