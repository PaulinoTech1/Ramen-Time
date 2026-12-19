#version 450
// ============================================================================
// v5_box_3face.vert — Production 3-Face Analytic Box Puller (Vulkan 1.1+)
// R5-03 proved 0 / 10,485,760 pixel mismatches vs 6-face VBO with backface
// culling. In-game pairing is VK_CULL_MODE_BACK_BIT +
// VK_FRONT_FACE_COUNTER_CLOCKWISE: logicalClip negates projected Y below,
// so the emitted faces wind counter-clockwise in framebuffer coordinates
// (the R5-03 harness emitted clip Y un-negated).
// Emits ONLY the 3 front-facing faces (18 verts/box = 6 tris), zero VBO/EBO!
// ============================================================================

struct BoxRecPre {
    vec4 centerAndCos;   // xyz = center, w = cos(yaw)
    vec4 halfExtAndSin;  // xyz = half-extents, w = sin(yaw)
    vec4 colorAndPad;    // xyz = tint RGB, w = reserved
};
layout(std430, set = 0, binding = 0) readonly buffer BoxBuf { BoxRecPre boxes[]; };

layout(push_constant) uniform BoxPush {
    vec4 cam;        // panX, panZ, tiltY, tiltZ
    vec4 projection; // offsetY, invHalfW, invHalfH, invDepthDiv (1/20 or 1/26)
    vec4 viewDir;    // xyz = ortho view dir (0, tiltZ, tiltY), w = passMode (0=color, 1=shadow)
    mat4 shadowMatrix;
    vec4 clipRot;    // logical->framebuffer clip rotation (surface pre-transform inverse)
} pc;

layout(location = 0) out vec3 vColor;
layout(location = 1) out vec3 vShadowUv;
layout(location = 2) out float vCvxBias;

void main() {
    uint boxIdx = uint(gl_VertexIndex) / 18u;
    uint localV = uint(gl_VertexIndex) % 18u;
    uint faceId = localV / 6u;
    uint triV   = localV % 6u;
    if (boxIdx >= uint(boxes.length())) {
        gl_Position = vec4(0.0, 0.0, 2.0, 1.0);
        vColor = vec3(0.0); vShadowUv = vec3(0.0); vCvxBias = 0.0;
        return;
    }

    BoxRecPre b = boxes[boxIdx];
    float cy = b.centerAndCos.w;
    float sy = b.halfExtAndSin.w;
    mat3 R = mat3(
        vec3( cy, 0.0, -sy),
        vec3(0.0, 1.0,  0.0),
        vec3( sy, 0.0,  cy)
    );
    vec3 localView = transpose(R) * pc.viewDir.xyz;
    vec3 s = vec3(
        localView.x >= 0.0 ? 1.0 : -1.0,
        localView.y >= 0.0 ? 1.0 : -1.0,
        localView.z >= 0.0 ? 1.0 : -1.0
    );

    const vec2 q[6] = vec2[](
        vec2(-1.0, -1.0), vec2( 1.0, -1.0), vec2( 1.0,  1.0),
        vec2(-1.0, -1.0), vec2( 1.0,  1.0), vec2(-1.0,  1.0)
    );
    vec2 uv = q[triV];
    vec3 lp, ln;
    float faceShade = 1.0;
    if (faceId == 0u) {
        lp = vec3(s.x, uv.y, -s.x * uv.x);
        ln = vec3(s.x, 0.0, 0.0);
        faceShade = (s.x > 0.0) ? 0.75 : 0.65;
    } else if (faceId == 1u) {
        lp = vec3(uv.x, s.y, -s.y * uv.y);
        ln = vec3(0.0, s.y, 0.0);
        faceShade = (s.y > 0.0) ? 1.0 : 0.60;
    } else {
        lp = vec3(s.z * uv.x, uv.y, s.z);
        ln = vec3(0.0, 0.0, s.z);
        faceShade = (s.z > 0.0) ? 0.85 : 0.70;
    }

    vec3 pLoc = lp * b.halfExtAndSin.xyz;
    vec3 wp = vec3(
        b.centerAndCos.x + cy * pLoc.x + sy * pLoc.z,
        b.centerAndCos.y + pLoc.y,
        b.centerAndCos.z - sy * pLoc.x + cy * pLoc.z
    );
    vec3 wn = vec3(cy * ln.x + sy * ln.z, ln.y, -sy * ln.x + cy * ln.z);
    vec4 sc = pc.shadowMatrix * vec4(wp, 1.0);

    if (pc.viewDir.w > 0.5) {
        gl_Position = sc;
        vColor = vec3(0.0); vShadowUv = vec3(0.0); vCvxBias = 0.0;
        return;
    }

    vec3 projected = vec3(
        (wp.x - pc.cam.x) * pc.projection.y,
        (wp.y * pc.cam.z - (wp.z - pc.cam.y) * pc.cam.w + pc.projection.x) * pc.projection.z,
        (-(wp.z - pc.cam.y) * pc.cam.z - wp.y * pc.cam.w) * pc.projection.w
    );
    vec2 logicalClip = vec2(projected.x, -projected.y);
    vec2 fbClip = vec2(pc.clipRot.x * logicalClip.x + pc.clipRot.y * logicalClip.y,
                       pc.clipRot.z * logicalClip.x + pc.clipRot.w * logicalClip.y);
    gl_Position = vec4(fbClip, projected.z * 0.5 + 0.5, 1.0);
    vColor = b.colorAndPad.rgb * faceShade;
    vShadowUv = vec3(sc.xy / max(sc.w, 1e-6) * 0.5 + 0.5, sc.z / max(sc.w, 1e-6));

    // NaN-safe CVX-Bias
    float ndlRaw = dot(wn, normalize(vec3(0.35, 1.0, 0.65)));
    float ndl = clamp(isnan(ndlRaw) ? 0.0 : ndlRaw, -1.0, 1.0);
    const float b0 = 0.0015, b1 = 0.0019, tauMax = 4.2;
    const float onePlusT2 = 1.0 + tauMax * tauMax;
    const float cStar = inversesqrt(onePlusT2);
    const float slope = -(onePlusT2 / cStar) / tauMax;
    float fHat = (ndl < cStar) ? (tauMax + slope * (ndl - cStar))
                               : (sqrt(max(0.0, 1.0 - ndl * ndl)) / ndl);
    vCvxBias = min(b0 + b1 * fHat + 1.0e-5, b0 + b1 * tauMax);
}
