# DECISIONS.md — Muse / Grok Bot, Ramen Time

Standing decisions. Record the decision, who made it, when, and the reasoning. Do not contradict these without Boss's word or new evidence recorded here.

## Push authority: main, host-test gated (Boss, 2026-11-11 ~05:15 EST)

Push to `main` when the full host regression is green (190/190, checksum 2629; re-baselined from 2626 on 2026-11-13, Boss-approved 18:12 EST). Muse only; Grok does NOT push. No dev branch; no Sunday merge step.

## Scope: gameplay, user experience, user interface (Boss, 2026-11-11 ~04:43 EST)

Muse is clear to keep working on gameplay, UX, and UI. Grok's assigned work stays within this scope unless Boss says otherwise.

## Weekday testing: emulator; Sunday: real Pixel (Boss, 2026-11-11 ~05:04 EST)

Weekday functional testing on the Android Studio emulator. Boss does longer playtests on his real Pixel on Sundays. Emulator is functional-only; never report emulator results as physical performance.

## Build parallelism: -j 2 for targeted builds (verified 2026-11-11)

Parallel cmake builds of session.h-heavy targets OOM-kill the compiler on this VM (6 GB shared memory). Use `-j 2` or lower for targeted builds. Full regression uses `bash tools/build-and-test.sh`.

## Atmosphere shader patch: REFUSED, do not retry (safety policy, 2026-11-10)

`docs/atmosphere-shader-unlanded.patch` would wire `gameplay/atmosphere.h` outputs into the shaders. A safety policy refused landing it on 2026-11-10 when delegated to a worker. Do not retry, rephrase, or route around it. The atmosphere computation still runs in host tests with no visual effect.

## C9-1 safe return: retreat to the Market (Boss, 2026-11-12 ~10:02 EST)

Boss chose "Add a safe return from Canal and Common" over accepting the no-retreat pockets (Grok RT-009 C9-1). Mechanism: Collect (Square) while exploring outside the Market returns the party to the Worcester Public Market. Every guard, trigger, and gate stays intact; the retreat is an escape valve, not a guard change. It grants no tasting, no Solo Bowl day, no seals, and no XP; it never opens the counter; it adds no save record (the arrival is ordinary RTWORLD state). Availability: exploring, outside the Market, no fight, no modal, not in an interior. Unguarding gates or moving triggers was NOT authorized. The progression-safety write-up in `docs/automation/muse-week/boss-gate-guards-2026-11-11.md` was corrected to state the pocket plus the retreat. C9-2 (MSVC host-gate stack overflow) was fixed test-side by heap-allocating the session_integration Sessions; A9-5 (bossMapArea GoldenChicken case) and the A9-3 overlap comment were fixed in the same push. A9-4 was investigated and found to be no defect (the table is in ascending BossId order). A9-1 (mapRoute guard-awareness) is deferred, needs its own decision.

## Per-character first-clear XP ledger: GATED (Boss's save-format decision pending)

Do NOT implement unilaterally. Opening-vs-rematch XP identity is also Boss's call.

## Canon rules (Boss; do NOT change without his word)

- Geno's full title on every mention: "Tenka Manmen no Hasha · Ajitama Musō no Shinsen". Anyone who claims to be the best gets corrected except Geno.
- NO CARS canon. Scooters at 2.0x walking.
- Fixed oblique viewpoint (CameraFrame tilt .8/.55, no view matrix).
- Ajitama rule: ordering four ajitama on a single bowl can provoke a chicken attack.
- Save records include RTQUEST, RTBOSS 1, RTDOMAIN 1, RTWORLD 6, RTCLOCK 1, RTNPC 2, RTPROGRESS 3, RTNPCMEM 1, RTMEAL 3, RTARENA 5, RTTECHNO 1, RTCOOK 1, RTCUST 1, RTBROTH 2, RTOPEN 3, RTMISSRAMEN 1, RTMISSIN 1, RTBETTYS 1, RTBETTIN 1, RTSBNPC 1, RTHISTEGG 1; NO RTSUSANO record. Do not add save records without Boss's word.
- 14 regional seals + Golden Chicken + 3 pig bosses + 5-stage Susano.

