#version 440

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
};

layout(binding = 1) uniform sampler2D source;
layout(binding = 2) uniform sampler2D maskSource;

void main() {
    vec4 src = texture(source, qt_TexCoord0);
    vec4 mask = texture(maskSource, qt_TexCoord0);
    float a = src.a * mask.a * (1.0 - mask.b);
    fragColor = vec4(src.rgb * a, a) * qt_Opacity;
}
