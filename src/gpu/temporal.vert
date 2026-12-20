#version 450
// A single full-screen triangle. No jitter is applied to the FPV view.
void main(){
    gl_Position=vec4(gl_VertexIndex==1 ? 3.:-1.,gl_VertexIndex==2 ? 3.:-1.,0.,1.);
}
