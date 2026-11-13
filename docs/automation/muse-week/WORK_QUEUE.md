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
- Q-OPEN-EXIT: investigate how the opening Golden Chicken fight exits to exploration on input without a victory (save decode 2026-11-12: exploring=1 with RTOPEN stage=Fight + RTARENA 567 HP + RTBOSS zeros). Determine the handler path and whether the stale arena/fight state can re-trigger. Add a regression test for the confirmed mechanism. (Device evidence: DEVICE_RESULTS.md 2026-11-12 pass 2.) RESOLVED 2026-11-12: INTENDED defeat handoff, not an input exit. CampaignProgress::observe sets Defeat when every present player is down; the step tail closes counter/story/cat/customer, enters the world, and starts Geno's guidance, deliberately leaving the arena unreset. The stale record cannot re-trigger (opening.step returns false at Fight stage; the exploring branch returns before the fight branch; the Defeat guard blocks arena stepping after a counter visit); the restore guard rejects exploring+live-fight combinations; the retry rebuilds a fresh 600 HP arena. Pinned by 69 new checks in tests/session_integration_tests.cpp. Adjacent finding RESOLVED 2026-11-12: Boss ruled the re-fire a DEFECT (~13:10 EST, fix the guard). The :1707 guard now always re-enters exploration but fires the guidance only while owed (!genoGreeted), matching the :1798 guard; the per-loss repeat in the step tail is unchanged (designed, pinned by geno_tests). The Leave-cycle pin was updated (no re-fire across two Leave cycles), plus owed-guidance and restore-composition blocks; the soak assertion was corrected (counter visits are legitimate; the old exploration-only assertion relied on the re-fired scene freezing the walker). session_integration 611 to 633 checks. No save-format change; zero Java/native changes.
- Q-EXPLORE-BAR: investigate why the joined player's health bar renders in live exploration on device despite 32f79171 ("health bar only in boss fights"). Trace the exploration draw path (buildPlayerModel showHealth threading / drawPerson replacement) against current main. Code decision + regression coverage; do not re-shoot until the code question is answered. RESOLVED 2026-11-12: NO DEFECT on main; the device build predated the fix. The Nov 10 build was installed 14:34 EST from the pre-push integrated tree, four hours before 32f79171 was pushed (18:26 EST); that tree's buildPlayerModel has no showHealth parameter and draws the bar unconditionally (verified in ~/workspace/ramen-time-workers/integrated and at aff1fd5c on GitHub). Current main passes showHealth=false in exploration, both caches key on showHealth, and the behavior is already pinned by player_models_tests + actor_pose_tests. No code change; the fix reaches the device with the next build. The "from main ccac6ecf" baseline claim is corrected: the install predates ccac6ecf (18:57 EST) too.

## AAA graphics overhaul (Boss directive 2026-11-12 ~14:05 EST; direction picked ~14:08 EST)

Direction: REALISTIC LIGHT, STYLIZED ART. Fixed oblique camera stays; graphics only; 30 FPS floor; GLES 3.0 only; no save changes. Design doc: docs/design/aaa-lighting-design.md.

