#version 450
layout(std140,set=1,binding=0) uniform Scene {
    mat4 vp; vec4 eyeTime; vec4 sunLight; vec4 options; mat4 sunVP; vec4 tiles;
    vec4 effects;
};
layout(location=0) out vec2 relativeXZ;
void main(){
    vec2 p=vec2(gl_VertexIndex==1 ? 3.:-1.,gl_VertexIndex==2 ? 3.:-1.);
    relativeXZ=5400.*p;
    gl_Position=vp*vec4(eyeTime.x+relativeXZ.x,0.,eyeTime.z+relativeXZ.y,1.);
}
