#version 450
// Two rows of 64 little-endian bits per vector, from ReflectionMask.
// In reverse Z, depth 1 hides dry cells before shading the mirror.
layout(std140,set=1,binding=0) uniform Mask { uvec4 activeRows[20]; };
void main() {
    int col=gl_InstanceIndex&63;
    int row=gl_InstanceIndex>>6;
    uint mask=activeRows[row>>1][(row&1)*2+(col>>5)];
    bool visible=(mask&(1u<<(col&31)))!=0u;
    int i=gl_VertexIndex;
    vec2 p=vec2(col+(i==1||i==2||i==4?1:0),row+(i==2||i==4||i==5?1:0));
    vec2 ndc=vec2(-1.,1.)+p*vec2(2./64.,-2./40.);
    gl_Position=visible?vec4(0.,0.,0.,1.):vec4(ndc,1.,1.);
}
