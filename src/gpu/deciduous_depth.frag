#version 450
layout(location=0) in vec2 st;
layout(location=1) flat in int kind;
layout(set=2,binding=0) uniform sampler2DArray materials;
layout(std140,set=3,binding=0) uniform Season { vec4 season; };
void main() {
    if(kind>=32){
        vec4 mask=texture(materials,vec3(st,float(kind-32+16)));
        if(max(mask.g*1.35,mask.a*season.x)<.38) discard;
    }
}
