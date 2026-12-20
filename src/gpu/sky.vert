#version 450
layout(std140,set=1,binding=0) uniform Sky { mat4 inverseView; };
layout(location=0) out vec3 ray;
void main(){
    vec2 p=vec2(gl_VertexIndex==1 ? 3.:-1.,gl_VertexIndex==2 ? 3.:-1.);
    gl_Position=vec4(p,0.,1.);
    ray=(inverseView*gl_Position).xyz;
}
