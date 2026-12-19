#version 450
// ============================================================================
// v5_lit_split.frag — Ramen Time PVRIC5-Optimal Fragment Shader (Vulkan 1.1+)
// Hardened with Rounds 1-5 findings:
//   - Logo slot 16 (texSlotPlus1 == 17) checked BEFORE atlas wrap
//   - Range-reduced analytic floor grout I(x) (R5-08: 123x lower max px err)
//   - Vertex-hoisted CVX-Bias (R5-07: zero fragment sqrt/div) + 2x2 PCF
//   - Noise-free cel RGBA8 output (R5-04: 1.55x write / 2.03x read PVRIC5 win)
// ============================================================================

layout(location = 0) in vec3 vAmbient;
layout(location = 1) in vec3 vDirect;
layout(location = 2) in vec3 vWorld;
layout(location = 3) in float vFloorMask;
layout(location = 4) in vec2 vUv;
layout(location = 5) in flat uint vTexSlotPlus1;
layout(location = 6) in vec3 vShadowUv;
layout(location = 7) in float vCvxBias;

layout(set = 0, binding = 0) uniform FrameUbo {
    vec4 cam;
    vec4 projection;
    vec4 boundsMin;      // w = indoor
    vec4 boundsExt;      // w = shadowOn
    vec4 actorPose;
    vec4 actorFacingBar;
    vec4 bars;
    vec4 bossA;
    vec4 bossB;
    vec4 bossC;
    vec4 bossFlame[6];
    mat4 shadowMatrix;
    vec4 biasParams;     // b0, b1, tauMax, shadowFloor
    uvec4 dynShadowMask; // xy = 64-bit dynamic shadow mask, z = texturesOn, w = logoOn
    vec4 clipRot;        // logical->framebuffer clip rotation (surface pre-transform inverse)
} u;

layout(set = 0, binding = 1) uniform sampler2D uAlbedoAtlas;
layout(set = 0, binding = 2) uniform sampler2D uLogoTex;
layout(set = 0, binding = 3) uniform sampler2D uShadowMap;

layout(location = 0) out vec4 outColor;

float groutI(float x, float h) {
    float u0 = x + 0.5;
    float fl = floor(u0);
    return 2.0 * h * fl + clamp((u0 - fl) - 0.5, -h, h);
}

// Range-reduced tile-local grout coverage (R5-08)
float groutCov(float x, float fw, float h) {
    float fws = max(fw, 1e-4);
    float xr = x - floor(x + 0.5);
    if (fws >= 1.0) {
        float whole = floor(fws);
        float rem = fws - whole;
        float cRem = (rem > 1e-6) ? (groutI(xr + 0.5 * rem, h) - groutI(xr - 0.5 * rem, h)) : 0.0;
        return clamp((whole * (2.0 * h) + cRem) / fws, 0.0, 1.0);
    }
    return clamp((groutI(xr + 0.5 * fws, h) - groutI(xr - 0.5 * fws, h)) / fws, 0.0, 1.0);
}

void main() {
    vec3 texAlbedo = vec3(1.0);
    if (vTexSlotPlus1 == 17u) {
        texAlbedo = (u.dynShadowMask.w != 0u) ? texture(uLogoTex, vUv).rgb : vec3(0.55, 0.12, 0.10);
    } else if (vTexSlotPlus1 > 0u && vTexSlotPlus1 <= 16u && u.dynShadowMask.z != 0u) {
        float slot = float(vTexSlotPlus1 - 1u);
        vec2 tileXY = vec2(mod(slot, 4.0), floor(slot * 0.25));
        vec2 tileUv = mix(vec2(0.5 / 64.0), vec2(63.5 / 64.0), clamp(vUv, 0.0, 1.0));
        texAlbedo = texture(uAlbedoAtlas, (tileXY + tileUv) * 0.25).rgb;
    }

    float grout = 0.0;
    if (vFloorMask > 0.5) {
        vec2 tile = vWorld.xz * 0.5;
        vec2 fw = max(fwidth(tile), vec2(0.001));
        grout = max(groutCov(tile.x, fw.x, 0.015), groutCov(tile.y, fw.y, 0.015));
    }

    float shadowFactor = 1.0;
    if (u.boundsExt.w > 0.5) {
        vec3 sc = vShadowUv;
        if (all(greaterThanEqual(sc, vec3(0.0))) && all(lessThanEqual(sc, vec3(1.0)))) {
            float bMax = u.biasParams.x + u.biasParams.y * u.biasParams.z;
            float bias = clamp(vCvxBias, u.biasParams.x, bMax);
            float o = 1.0 / 1024.0;
            float lit = 0.0;
            lit += step(sc.z - bias, texture(uShadowMap, sc.xy + vec2(-o, -o)).r);
            lit += step(sc.z - bias, texture(uShadowMap, sc.xy + vec2( o, -o)).r);
            lit += step(sc.z - bias, texture(uShadowMap, sc.xy + vec2(-o,  o)).r);
            lit += step(sc.z - bias, texture(uShadowMap, sc.xy + vec2( o,  o)).r);
            shadowFactor = mix(u.biasParams.w, 1.0, lit * 0.25);
        }
    }

    // Noise-free cel output preserves PowerVR PVRIC5 1.55x write / 2.03x read compression (R5-04)
    vec3 litCol = vAmbient + vDirect * shadowFactor;
    outColor = vec4(clamp(litCol * texAlbedo * (1.0 - 0.16 * grout), 0.0, 1.0), 1.0);
}
