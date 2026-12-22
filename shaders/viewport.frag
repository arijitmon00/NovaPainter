#version 450
layout(location=0) in vec3 worldNormal;
layout(location=1) in vec2 uv;
layout(push_constant) uniform ViewData {
    vec4 camera;
    vec2 pan;
    vec2 padding;
    vec4 material;
} viewData;
layout(location=0) out vec4 outColor;
void main()
{
    vec3 N=normalize(worldNormal);
    vec3 L=normalize(vec3(0.35,0.65,0.70));
    vec3 V=normalize(vec3(0.0,0.0,1.0));
    vec3 H=normalize(L+V);
    float ndl=max(dot(N,L),0.0);
    float ndh=max(dot(N,H),0.0);
    float roughness=clamp(viewData.material.y,0.04,1.0);
    float metallic=clamp(viewData.material.x,0.0,1.0);
    float exponent=mix(128.0,4.0,roughness);
    vec3 baseColor=vec3(0.58,0.68,0.78);
    vec3 diffuse=baseColor*(1.0-metallic)*(0.12+0.88*ndl);
    vec3 f0=mix(vec3(0.04),baseColor,metallic);
    vec3 specular=f0*pow(ndh,exponent)*(1.0-0.65*roughness);
    vec3 color=diffuse+specular;
    outColor=vec4(color,1.0);
}