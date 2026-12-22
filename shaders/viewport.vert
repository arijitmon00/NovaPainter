#version 450

layout(push_constant) uniform ViewData {
    float angle;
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
    float c = cos(viewData.angle);
    float s = sin(viewData.angle);
    mat3 rotateY = mat3(c,0.0,-s, 0.0,1.0,0.0, s,0.0,c);
    float tilt = -0.42;
    mat3 rotateX = mat3(1.0,0.0,0.0, 0.0,cos(tilt),sin(tilt), 0.0,-sin(tilt),cos(tilt));
    vec3 world = rotateX * rotateY * p;
    float depth = world.z + 5.0;
    float aspect = 1.0;
    gl_Position = vec4(world.x / (depth * aspect), -world.y / depth, 0.0, 1.0);
    faceColor = colors[gl_VertexIndex / 6];
}
