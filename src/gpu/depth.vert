#version 450
// Shared depth and material passes must agree at every MSAA sample.
invariant gl_Position;
layout(location=0) in vec3 position;
layout(std140,set=1,binding=0) uniform Depth { mat4 transform; };
void main(){ gl_Position=transform*vec4(position,1.); }
