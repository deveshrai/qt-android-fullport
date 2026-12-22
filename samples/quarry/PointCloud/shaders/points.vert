#version 440
// A point as a ball: a square facing the camera at the point (one instance a point),
// shaded as a sphere in the fragment shader.
layout(location = 0) in vec2 corner;   // −1 … 1
layout(location = 1) in vec3 center;   // per instance
layout(location = 2) in vec4 color;    // per instance

layout(location = 0) out vec2 vUv;
layout(location = 1) out vec3 vColor;

layout(std140, binding = 0) uniform Buf {
    mat4 mvp;
    vec4 right;  // the camera's right and up, in the scene's coordinates
    vec4 up;
    vec4 light;  // towards the light, in the scene's coordinates
    vec4 params; // x: the balls' radius
};

void main()
{
    vUv = corner;
    vColor = color.rgb;
    vec3 p = center + (right.xyz * corner.x + up.xyz * corner.y) * params.x;
    gl_Position = mvp * vec4(p, 1.0);
}
