# WORK_QUEUE.md — Operation Seven-Day Autonomous Development

Prioritized actionable tasks. Highest priority first. Pull from the fallback queue when blocked.

## In progress

1. **Review fixes PUSHED 2026-11-11 ~14:01 EST as e0b33870 (11 changed paths).** Tray capacity (order() combined cap), controller Dodge at counterPanel==1, Miss Ramen beat pacing. Full regression 170/170, checksum 3422. GameActivity.java change NOT host-verified; needs device check when the Pixel returns.
2. **Grok RT-007 + RT-008 assigned 2026-11-11 ~14:00 EST** (via COMMUNICATION.md): RT-007 independent review of Miss Ramen wiring + review fixes under the new defect-discovery rule; RT-008 Day 3 task 12 usability/edge-case adversarial testing. RT-004 still open, no delivery as of ~14:00 EST (~5.5h). Grok's review role is now a mandatory gate step (defect rule step 6).
3. **Day 3 task 10 Phase 1 audit DONE, Phase 2 (G1+G7) PUSHED 2026-11-11 ~14:31 EST as dcd6f344 (18 changed paths).** Findings in docs/automation/muse-week/navigation-audit-2026-11-11.md (12 gaps). G1: guide wired into HUD via explorationGuideText(); G7: 44 prompts fixed to "Press Confirm". Regression 170/170, checksum 3422. native.cpp JNI change NOT host-verified. Next in the audit order: G2 (touch interact + touch counter return).
4. **25-NPC optimization** (Day 4 work, started early) — Coordinator `a36c8476` DONE; integrated tree assembled, full 175-suite gate still running (no done marker as of ~14:00 EST). Verdict pending.
5. **Seamless world** (Day 3 work, started early) — Coordinator `c6e31e3b` DONE; S2 verified 171/171, integrated build running. S1/S4 regressions unverified. Final handoff pending.

## Next (Day 1)

4. **Automated Android smoke test** — Scripts for APK install, launch, navigation, screenshot, logcat, save/continue, lifecycle, crash detection. Blocked on emulator (see BLOCKERS.md); use real Pixel when available.
5. **Gameplay baseline audit** — First-hour route: Market arrival, enter, order, Golden Chicken, Geno guidance, Canal, Kettle Warden, cook/serve, additional destinations. Record confusion/stuck points.
6. **Branch reconciliation** — Assess `main` vs `pixel-10-pro-xl-development` divergence. Main is the integration baseline (ccac6ecf). Pixel branch is older (5cace13e, v0.1.24). Do not assume newer version means more complete.

## Day 2: Restaurants

7. **Restaurant interaction audit** — Steam Lantern + one more (Miss Ramen or Hurricane Betty's). Record incomplete interactions.
8. **Complete second restaurant** — One cohesive experience using existing systems. No second cooking engine.
9. **Restaurant integration tests** — Enter/exit, staff, activity, rewards once, save/reload, revisit, interrupt, controller disconnect.

## Day 3: World and NPCs

10. **Navigation and objective clarity** — Door visibility, prompts, route descriptions, objective markers, transition feedback, map readability.
11. **NPC interactions and persistence** — At least one NPC that is encountered naturally, responds to a player action, remembers, changes later, and preserves after Save/Continue.
12. **Usability and edge cases** — Repeated interaction, cancellation, save during activity, controller disconnect, multi-player interaction, absent NPC, repeated entry, out-of-order objectives.

## Day 4: NPC density and optimization

13. **NPC performance baseline** — Profile model creation, transforms, allocations, buffer uploads, draw calls, sim time, render time. Reproducible 25-visible-NPC density test.
14. **Rendering optimization** — Mesh caching, GPU-resident geometry, instancing, culling, LOD. (Overlaps Workstream 2; integrate coordinator results.)
15. **Simulation efficiency** — Lower-frequency distant pedestrian updates with interpolation. Preserve tick rate, determinism, saves.

## Day 5: Visual fidelity

16. **Graphics bottleneck audit** — Mesh rebuilding, material switches, buffer uploads, draw calls, lighting, transparency, overdraw, particles, shadows, resolution.
17. **One high-quality visual slice** — Worcester Public Market + surroundings. Materials, lighting, composition, silhouettes, food, particles, shadows, animation.
18. **Visual comparison and thermal policy** — Screenshots at 900/720/540 heights. Validate HUD, telegraphs, character ID, menu text, rain, color-independent cues. Thermal transitions.

## Day 6: RamenSR research

19. **TPU feasibility** — Tensor SDK, LiteRT, Tensor G5 model compilation, quantization, shapes, operators, HardwareBuffer, GLES integration. Document blockers if unavailable.
20. **Conventional upscaling baseline** — Native, bilinear, FSR 1-style, sharpening. Preserve original backend as fallback. Measure costs.
21. **RamenSR experiment** — Small CNN, training pairs from Ramen Time, lightweight inference, quantization, fixed shapes, deterministic benchmarks. Do NOT integrate into production loop unless net benefit is demonstrated.

## Day 7: Quality, integration, release readiness

22. **Full integration regression** — CTest, Android debug build, JVM tests, JNI, save/reload, rendering fallback, gameplay compatibility, 4-player, NPC persistence, restaurant, navigation, performance.
23. **Device validation and defect repair** — Fresh/continue campaign, Market, ordering, Golden Chicken, Canal, Kettle Warden, second restaurant, NPCs, transitions, weather, performance modes, lifecycle. Prioritize P0/P1.
24. **Final hardening and handoff** — Clean integration branch, commit history, artifacts, test results, device evidence, performance results, unresolved defects, completed features, limitations, next-week queue. Write WEEKLY_REPORT.md.

## Fallback queue (Priority A-F)

See the directive section 9. Highest-priority unblocked item first. Do not polish low-priority visuals while a major gameplay issue remains.

## Done 2026-11-11
- Review fixes pushed e0b33870 (tray capacity, controller Dodge, Miss Ramen pacing).
- Day 3 task 10 Phase 1 audit done (navigation-audit-2026-11-11.md, 12 gaps).
- Day 3 task 10 Phase 2 (G1+G7) pushed dcd6f344.
- Grok RT-004b received + acked; RT-007 + RT-008 assigned (M-001/M-002); G1+G7 added to RT-007 (M-003).

## Queued 2026-11-12 ~07:00 EST (from device pass 2; run AFTER the Grok-fix push, never concurrently on the same tree)
- Q-OPEN-EXIT: investigate how the opening Golden Chicken fight exits to exploration on input without a victory (save decode 2026-11-12: exploring=1 with RTOPEN stage=Fight + RTARENA 567 HP + RTBOSS zeros). Determine the handler path and whether the stale arena/fight state can re-trigger. Add a regression test for the confirmed mechanism. (Device evidence: DEVICE_RESULTS.md 2026-11-12 pass 2.)
- Q-EXPLORE-BAR: investigate why the joined player's health bar renders in live exploration on device despite 32f79171 ("health bar only in boss fights"). Trace the exploration draw path (buildPlayerModel showHealth threading / drawPerson replacement) against current main. Code decision + regression coverage; do not re-shoot until the code question is answered.
