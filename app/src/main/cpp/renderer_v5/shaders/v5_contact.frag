#version 450
// ============================================================================
// v5_contact.frag — Batch E contact-shadow disc. Black with radial alpha;
// the pipeline blends srcAlpha / oneMinusSrcAlpha over the lit scene,
// matching the GLES blob fade (center opacity, rim transparent).
// ============================================================================
layout(location = 0) in float vAlpha;
layout(location = 0) out vec4 oColor;

void main() {
    oColor = vec4(0.0, 0.0, 0.0, clamp(vAlpha, 0.0, 1.0));
}
