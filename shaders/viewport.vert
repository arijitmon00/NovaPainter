#version 450
layout(location=0) in vec3 inPosition;
layout(location=1) in vec3 inNormal;
layout(location=2) in vec2 inUv;
layout(push_constant) uniform ViewData {
    vec4 camera;
    vec2 pan;
    vec2 padding;
    vec4 material;
} viewData;
layout(location=0) out vec3 worldNormal;
layout(location=1) out vec2 uv;
void main()
{
    float yaw=viewData.camera.x, pitch=viewData.camera.y;
    float zoom=viewData.camera.z, aspect=max(viewData.camera.w,0.01);
    float cy=cos(yaw), sy=sin(yaw), cp=cos(pitch), sp=sin(pitch);
    vec3 ry=vec3(cy*inPosition.x+sy*inPosition.z,inPosition.y,
                 -sy*inPosition.x+cy*inPosition.z);
    vec3 p=vec3(ry.x,cp*ry.y-sp*ry.z,sp*ry.y+cp*ry.z);
    float depth=p.z+4.5;
    float focal=1.8*zoom;
    gl_Position=vec4((p.x*focal)/(depth*aspect)+viewData.pan.x,
                     (-p.y*focal)/depth+viewData.pan.y,depth/8.0,1.0);
    vec3 n=vec3(cy*inNormal.x+sy*inNormal.z,inNormal.y,
                -sy*inNormal.x+cy*inNormal.z);
    worldNormal=vec3(n.x,cp*n.y-sp*n.z,sp*n.y+cp*n.z);
    uv=inUv;
}