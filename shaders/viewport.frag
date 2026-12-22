#version 450
layout(location=0) in vec3 surfaceColor;
layout(location=0) out vec4 outColor;
void main() { outColor=vec4(surfaceColor,1.0); }
