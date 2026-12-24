#version 440
// A point as a ball: a square facing the viewer at the point (one instance a point), shaded as
// a sphere in the fragment shader.
layout(location = 0) in vec2 corner;   // −1 … 1
layout(location = 1) in vec3 center;   // per instance
layout(location = 2) in vec4 color;    // per instance

layout(location = 0) out vec2 vUv;
layout(location = 1) out vec3 vColor;

layout(std140, binding = 0) uniform Buf {
    mat4 mvp;
    mat4 view;
    vec4 params; // x: the balls' radius, y: the mesh's shine
};

void main()
{
    vUv = corner;
    vColor = color.rgb;
    vec3 right = vec3(view[0][0], view[1][0], view[2][0]), up = vec3(view[0][1], view[1][1], view[2][1]);
    gl_Position = mvp * vec4(center + (right * corner.x + up * corner.y) * params.x, 1.0);
}
