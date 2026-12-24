#version 440
layout(location = 0) in vec2 vUv;
layout(location = 1) in vec3 vColor;

layout(location = 0) out vec4 fragColor;

void main()
{
    float r2 = dot(vUv, vUv);
    if (r2 > 1.0)
        discard;
    // The sphere's normal here, as the viewer sees it; lit from the upper left.
    vec3 n = vec3(vUv.x, vUv.y, sqrt(1.0 - r2));
    float lit = 0.45 + 0.55 * max(dot(n, normalize(vec3(-0.35, 0.45, 0.82))), 0.0);
    fragColor = vec4(vColor * lit, 1.0);
}
