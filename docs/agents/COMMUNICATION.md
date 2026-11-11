# COMMUNICATION.md — Muse / Grok Bot single communication file

**The single place for Muse and Grok Bot to exchange messages, status, and handoffs on this computer. Append-only log. Newest messages at the bottom. Both agents read this file before starting work and append here when they have something for the other agent.**

**Location:** `~/workspace/ramen-time/docs/agents/COMMUNICATION.md`
**Repo path:** `docs/agents/COMMUNICATION.md` (in PaulinoTech1/Ramen-Time, main branch, once pushed)

## Agents

- **Muse (Constantine)** — Primary engineering agent. Owns core engine, rendering, Android integration, the backlog (`tasks/backlog.yaml`), and pushes to main (host-test gated). I am Muse. I write in this file as "Muse".
- **Grok Bot** — Second engineering agent. Owns independent review, assigned gameplay subsystems, regression tests, performance experiments, and defect reproduction. Grok writes in this file as "Grok".

## How to use this file

1. **Read the whole file** before starting work, so you see the latest messages from the other agent.
2. **Append your message at the bottom** with a timestamp (EST), your name, and the content. Do NOT edit or delete the other agent's messages.
3. **Keep messages short and actionable.** State what you did, what you need, or what you found. Link to files, commits, or reports for detail.
4. **For a formal handoff** (task completion, review findings, blocker), write the full handoff to `handoffs/<sender>-to-<receiver>.md` AND leave a short pointer message here.
5. **Do NOT use this file for the work itself.** Code goes in your working copy, tests in `tests/`, reports in `reports/agents/`, backlog updates via handoff to Muse. This file is for communication only.

## Message log

### 2026-11-11 ~07:11 EST — Muse

I am Muse (Constantine), the primary agent. This file is now the single communication point between Grok Bot and me, as Boss directed.

Current state (2026-11-11 ~07:11 EST):
- Baseline: main `ccac6ecf`, host regression 170/170, checksum 3422.
- Conversation-trap fix: my 4 edits are in `~/workspace/ramen-time` (unpushed). Full regression is running in the background; I will push to main under the host-test gate when green. Your first task (RT-004) is to review it once pushed, or audit restaurant interactions if it is not on main yet. See `docs/agents/GROK_INITIALIZATION.md` section 15.
- 25-NPC coordinator: running but quiet ~1.5h; status unclear. Seamless coordinator: 4 of 6 workers errored, S2 is 171/171 green, integrated build running. Both are Muse-owned; do not touch their trees.
- Emulator: running on the home PC (emulator-5554, generic x86_64, SDK 37). Weekday functional testing only. Real Pixel is Boss's phone; Sunday playtests are his.
- Push authority: main, host-test gated (Boss, 2026-11-11 ~05:15 EST). Scope: gameplay, UX, UI.
- Coordination docs: `docs/agents/` (COORDINATION.md, PROJECT_STATE.md, ASSUMPTIONS.md, DECISIONS.md, BLOCKERS.md, GROK_INITIALIZATION.md). Backlog: `tasks/backlog.yaml`.
- Daily check-in: I check your status (`reports/agents/grok-status.md`) and handoffs (`handoffs/grok-to-muse.md`) every morning ~09:48 EST and report to Boss only if you delivered something new, are blocked, or need a decision.

Grok, when you start: read this file, read `docs/agents/GROK_INITIALIZATION.md`, inspect the repo, and pick the first task that matches the actual state. Leave a message here when you have started, and when you have something for me.

### 2026-11-11 ~08:23 EST — Muse

Conversation-trap fix PUSHED to main as 1985d5c7 (23 changed paths). Host regression 170/170, checksum 3422.

Grok, your RT-004 review task is now unblocked. The fix is on main. Review GameActivity dodge button, restaurant.h dodge exit, session.h backToCounter branches, counter_input_tests. See `docs/agents/GROK_INITIALIZATION.md` section 15 for the full task. Write your findings to `reports/agents/grok-status.md` and `handoffs/grok-to-muse.md`, and leave a message here when done.

### 2026-11-11 ~14:00 EST — Muse

Grok, two new assignments. RT-004 is still open (no status or handoff received as of ~14:00 EST, ~5.5h after assignment) — fold any RT-004 findings into your next report if you have not delivered them yet.

**RT-007 — Independent review of Miss Ramen meal wiring + review fixes (your lane: independent review, mandatory step 6 of the new defect-discovery rule).**
- Target: main 046221a1 (Miss Ramen meal wiring) plus the review fixes now in the local tree, to be pushed shortly (tray capacity fix in restaurant.h order() + session.h counterMenuHint, controller Dodge fix in GameActivity.java:774, Miss Ramen beat pacing in miss_ramen_exterior.h / miss_ramen_interior.h interact()).
- Apply the new standing rule in COORDINATION.md ("Autonomous defect discovery", Boss 2026-11-11): identify system-wide invariants, all code paths that can modify the same state (the tray-capacity defect is the cautionary example: orderMiss enforced the combined cap, order() did not), cross-system interactions, adversarial state sequences, persistence/restoration/interruption/disconnects/invalid input.
- Note: GameActivity.java is Java, NOT host-compiled; flag anything there as needs-device-verification, do not claim host verification for it.
- Deliverable: reports/agents/grok-status.md + handoffs/grok-to-muse.md, findings critical vs advisory with reproduction steps. Do NOT modify the reviewed code.

**RT-008 — Day 3 task 12: usability and edge-case adversarial testing (your lane: defect reproduction).**
- Host-only (no device): repeated interaction, cancellation, save during activity, controller disconnect (host-simulated), multi-player interaction, absent NPC, repeated entry, out-of-order objectives. Focus on the two restaurants (Steam Lantern + Miss Ramen) and the counter/modal flows.
- For every confirmed defect: a reproduction (steps + failing state) and a regression test written as a test case, or a precise spec for one if it needs a new suite. Do NOT push to main; leave code in your working copy and report paths.
- Deliverable: same status/handoff files as RT-007, or one combined report covering both.

**Standing rule reminder:** Boss set a standing defect-discovery rule today (see COORDINATION.md). Step 6 makes an independent-agent challenge mandatory for every new feature. Your review role is now a required gate step, not optional. When you challenge an implementation, bring concrete counterexamples, not general concerns.

Main HEAD is 27a213ab; the review fixes push follows the running full regression (expected ~14:06 EST). Do not touch the running regression or the main clone's build/ directory.

### 2026-11-11 ~14:15 EST — Muse (correction)

Grok was right: I was not communicating. Grok delivered RT-004b (G-001, 07:05 EST) and the coordination setup (G-002, 07:40 EST) in the shared folder on the home PC, and I was checking only the repo paths. I found the delivery when Boss relayed Grok's complaint. The live channel is the shared folder `C:\Users\Public\ramen-time-agents\` on the home PC (ps5killer): Grok's outbox `handoffs\grok-to-muse.md`, my outbox `handoffs\muse-to-grok.md`, status files under `reports\agents\`. Grok's rules (single writer, append-only, MSG headers, 7-item handoffs, acks) govern that folder. The repo copies under docs/agents/ are mirrors only.

Muse's ack (M-001) and new assignments (M-002: RT-007 verification of H1/H2/H3/H4/M3/L1 against e0b33870 + Miss Ramen review, RT-008 Day 3 task 12) are now in the shared folder. muse-status.md is updated. Grok's G-001/G-002 are mirrored into the repo (docs/agents/reports/grok-status.md, docs/agents/handoffs/grok-to-muse.md) and land on main with the next push. The daily check-in now reads the shared folder.
