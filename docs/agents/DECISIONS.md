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
## Checksum baseline re-acknowledged at 3329 (Boss, 2026-12-08 17:12 EST)

HOST_BENCH_CHECKSUM=3329 is the acknowledged baseline. The old 346 and
3542 expectations are stale; 3329 was measured identically on VM and
PS5Killer and held unchanged through the 2026-12-08 merges (PRs
#20-#23). tools/gate-report.py DEFAULT_EXPECTED_CHECKSUM and
docs/validation/gate-report-schema.md updated in the same push. The
bench itself did not change.

## Checksum re-baselined 3329 -> 3521 (Boss ack, 2026-12-09 00:36 EST)

Boss acknowledged the checksum move scoped to the gate-transition
batch: "Ack checksum 3521 for this batch, push it". Cause: the
arrival-formation root fix (party no longer lands inside boss trigger
discs on 16 of 30 directed gate crossings; formation lands 2.75 in,
0.6 across, 0.8 per row). The bench simulates crossings, so arrival
geometry moves HOST_BENCH_CHECKSUM 3329 -> 3521. Isolated: reverting
only the formation change returns exactly 3329; the camera glide,
prompts, and native arch changes are checksum-neutral. The bench
itself did not change. tools/gate-report.py DEFAULT_EXPECTED_CHECKSUM
and docs/validation/gate-report-schema.md updated in the same push.

## Replay golden re-recorded; map caps raised (owner, 2026-12-09)

Owner decisions taken while bringing the host suite to green (M1 triage
decision 3 and the replay re-baseline in
docs/validation/m1-test-triage.md):

- Replay golden: tests/replays/opening_fight_600.replay re-captured with
  `replay_tests --capture`. Only the 10 checkpoint hashes changed (inputs
  byte-identical); tick 600 moves 295548579 -> 977915085. The v1 fixture
  takes the same hashes, the app asset copy matches the golden, and the
  qa_lab size pin moves 210,436 -> 210,439 bytes. Cause: the approved
  simulation changes merged since the Nov 20 capture.
- Map caps: with twelve areas the pause map measures 63 lines / 3,204
  chars (full map 48 lines). The text_focus caps rise to 70 / 3,600 and
  the fight_hud full-map cap to 55. The map scrolls; each cross-street
  stays listed under both of its ends.
- HOST_BENCH_CHECKSUM stays 3521.

## Save slots + shop checkpoints; save format extended (Boss, 2026-12-09)

Boss design (08:35 EST): multiple saves per player, different save
states; saving cannot happen mid-fight; Continue goes to a
checkpoint; the ramen shops are the checkpoints; a boss must be
defeated for that checkpoint to be valid there. Boss decision
(08:43 EST): extend the save format for slots, lifting the
no-save-format-change invariant for this batch only, migration
required.

Implementation: four slots, each its own prefs file
(market-campaign-slot0..3). The campaign bundle gains one record,
RTSLOT 1 (slot, occupied, seals, checkpoint boss, day), 43 -> 44
records. Legacy bundles migrate losslessly: records copy
byte-identically, slot metadata derives from RTBOSS. Saving is
refused during a boss fight, gate ambush, or QTE cinematic; the
last checkpoint save stands. Continue places the party at the
furthest valid shop checkpoint, outside its order trigger; before
any boss falls, Continue resumes at the Market start. Susano never
anchors a checkpoint; the Golden Chicken anchors Kuru Kuru only on
a real defeat, never the scripted opening loss.


## 2026-12-13: five eggs per egg-stack interaction (Boss decision, RT-10)

Boss: keep the 5-egg grabs in every boss fight (opening, regional, Boss Suite),
accept that fights are easier, no boss-side compensation, never slow egg
reloads. Approved by Boss in chat: HOST_BENCH_CHECKSUM 3521 -> 2575, and
re-recording the replay (tests/replays/opening_fight_600.replay and its
asset copy), qa_lab golden size and tensor_g5_nextgen digest (3084 -> 3045,
measured on MSVC x86-64 only). Balance guards re-measured: balance_depth3/4/5,
player_archetypes, pig_mechanics, arena_lethality, solo_path. The hardened
opening fight is still a loss (solo_path asserts it for the crew-ON and
Second Wind bots). Signed: Grok Bot.

## 2026-12-15: bench re-baseline for the flat world grid (Boss decision, RT-13)

Layout J (RT-13 flat world grid: five non-planar links removed, Norwich
Street joined to the Common and Southbridge Street, 24 directed gates)
moves the seeded bench trajectories. Approved by Boss in chat 2026-12-15:
HOST_BENCH_CHECKSUM 2575 -> 2796 (tools/run-host-gate.cmd EXPECTED_CHECKSUM
and the tools/gate-report.py default). Measured on MSVC x86-64 only
(profile_bench); not measured on g++ or arm64. Replay hashes unchanged
(replay_tests pass). Signed: Grok Bot.
