#version 450
layout(location = 0) in vec2 atlasUV;
layout(location = 1) in vec4 color;
layout(set = 2, binding = 0) uniform sampler2D atlas;
layout(location = 0) out vec4 rgba;

void main() {
    rgba = vec4(color.rgb, color.a * texture(atlas, atlasUV).r);
}
