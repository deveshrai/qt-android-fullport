#version 440
// The surface and its frame. A vertex with no normal (the frame's lines) isn't lit.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 color;

layout(location = 0) out vec3 vColor;
layout(location = 1) out vec3 vNormal; // as the viewer sees them
layout(location = 2) out vec3 vPosition;

layout(std140, binding = 0) uniform Buf {
    mat4 mvp;
    mat4 view;
};

void main()
{
    vColor = color;
    vNormal = mat3(view) * normal;
    vPosition = (view * vec4(position, 1.0)).xyz;
    gl_Position = mvp * vec4(position, 1.0);
}
