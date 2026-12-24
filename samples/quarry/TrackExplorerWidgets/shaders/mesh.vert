#version 440
// The mesh and the lines. A vertex with no normal (a line) isn't lit.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec4 color;

layout(location = 0) out vec3 vColor;
layout(location = 1) out vec3 vNormal; // as the viewer sees them
layout(location = 2) out vec3 vPosition;

layout(std140, binding = 0) uniform Buf {
    mat4 mvp;
    mat4 view;
    vec4 params; // x: the balls' radius, y: the mesh's shine
};

void main()
{
    vColor = color.rgb;
    vNormal = mat3(view) * normal;
    vPosition = (view * vec4(position, 1.0)).xyz;
    gl_Position = mvp * vec4(position, 1.0);
}
