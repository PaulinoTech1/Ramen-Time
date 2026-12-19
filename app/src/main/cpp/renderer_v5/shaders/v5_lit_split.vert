#version 450
// ============================================================================
// v5_lit_split.vert — Ramen Time Split-Stream Vertex Shader (Vulkan 1.1+)
// Binding 0: PosVertex8  (8 B: u16x3 AABB pos, u8 poseTag, u8 flags)
// Binding 1: AttrVertex16(16 B: s8x2 oct16 normal, u8x4 rgba/shade, f16x2 uv,
//                         u8 rough, u8 metal, u8 texSlotPlus1, u8 pad)
// Hardened with Rounds 1-5 findings:
//   - Exact player/boss pose tag contract: boss tags 7..16, player bars 17..19
//   - Native pow(ndh, shininess) (proven faster & exact vs Remez/HalfOct in R5-06)
//   - NaN-safe vertex-hoisted CVX-Bias + optional NormalOffset (R5-07/R5-08)
// ============================================================================

layout(location = 0) in vec4  inPosNormTag; // u16x3 normalized [0,1] + u16 raw tag/flags via packed attrib
layout(location = 1) in uvec2 inTagFlags;   // x = poseTag (0..24), y = flags
layout(location = 2) in vec2  inOctNorm;    // snorm8x2 octahedral normal
layout(location = 3) in vec4  inColorShade; // unorm8x4 r,g,b,shade
layout(location = 4) in vec2  inUv;         // float16x2 UV
layout(location = 5) in vec4  inMatSlot;    // unorm8 rough, unorm8 metal, u8 texSlotPlus1, pad

layout(set = 0, binding = 0) uniform FrameUbo {
    vec4 cam;            // panX, panZ, tiltY, tiltZ
    vec4 projection;     // offsetY, invHalfW, invHalfH, invDepthDiv (1/20 or 1/26)
    vec4 boundsMin;      // xyz = slot AABB min, w = indoor (0/1)
    vec4 boundsExt;      // xyz = slot AABB extent, w = shadowOn (0/1)
    vec4 actorPose;      // x, z, bob, breath
    vec4 actorFacingBar; // xy = facing, zw = shadowNormalOffset, shadowMode
    vec4 bars;           // health, charge, revive, shadowPass (0=color, 1=depth)
    vec4 bossA;          // x, z, cosYaw, sinYaw
    vec4 bossB;          // bodyLift, wingFlap, legLift, hitFlash
    vec4 bossC;          // flameLift, pad, pad, pad
    vec4 bossFlame[6];   // xyz = local flame delta
    mat4 shadowMatrix;
    vec4 biasParams;     // b0, b1, tauMax, shadowFloor
    uvec4 dynShadowMask; // xy = 64-bit dynamic shadow mask, z = texturesOn, w = logoOn
    vec4 clipRot;        // logical->framebuffer clip rotation (surface pre-transform inverse)
} u;

layout(location = 0) out vec3 vAmbient;
layout(location = 1) out vec3 vDirect;
layout(location = 2) out vec3 vWorld;
layout(location = 3) out float vFloorMask;
layout(location = 4) out vec2 vUv;
layout(location = 5) out flat uint vTexSlotPlus1;
layout(location = 6) out vec3 vShadowUv;
layout(location = 7) out float vCvxBias;

vec3 decodeOct16(vec2 e) {
    vec3 n = vec3(e.xy, 1.0 - abs(e.x) - abs(e.y));
    if (n.z < 0.0) {
        vec2 s = vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
        n.xy = (1.0 - abs(n.yx)) * s;
    }
    return normalize(n);
}

