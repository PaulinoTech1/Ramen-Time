#version 450
// v5_box_3face.frag — Noise-Free PVRIC5-Optimal 3-Face Box Fragment Shader
layout(location = 0) in vec3 vColor;
layout(location = 1) in vec3 vShadowUv;
layout(location = 2) in float vCvxBias;

layout(set = 0, binding = 1) uniform sampler2D uShadowMap;
layout(location = 0) out vec4 outColor;

void main() {
    float shadowFactor = 1.0;
    vec3 sc = vShadowUv;
    if (all(greaterThanEqual(sc, vec3(0.0))) && all(lessThanEqual(sc, vec3(1.0)))) {
        float o = 1.0 / 1024.0;
        float lit = 0.0;
        lit += step(sc.z - vCvxBias, texture(uShadowMap, sc.xy + vec2(-o, -o)).r);
        lit += step(sc.z - vCvxBias, texture(uShadowMap, sc.xy + vec2( o, -o)).r);
        lit += step(sc.z - vCvxBias, texture(uShadowMap, sc.xy + vec2(-o,  o)).r);
        lit += step(sc.z - vCvxBias, texture(uShadowMap, sc.xy + vec2( o,  o)).r);
        shadowFactor = mix(0.2, 1.0, lit * 0.25);
    }
    outColor = vec4(clamp(vColor * shadowFactor, 0.0, 1.0), 1.0);
}
