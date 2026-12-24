#version 440
layout(location = 0) in vec3 vColor;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec3 vPosition;

layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Buf {
    mat4 mvp;
    mat4 view;
    vec4 params; // x: the balls' radius, y: the mesh's shine
};

void main()
{
    if (dot(vNormal, vNormal) < 0.25) {
        fragColor = vec4(vColor, 1.0);
        return;
    }
    // Two lights that stay with the viewer, a highlight and a faint rim, on whichever side
    // faces the viewer: no slope turns away from the light into a crease.
    vec3 eye = normalize(-vPosition);
    vec3 n = normalize(vNormal);
    if (dot(n, eye) < 0.0)
        n = -n;
    vec3 key = normalize(vec3(-0.37, 0.55, 0.75));
    vec3 fill = normalize(vec3(0.6, -0.25, 0.45));
    float diffuse = max(dot(n, key), 0.0) * 0.72 + max(dot(n, fill), 0.0) * 0.22;
    float highlight = pow(max(dot(n, normalize(key + eye)), 0.0), 40.0) * params.y;
    float rim = pow(1.0 - max(dot(n, eye), 0.0), 3.0) * 0.08;
    fragColor = vec4(min(vColor * (0.26 + diffuse) + highlight + rim, vec3(1.0)), 1.0);
}
