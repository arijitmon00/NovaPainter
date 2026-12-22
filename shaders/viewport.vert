#version 450

layout(push_constant) uniform ViewData {
    vec4 camera; // yaw, pitch, zoom, aspect\n    vec2 pan;
} viewData;

layout(location = 0) out vec3 faceColor;

const vec3 positions[36] = vec3[](
    vec3(-1,-1, 1), vec3( 1,-1, 1), vec3( 1, 1, 1),
    vec3(-1,-1, 1), vec3( 1, 1, 1), vec3(-1, 1, 1),
    vec3( 1,-1,-1), vec3(-1,-1,-1), vec3(-1, 1,-1),
    vec3( 1,-1,-1), vec3(-1, 1,-1), vec3( 1, 1,-1),
    vec3(-1,-1,-1), vec3(-1,-1, 1), vec3(-1, 1, 1),
    vec3(-1,-1,-1), vec3(-1, 1, 1), vec3(-1, 1,-1),
    vec3( 1,-1, 1), vec3( 1,-1,-1), vec3( 1, 1,-1),
    vec3( 1,-1, 1), vec3( 1, 1,-1), vec3( 1, 1, 1),
    vec3(-1, 1, 1), vec3( 1, 1, 1), vec3( 1, 1,-1),
    vec3(-1, 1, 1), vec3( 1, 1,-1), vec3(-1, 1,-1),
    vec3(-1,-1,-1), vec3( 1,-1,-1), vec3( 1,-1, 1),
    vec3(-1,-1,-1), vec3( 1,-1, 1), vec3(-1,-1, 1)
);

const vec3 colors[6] = vec3[](
    vec3(0.18,0.55,0.82), vec3(0.12,0.34,0.55),
    vec3(0.20,0.62,0.78), vec3(0.10,0.28,0.48),
    vec3(0.28,0.68,0.88), vec3(0.08,0.22,0.38)
);

void main()
{
    vec3 p = positions[gl_VertexIndex];
    float yaw = viewData.camera.x;
    float pitch = viewData.camera.y;
    float zoom = viewData.camera.z;
    float aspect = max(viewData.camera.w, 0.01);

    float cy = cos(yaw), sy = sin(yaw);
    float cp = cos(pitch), sp = sin(pitch);
    vec3 rotatedY = vec3(cy*p.x + sy*p.z, p.y, -sy*p.x + cy*p.z);
    vec3 rotated = vec3(rotatedY.x, cp*rotatedY.y - sp*rotatedY.z,
                        sp*rotatedY.y + cp*rotatedY.z);

    float depth = rotated.z + 4.5;
    float focal = 1.8 * zoom;
    gl_Position = vec4((rotated.x * focal) / (depth * aspect),
                       (-rotated.y * focal) / depth,
                       depth / 8.0, 1.0);
    faceColor = colors[gl_VertexIndex / 6];
}