- Phase 1A DONE 2026-11-12: lighting/shadow design doc + directional shadow map implemented (gameplay/shadow_map.h math, gfx.h lit/egg shaders + depth program, boxes.h box shaders + depth program, stream.h replayDepth, native.cpp renderShadowMap hook). Host tests: render_cost 3155 to 3321 checks (+166), gate stays 170 suites. Gate green (170/170, checksum 3422). ALL GL changes IMPLEMENTED_UNVERIFIED until a device build; device verification checklist in the design doc section 7. Step-6 Grok challenge owed after the push (parent's job).
- Golden model transformation DONE 2026-11-12 (Boss milestone, audit G1+G3+G4, opening fight only): per-phase silhouettes, facing, legs, enrage, hit flash, per-part materials, Metal tile on the phase-1 body. Gate green (170/170, checksum 3422); models_tests 36 to 77, render_cost 3321 to 3323. ALL GL-facing changes IMPLEMENTED_UNVERIFIED until a device build. Step-6 Grok challenge owed after the push (parent's job). Out of scope and untouched: G2 arena, G5 HP bar, G6 stand-ins, G7/G8 effects, Susano, regionals.
- Golden fight expansion DONE 2026-11-12 (Boss-approved design 15:06 EST; scope expansion overrides the graphics-only focus for these items only): menacing cluck (procedural CuePlayer.playCluck, idle windows only), black hole mash QTE (12 presses in 90 ticks, per-player judging, freeze, failure downs the player), Ember Ring (P2) + Triple Volley (P1). Gate green (170/170, checksum 2626 RE-BASELINED from 3422, Boss-approved 15:54 EST; bisect-verified, pool entries the sole cause). Java + native drawing IMPLEMENTED_UNVERIFIED until a device build. Step-6 Grok challenge owed after the push (parent's job).
- Grok step-6 fix batch DONE 2026-11-12 (G-021 shadow mediums + G-025/G-026 mash defects; H-1 closed by Boss ruling, no behavior change): everDisconnected fairness flag (H-2), downed+disconnected presence filter (M-1), closeQteCooldown=300 at mash resolution (M-3), promptTargets outcome scoping (L-1), EmberRing marker clamps (L-3), texel-grid translation snap in shadowFit + GL_NONE depth FBO (G-021 mediums), design doc corrections (drains, bias figures, glslang-clean 12/12), G-017..G-026 mirrors. Gate green (170/170, checksum 2626 unchanged); chicken_pressure 68 to 85, render_cost 3323 to 3404. GL/native drawing IMPLEMENTED_UNVERIFIED until a device build. Step-6 Grok re-challenge owed after the push (parent's job).
- Phase 1B QUEUED (design only, in the doc): normal mapping, emissive materials, fog/atmosphere (fresh design, NOT the refused unlanded patch), light rig.
- Phase 2 QUEUED: textures + environment (asset texture pipeline, size budget owed before starting: real textures push past the ~5 MB target).
- Phase 3 QUEUED: post + atmosphere (FBO post-processing plan, render-scaling FBO as the hook).
- Phase 4 QUEUED: characters + bosses (model/animation budgets in the doc).

## Controller compatibility engine (Boss spec 2026-11-12 ~16:33 EST; staged A-H)

- Stage A audit DONE 2026-11-12: ~/workspace/ramen-time-controller-audit-2026-11-12.md (1,252 lines). JNI 44/59 packet + 11-float stride + silent guard verified current; ~30 Java + 236 C++ capacity-4 sites must not change; gaps: no AXIS_RX/RY fallback, no hat read, trigger axes never consumed, one global unversioned remap map, no Java/JNI test coverage.
- Stage B registry DONE 2026-11-12 (Boss-approved scope 16:47 EST): observer-only 12-device ControllerRegistry + DeviceRecord (Android-free, Assignments precedent), wired into Controllers.refresh/key/motion, zero GameActivity changes, lobby inventory shows count/cap + unregistered reasons + ambiguity. 13th-device policy (Boss-decided 16:47 EST): rejected, shown "registry full", eligible next refresh after a disconnect. ControllerRegistryChecks + the 18 assignment checks (unmodified) wired into tests/run-controller-registry.cmd + verify-gameplay.ps1. JNI contract test EXPLICITLY DEFERRED to Stage G. Java IMPLEMENTED_UNVERIFIED until a PC javac gate runs. Step-6 Grok challenge owed after the push (parent's job).
- G-028 fix batch DONE 2026-11-12 (re-challenge PASS with conditions, 0 Blocker/High): B-M2 syncRegistry guard + vibrator-cap cache (IMPLEMENTED_UNVERIFIED; no pure-Java check expressible); B-M1/B-M4 recorded as documented limitations in DECISIONS.md; B-M3 decided (registry-full devices must not join; enforcement with 12-player join gating, Phases E/F). Javac gate result (G-028): 18 assignment + 89 registry checks EXIT=0 on PS5Killer JBR, so the registry checks are PC-verified; Controllers.java/ControllerActivity.java still unverified.
- G-033 fix batch DONE 2026-11-12 (re-challenge 0 Blocker/High/Medium, verdicts A-M2/A-M3 SOUND): L-A1 permanent snapshot removal on leave + A-A2 rescue-timeout accounting + L-A4 exit membership tests (qte 159 to 200, chicken_pressure 89 to 94); L-B1 tripwire documentation + L-B2 zoom-out walk + L-B3 texel invariant (render_cost 5297 to 5864, shadow_map.h untouched); F1 Controllers compile gate (tests/run-controllers-compile.cmd, JDK/SDK-guarded, registered in verify-gameplay.ps1; Grok's run owed; B-M2 stays "compiled clean by Grok, behavior unverified"); L-C1 cache invalidation on device change + L-C2 carry-forward of exception-skipped devices + L-C3 first-failure Log.w (IMPLEMENTED_UNVERIFIED); gfx.h comment hedged. Gate 171/171, checksum 2626 unchanged. Step-6 Grok re-challenge owed after the push (parent's job).
- G-037 fix batch DONE 2026-11-12 (re-challenge MSVC gate PASS, verdict 4 REMOVE freezeTargets, verdict 5 A-A2 correct for production): freezeTargets removed (function + 5 call sites; L-A4 tests kept); L-F1 .cmd SKIP goto fix + A-F2 SKIPPED marker with ps1 verdict reporting (Grok's re-run including parenthesized paths owed); L-A7 pause-time presence observation (QteSequence::observePresence + Session::observeCinematicPresence + zero-step native wiring, IMPLEMENTED_UNVERIFIED; no-render limit documented); A-A7 responded-disconnect stall fix (suspension-only gate, H-2 preserved; no existing test depended on the stall); A-A6 rescue comments; A-A8 stopOnMiss def pin (mutation-verified); A-B4 zoom-out texel monotonicity + clamp engagement (shadow_map.h untouched); A-C4 identity guard + vendor:product-only Log.w + L-C2 rejected-list comment (IMPLEMENTED_UNVERIFIED). Suites: qte 200 to 219, chicken_pressure 94 to 105, render_cost 5864 to 6252. Gate 171/171, checksum 2626 unchanged. Step-6 Grok re-challenge owed after the push (parent's job).
- Stage C QUEUED: normalization (mapper, RX/RY fallback, HAT_X, axis-only L2, trigger dedup; bit-identical DualSense default profile).
- Stage D QUEUED: calibration wizard + versioned persisted profiles.
- Stage E QUEUED: 12-slot lobby interface (C1 stays an open Boss decision; no cat-menu route added silently).
- Stage F QUEUED: haptics capability detection + per-device safeguards.
- Stage G QUEUED: full regression + JNI contract test + PC compile/build gates.
- Stage H QUEUED: hardware validation (blocked on physical controllers + hub; blocked items stay blocked, never passed from mocks).

## Twelve-player expansion (Boss spec 2026-11-12 ~17:03 EST; build directive 17:17 EST)

Target: 12 PLAYABLE characters connected through a USB hub (Boss scope correction 16:55 EST; the controller spec's 12-connected/4-playable text is superseded). Work in the isolated worktree ~/workspace/ramen-time-12player/ (base 18a5c6c0); the worktree never pushes; integration to main is a gated file copy. Design doc (roster/canon, save migration, packet growth, camera, balance, perf budget) with Grok challenge must be approved before any core implementation. SUPERSEDED 2026-11-12 17:17 EST by the build directive (Boss: build the whole thing, work nonstop until done): per-phase documented decisions plus Grok challenge govern; no separate design-doc approval gate (see DECISIONS.md; the 16:58 sentence stands as history).

- Phase B DONE 2026-11-12: character identity. Persistent character profiles (ProfileId distinct from controller ids, slot numbers, display names; roster cap 32), customizable display names with an explicit validation policy (strict UTF-8, 1-20 code points, no controls, duplicates allowed, rename preserves progression, delete requires explicit confirmation), eight new templates (Noor PROVISIONAL, Pax, Ember, Nori, Ciel, Lou, Inez, Reed) with distinctive appearance/silhouette/symbol and an identical fresh baseline (no superiority either direction), versioned RTPROFILE 1 serialization with strict validation and transactional load. Active gameplay stays 4-player; zero Java changes; storage wiring deferred to Phase C; character-select UI deferred to Phase F; no save migration; no balance changes. Gate green in the worktree (171/171, checksum 2626 unchanged, 0 Terminated); fresh main gate + push follow in the same job. Step-6 Grok challenge owed after the push (parent's job). Template 5 name "Noor" is PROVISIONAL and Boss-renameable (spec "Mara" collides with NPC Mara the Kind Employee).
- Phase B hardening DONE 2026-11-12 (G-030/G-031): name policy hardened (visible-content requirement + rejected blank/format/bidi classes), nextId bounded by INT64_MAX with strict first-line parsing, round-trip canonicality on load, .tools creation in the .cmd runner, direct <cmath> include; M-4 recorded as a Phase C precondition; advisories accepted and documented. Suite 894 to 997 checks; gate 171/171, checksum 2626 unchanged. Step-6 Grok re-challenge owed after the push (parent's job).
- M-H1 name-policy fix batch DONE 2026-11-12 (G-034/G-035): UCD-generated non-visible table (tools/generate_name_policy_tables.py, UCD 15.0.0, checked in at gameplay/name_policy_tables.h; oracle-verified over all code points), L-H2 edge rule, L-H3 first-12 visible rule, A-H4 parse guard, A-H5 denormal probe (no clamping), A-H6 accepted, cinematic.h:94 damage correction (25 to 30). Suite 997 to 1083 checks; gate 171/171, checksum 2626 unchanged. Step-6 Grok re-challenge owed after the push (parent's job).
- L-G1 generator hardening DONE 2026-11-12 (G-038/G-039): Default_Ignorable literal completed to the official 4174 code points (U+00AD + U+180F added, self-check asserts count + membership), official UCD 15.0.0 checksums pinned with a documented bump procedure; regeneration byte-identical to the checked-in header; A-G1 accepted as residual. M-H1 CLOSED by Grok's independent UCD derivation. Suite 1083 to 1084 checks; gate 171/171, checksum 2626 unchanged. Step-6 Grok re-challenge owed after the push (parent's job).
- Phase C DONE 2026-11-12: save separation + migration. Ownership classified per record magic; M-4 enforced structurally by the ProfileStore commit watermark; roster storage wired (SharedPreferences "profiles"/"roster", Base64 RTPROFILE, JNI saveProfiles/restoreProfiles/beginProfileRestore/confirmProfilesCommitted, 65536 size guard); migration via propose/confirm API + journal/commit protocol with content-derived event ids and applied-log idempotency; no fabrication, no duplicate rewards; legacy saves load byte-identically until migration runs. Java migration driver + confirmation UI deferred to Phase F; per-character first-clear XP ledger NOT implemented (Boss-gated). New suite save_migration (565 checks); gate 172/172, checksum 2626 unchanged. Java/JNI wiring IMPLEMENTED_UNVERIFIED; Grok compile run owed. Step-6 Grok challenge owed after the push (parent's job).
- Join gating (Phases E/F) must enforce the B-M3 decision: registry-full (13th+) devices cannot join; the interim 4-player label-only hole is documented in DECISIONS.md, not separately patched.
- Phase F QUEUED: character-select UI (lobby/menu).
- Later phases QUEUED per spec section 22: core 12-player expansion (packet growth, camera/HUD scaling, dynamic difficulty 1-12), campaign/host logic (Phases C/H), acceptance matrix for every player count 1-12.