void main() {
    vec3 pos = u.boundsMin.xyz + inPosNormTag.xyz * u.boundsExt.xyz;
    vec3 normal = decodeOct16(inOctNorm);
    vec3 albedo = inColorShade.rgb;
    float materialShade = inColorShade.a;
    uint tag = inTagFlags.x;

    // Exact Ramen Time pose-tag contract (player_health_bar_tests):
    //   tags 7..16  = resident boss (Golden Chicken)
    //   tags 17..19 = resident player bar fills (health, charge, revive)
    //   tags 1..6   = resident player body/egg/limbs
    if (tag >= 7u && tag <= 16u) {
        if (tag >= 11u) pos += u.bossFlame[tag - 11u].xyz;
        if (tag == 9u)  pos.y += u.bossB.y;
        float brx = pos.x * u.bossA.z + pos.z * u.bossA.w;
        float brz = -pos.x * u.bossA.w + pos.z * u.bossA.z;
        pos.x = brx + u.bossA.x;
        pos.z = brz + u.bossA.y;
        float bnx = normal.x * u.bossA.z + normal.z * u.bossA.w;
        float bnz = -normal.x * u.bossA.w + normal.z * u.bossA.z;
        normal.x = bnx; normal.z = bnz;
        pos.y += (tag == 10u) ? u.bossB.z : ((tag >= 11u) ? u.bossC.x : u.bossB.x);
        if (tag == 7u || tag == 9u || tag == 10u) {
            albedo = min(vec3(1.0), albedo + u.bossB.w * (1.0 - albedo) * 0.8);
        }
    } else {
        if (tag == 17u)      pos.x *= u.bars.x;
        else if (tag == 18u) pos.x *= u.bars.y;
        else if (tag == 19u) pos.x *= u.bars.z;
        if (tag == 3u)       pos.z += 4.0 * u.actorPose.z;
        else if (tag == 4u)  pos.z -= 4.0 * u.actorPose.z;
        else if (tag == 5u)  pos.z -= 3.0 * u.actorPose.z;
        else if (tag == 6u)  pos.z += 3.0 * u.actorPose.z;
        // Street gait shares the actor and bar channels with the GLES path.
        if (tag == 21u || tag == 22u) {
            float hip = max(0.72 * u.bars.z, 1e-4);
            float lift = tag == 21u ? u.bars.x : u.bars.y;
            float swing = tag == 21u ? u.actorPose.z : -u.actorPose.z;
            float weight = clamp(1.0 - pos.y / hip, 0.0, 1.0);
            pos.yz += weight * vec2(lift, swing);
            if (weight > 0.0 && weight < 1.0) {
                float denom = 1.0 - lift / hip;
                if (abs(denom) > 1e-4) {
                    normal.y = (normal.y + swing / hip * normal.z) / denom;
                    normal = normalize(normal);
                }
            }
        } else if (tag == 23u || tag == 24u) {
            float shoulder = 1.12 * u.bars.z;
            float angle = (tag == 23u ? 1.0 : -1.0) * u.actorPose.z * 1.7;
            float c = cos(angle), s = sin(angle);
            mat2 turn = mat2(c, s, -s, c);
            pos.yz = turn * (pos.yz - vec2(shoulder, 0.0)) + vec2(shoulder, 0.0);
            normal.yz = turn * normal.yz;
        }
        if (tag == 1u || (tag >= 3u && tag <= 6u) || (tag >= 20u && tag <= 24u)) {
            float fl = length(u.actorFacingBar.xy);
            if (fl > 0.001) {
                float c = u.actorFacingBar.y / fl;
                float s = u.actorFacingBar.x / fl;
                float rx = pos.x * c + pos.z * s;
                float rz = -pos.x * s + pos.z * c;
                pos.x = rx; pos.z = rz;
                float nrx = normal.x * c + normal.z * s;
                float nrz = -normal.x * s + normal.z * c;
                normal.x = nrx; normal.z = nrz;
            }
        }
        pos.xz += u.actorPose.xy;
        if (tag == 1u || tag == 5u || tag == 6u) pos.y += u.actorPose.z + u.actorPose.w;
        if (tag == 20u || tag == 23u || tag == 24u) pos.y += (u.bars.x + u.bars.y) * 0.24 + u.actorPose.w;
        if (tag == 2u) pos.xz += u.actorFacingBar.xy * 0.6;
    }

    vec3 shdPos = pos + normal * u.actorFacingBar.z;
    vec4 sc = u.shadowMatrix * vec4(shdPos, 1.0);
    if (u.bars.w > 0.5) {
        gl_Position = sc;
        vAmbient = vec3(0.0); vDirect = vec3(0.0); vWorld = pos;
        vFloorMask = 0.0; vUv = inUv; vTexSlotPlus1 = 0u;
        vShadowUv = vec3(0.0); vCvxBias = 0.0;
        return;
    }

    vec3 projected = vec3(
        (pos.x - u.cam.x) * u.projection.y,
        (pos.y * u.cam.z - (pos.z - u.cam.y) * u.cam.w + u.projection.x) * u.projection.z,
        (-(pos.z - u.cam.y) * u.cam.z - pos.y * u.cam.w) * u.projection.w
    );
    vec2 logicalClip = vec2(projected.x, -projected.y);
    vec2 fbClip = vec2(u.clipRot.x * logicalClip.x + u.clipRot.y * logicalClip.y,
                       u.clipRot.z * logicalClip.x + u.clipRot.w * logicalClip.y);
    gl_Position = vec4(fbClip, projected.z * 0.5 + 0.5, 1.0);

    vec3 lightDir = normalize(vec3(0.35, 1.0, 0.65));
    float ndlRaw = dot(normal, lightDir);
    float ndl = max(0.0, ndlRaw);
    float band = 0.30 + 0.31 * smoothstep(0.22, 0.35, ndl) + 0.39 * smoothstep(0.57, 0.72, ndl);
    float indoor = u.boundsMin.w;
    vec3 sky = mix(vec3(0.25, 0.34, 0.49), vec3(0.35, 0.31, 0.28), indoor);
    vec3 bounce = mix(vec3(0.20, 0.22, 0.33), vec3(0.29, 0.22, 0.20), indoor);
    vec3 ambient = mix(bounce, sky, clamp(normal.y * 0.5 + 0.5, 0.0, 1.0));
    vec3 direct = mix(vec3(0.82, 0.77, 0.65), vec3(0.91, 0.73, 0.48), indoor) * band;
    for (int i = 0; i < 3; ++i) {
        vec3 d = pos - vec3(float(i - 1) * 6.0, 2.8, -4.8);
        float pool = max(0.0, 1.0 - dot(d, d) / 24.0);
        ambient += vec3(0.25, 0.12, 0.043) * pool * pool * indoor;
    }
    vec3 rawViewDir = vec3(0.0, u.cam.w, u.cam.z);
    vec3 viewDir = dot(rawViewDir, rawViewDir) > 1e-8 ? normalize(rawViewDir) : vec3(0.0, 0.0, 1.0);
    float rim = 1.0 - max(0.0, dot(normal, viewDir));
    float edgeLight = smoothstep(0.62, 0.94, rim) * smoothstep(-0.12, 0.72, normal.y);
    ambient += mix(vec3(0.075, 0.12, 0.20), vec3(0.18, 0.11, 0.065), indoor) * edgeLight;

    // R5-06 validated: native pow(ndh, shininess) beats Remez/Lyon/HalfOct in speed & accuracy!
    vec3 halfDir = normalize(lightDir + viewDir);
    float roughness = clamp(inMatSlot.x, 0.0, 1.0);
    float metalness = clamp(inMatSlot.y, 0.0, 1.0);
    vec3 f0 = mix(vec3(0.04), albedo, metalness);
    float shininess = mix(64.0, 4.0, roughness);
    float ndh = max(dot(normal, halfDir), 0.0);
    float spec = pow(ndh, shininess) * (0.15 + 0.85 * (1.0 - roughness));
    vec3 specular = f0 * spec;

    float ao = (normal.y < 0.9) ? mix(0.7, 1.0, clamp(pos.y * 2.0, 0.0, 1.0)) : 1.0;
    vAmbient = albedo * ambient * (1.0 - metalness) * ao * materialShade;
    vDirect = (albedo * direct * (1.0 - metalness) * ao + specular) * materialShade;
    vWorld = pos;
    vFloorMask = step(0.9, normal.y) * step(-0.05, pos.y) * step(pos.y, 0.06);
    vUv = inUv;
    vTexSlotPlus1 = uint(inMatSlot.z + 0.5);
    vShadowUv = vec3(sc.xy / max(sc.w, 1e-6) * 0.5 + 0.5, sc.z / max(sc.w, 1e-6));

    // NaN-safe C^1 CVX-Bias vertex hoist (R5-07 & R5-08)
    float b0 = u.biasParams.x, b1 = u.biasParams.y, tauMax = max(u.biasParams.z, 1e-4);
    float onePlusT2 = 1.0 + tauMax * tauMax;
    float cStar = inversesqrt(onePlusT2);
    float slope = -(onePlusT2 / cStar) / tauMax;
    float c = clamp(isnan(ndlRaw) ? 0.0 : ndlRaw, -1.0, 1.0);
    float fHat = (c < cStar) ? (tauMax + slope * (c - cStar))
                             : (sqrt(max(0.0, 1.0 - c * c)) / c);
    vCvxBias = b0 + b1 * fHat + 1.0e-5;
}
