#version 450
layout(location = 0) in vec2 point;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 tint;
layout(set = 1, binding = 0) uniform Screen {
    vec4 extent;
};
layout(location = 0) out vec2 atlasUV;
layout(location = 1) out vec4 color;

void main() {
    gl_Position = vec4((point * 2.0 / extent.xy - 1.0) * vec2(1.0, -1.0), 0.0, 1.0);
    atlasUV = uv;
    color = tint;
}
