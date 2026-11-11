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
