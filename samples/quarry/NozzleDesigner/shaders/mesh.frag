#version 440
layout(location = 0) in vec3 vColor;
layout(location = 1) in vec3 vNormal;

layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform Buf {
    mat4 mvp;
    vec4 right;
    vec4 up;
    vec4 light;
    vec4 params;
};

void main()
{
    float lit = 1.0;
    if (dot(vNormal, vNormal) > 0.25) // lit from either side: the inside of a vase shows too
        lit = 0.32 + 0.68 * abs(dot(normalize(vNormal), light.xyz));
    fragColor = vec4(vColor * lit, 1.0);
}
