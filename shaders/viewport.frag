#version 450
layout(location = 0) in vec3 worldNormal;
layout(push_constant) uniform DrawConstants {
    mat4 mvp;
    vec4 color;
} drawConstants;
layout(location = 0) out vec4 outColor;
void main() {
    vec3 n = normalize(worldNormal);
    vec3 lightDirection = normalize(vec3(-0.4, 0.8, 0.5));
    float diffuse = max(dot(n, lightDirection), 0.0);
    float lighting = 0.24 + 0.76 * diffuse;
    outColor = vec4(drawConstants.color.rgb * lighting, drawConstants.color.a);
}
