# DECISIONS.md — Operation Seven-Day Autonomous Development

Autonomous technical decisions. Record the decision, the reasoning, and the date.

## 2026-11-11

- **Push authority: main, host-test gated.** Boss decided ~05:15 EST. Push to main when the full host regression is green (170/170, checksum 3422). No dev branch; no Sunday merge step.
- **Scope: gameplay, user experience, user interface.** Boss ~04:43 EST. Clear to keep working in these areas.
- **Weekday testing: Android Studio emulator (Pixel 10 Pro XL profile).** Boss directed ~05:04 EST. Sunday playtests on Boss's real Pixel. Emulator is currently blocked (see BLOCKERS.md); Boss has not picked a host option yet.
- **Conversation-trap fix approach (Workstream 1):** Touch dodge button in GameActivity + dodge exit in Restaurant::step (min 20 ticks) + backToCounter closes cooking/builder/festival/challenge. All modals close on Input.dodge. No changes to save format.
- **25-NPC and seamless world run as parallel coordinators** (spawned 2026-11-11 ~02:50 and ~03:24 EST). They work in separate copies under `~/workspace/ramen-time-25npc-workers/` and `~/workspace/ramen-time-seamless-workers/`, integrate into `.../integrated`, no push. Merge into main only after full regression and Boss's word for the push step (push itself is now authorized by the host-test gate, but the merge of three trees needs care).
- **Build parallelism: `-j 2` for targeted builds.** Parallel cmake builds of session.h-heavy targets OOM-kill the compiler on this VM (6 GB shared memory). Use `-j 2` or lower for targeted builds.
