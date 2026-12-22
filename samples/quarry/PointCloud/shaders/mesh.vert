#version 440
// The mesh and the floor's lines. A vertex with no normal (a line) isn't lit.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 color;

layout(location = 0) out vec3 vColor;
layout(location = 1) out vec3 vNormal;

layout(std140, binding = 0) uniform Buf {
    mat4 mvp;
    vec4 right;
    vec4 up;
    vec4 light;
    vec4 params;
};

void main()
{
    vColor = color.rgb;
    vNormal = normal;
    gl_Position = mvp * vec4(position, 1.0);
}