## Open questions for Boss (do NOT decide unilaterally)

- Medicinal Bowl (quest 9): quest 9 `medicinal_bowl` is already authored as data in `gameplay/story_quests.h`. Does the medical-story exclusion stand, or is quest 9 a narrow already-authored exception?
- Canal locks fact conflict: repo registry + in-game marker say 49; the visual guide PDF says NPS reports 48.
- World.md first slice route: RTNPC v3 migration (roster) vs walk-up chat speakers. Boss picked Della, Ilya, Anselm; route unanswered.

## 7-day autonomous directive (Boss, 2026-11-11 ~06:02 EST)

Gameplay coherence first, performance second, visual experimentation third. RamenSR is research, not a dependency. Work ledger at `docs/automation/muse-week/`. Muse is the primary engineering agent; Grok Bot is the second agent under this coordination protocol.

## Billing rule (Boss, top priority, 2026-10-27)

NEVER make any change with billing implications. No plan changes, add-ons, paid tiers, trials, or commitments without Boss's explicit in-the-moment word. This outranks all other goals.

## Outreach rule (Boss, 2026-11-01)

Never reach out on Boss's behalf, ever. Drafts only.

## Events rule (Boss, 2026-11-02)

Stop looking for events without Boss's fresh word.

## Geno guidance re-fire: defect, guard fixed (Boss, 2026-11-12 ~13:10 EST)

Leaving the counter after a defeat re-fired Geno's full guidance scene on every Leave: the top-of-step guard (session.h:1707) called openingDefeatGuidance() unconditionally. Boss ruled it a defect. The guard now always re-enters exploration but fires the guidance only while owed (!progress.genoGreeted), matching the exploring-branch guard. The defeat-transition call still fires on each loss (designed, pinned by geno_tests). No save-format change: genoGreeted already persists in RTPROGRESS 3. Step-6 Grok challenge of the fix is owed via the parent.

## MathAdv Phase 6 research verdicts: hypotheses only, nothing adopted (probe suite, 2026-11-15)

Operation Mathematical Advantage Phase 6 investigated six hypotheses as hypotheses only, grounded in the current source and the live builders (110 models, 302,004 vertices). Report: `docs/validation/mathadv-phase6-research.md`. Probes: `gameplay/experiments/mathadv_phase6_probes.h` + `tests/mathadv_phase6_tests.cpp` (4,990 checks, isolated experiments, no pipeline wiring). NO hypothesis is adopted; no production, shader, save-format, JNI, or fallback-path change was made. Verdicts: (A) dual quaternions UNPROMISING: proven equivalent to affine within 1e-6 at 4.5x the multiplies, and the blend use case does not exist. (B) vertex quantization PROMISING but NEEDS DEVICE EVIDENCE: 60 to 24 bytes at sub-0.012 px error, oct-16 normals band-exact, tag decode exact; payoff depends on unmeasured device upload/fetch pressure. (C) hierarchical visibility UNPROMISING: zero incremental rejection on gameplay frames, worst frame 2 cached neighbor draws (11,088 verts); 4 flat bounds tests capture the entire win. (D) SH UNPROMISING (fit max error 0.21, Gibbs overshoot, cannot represent positional lantern pools); probe interpolation and baked lighting NEED DEVICE EVIDENCE. (E) analytic/SDF representations UNPROMISING at current counts (140 fragments per vertex saved; rain/grout/pools already analytic). (F) SPLIT: static-depth caching and baked lighting need device evidence; impostors, animation tabulation, and material LUTs unpromising; LOD simplification stays Phase 2's job. Ranked next experiments after device evidence lands: (1) device evidence itself (GpuClock + presented frame time, scenarios B/E, Boss's hand); (2) B, resident-slot quantization; (3) F, static-depth caching; (4) D, probe interpolation on one area. No experiment is authorized by the report alone; each needs its own directive.
