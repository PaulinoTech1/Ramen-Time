#version 450
// ============================================================================
// v5_contact.vert — Batch E contact-shadow disc (blend pipeline).
// World-space fan verts (x, y, z, alpha) at the GLES blob height; the
// projection matches v5_box_3face.vert exactly.
// ============================================================================
layout(location = 0) in vec4 aPosAlpha; // xyz = world pos, w = disc alpha

layout(push_constant) uniform ContactPush {
    vec4 cam;        // panX, panZ, tiltY, tiltZ
    vec4 projection; // offsetY, invHalfW, invHalfH, invDepthDiv
} pc;

layout(location = 0) out float vAlpha;

void main() {
    vec3 wp = aPosAlpha.xyz;
    vec3 projected = vec3(
        (wp.x - pc.cam.x) * pc.projection.y,
        (wp.y * pc.cam.z - (wp.z - pc.cam.y) * pc.cam.w + pc.projection.x) * pc.projection.z,
        (-(wp.z - pc.cam.y) * pc.cam.z - wp.y * pc.cam.w) * pc.projection.w
    );
    gl_Position = vec4(projected.x, -projected.y, projected.z * 0.5 + 0.5, 1.0);
    vAlpha = aPosAlpha.w;
}
