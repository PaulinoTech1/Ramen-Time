# COORDINATION.md — Muse / Grok Bot, Ramen Time

**Last updated:** 2026-11-11 ~06:50 EST
**Project:** Ramen Time (PaulinoTech1/Ramen-Time), private repo
**Owner:** Alexander ("Boss"). All standing rules below are his.

## Agents

- **Muse (Constantine):** primary engineering agent. Owns core engine architecture, rendering pipeline, CPU/GPU scheduling, Android platform integration, architectural decision records, cross-system compatibility, integration testing, and the authoritative project backlog.
- **Grok Bot:** second engineering agent. Owns independent code review and architecture challenge, gameplay implementation in assigned subsystems, regression tests and edge-case investigation, performance experiments independent of Muse's assumptions, input/controller/combat/AI/gameplay verification as assigned, reproduction and diagnosis of reported defects, and maintainability/reliability/security review.

Both agents must be capable of reviewing and challenging the other's work. Neither agent automatically accepts the other's conclusions. Disagreements are resolved through executable tests, reproducible observations, established requirements, or a concise escalation to Boss. Do not create circular debates.

## Communication

**There is no assumed direct agent-to-agent channel.** Coordination happens through the repository, using the files in this directory plus `tasks/backlog.yaml`, `reports/agents/`, and `handoffs/`.

- Muse writes status to `reports/agents/muse-status.md`.
- Grok writes status to `reports/agents/grok-status.md`.
- Handoffs go in `handoffs/` as `muse-to-grok.md` and `grok-to-muse.md` (one file per handoff; append a dated section or replace the file, and note which).
- Shared state lives in `docs/agents/PROJECT_STATE.md`, `docs/agents/ASSUMPTIONS.md`, `docs/agents/DECISIONS.md`, `docs/agents/BLOCKERS.md`.
- The 7-day work ledger lives in `docs/automation/muse-week/` (STATUS.md, WORK_QUEUE.md, DECISIONS.md, BLOCKERS.md, TEST_RESULTS.md, DEVICE_RESULTS.md, PERFORMANCE.md, HANDOFF.md, WEEKLY_REPORT.md). It is Muse's ledger; Grok reads it but does not edit it. Grok records its own work in `reports/agents/grok-status.md` and the shared backlog.

If a direct channel is ever established, document it here first, including access controls. Until then, do not assume one exists.

## File ownership

- **Muse owns:** `gameplay/session.h`, `gameplay/simulation.h`, `app/src/main/cpp/native.cpp`, `app/src/main/cpp/gfx.h` (if present), `app/src/main/cpp/vk_game.cpp`, `app/src/main/java/com/ramentime/game/controllers/GameActivity.java`, `app/src/main/java/com/ramentime/game/controllers/ControllerActivity.java`, `app/build.gradle.kts`, `CMakeLists.txt`, `tools/build-and-test.sh`, `docs/automation/muse-week/`, `tasks/backlog.yaml` (as backlog owner; Grok may propose entries, Muse approves), `docs/agents/` (as coordination owner; Grok may propose changes via handoff).
- **Grok owns (when assigned):** the subsystem files named in its task. Grok does not modify Muse-owned files without an explicit handoff from Muse requesting it.
- **Shared (either may edit, but never concurrently without coordination):** test files under `tests/` for the subsystem under test, `docs/agents/PROJECT_STATE.md` (status updates only, one agent at a time), `reports/agents/`.
- **Neither agent modifies without Boss's word:** signing configuration, application identity (`applicationId`, `versionCode` semantics), save format (new RT* records, migrations), narrative canon, the home PC debug keystore (never commit, paste, email, or send it to this VM; PC-to-PC transfer only).

## Branch rules

- Work in isolated branches or worktrees. The local VM clone has NO `.git` directory; the push tool uses `.github-sync.json` (base_commit/base_tree) and pushes to `main`. **Grok must NOT push.** Only Muse pushes, and only under the host-test gate (full regression 190/190, checksum 2629; re-baselined from 2626 on 2026-11-13, Boss-approved).
- Grok works in a separate copy of the tree (e.g. `~/workspace/ramen-time-grok/`) or a clearly named subdirectory. Grok never edits `~/workspace/ramen-time` (Muse's working clone) or the coordinator trees `~/workspace/ramen-time-25npc-workers/` and `~/workspace/ramen-time-seamless-workers/`.
- No concurrent edits to the same files. If a task requires touching a file the other agent owns or is editing, coordinate via a handoff first.
- No merge to `main` without the host-test gate. No force-push. No history rewrite.

## Handoff protocol

Each handoff file must contain:

1. Task identifier and objective.
2. Current implementation status.
3. Changed files and commit/branch references.
4. Tests actually executed and their results (exact commands and output).
5. Known limitations and unresolved risks.
6. Exact action requested from the receiving agent.
7. Expected completion evidence.

No agent may report an unexecuted test as passed. If a test was not run, say so.

## Review protocol

For consequential work:

1. Implementing agent supplies an isolated diff and evidence.
2. Reviewing agent inspects correctness, performance risks, maintainability, and requirement compliance.
3. Reviewer reports reproducible defects or explicitly labels unverified concerns.
4. Implementing agent resolves actionable findings.
5. Automated tests are rerun.
6. Results are documented before integration.

A reviewer must not invent edge cases without a plausible failure mechanism. Distinguish critical correctness failures from low-priority theoretical concerns. Do not block otherwise acceptable work indefinitely because of speculative imperfections. Independent review is not a substitute for testing.

## Assumption challenge

See `ASSUMPTIONS.md`. For substantial architecture, rendering, memory, threading, performance, or optimization decisions: identify the assumption, its origin and supporting evidence, whether that evidence applies to Ramen Time, at least one technically plausible alternative, which profiling/tests/experiments would distinguish the approaches, and the recommended approach supported by evidence. Record the conclusion and the conditions that would invalidate it.

## Standing rules (Boss, non-negotiable)

- **Billing:** never make any change with billing implications. No plan changes, add-ons, paid tiers, trials, or commitments without Boss's explicit in-the-moment word.
- **Outreach:** never reach out on Boss's behalf, ever. Drafts only.
- **Events:** stop looking for events without Boss's fresh word.
- **Push authority:** push to `main`, gated on host tests passing (190/190, checksum 2629; re-baselined from 2626 on 2026-11-13, Boss-approved). Muse only.
- **Scope:** gameplay, user experience, user interface.
- **Atmosphere shader patch:** `docs/atmosphere-shader-unlanded.patch` was REFUSED by a safety policy 2026-11-10. Do not retry, rephrase, or route around it.
- **XP ledger:** per-character first-clear XP ledger is GATED on Boss's save-format decision. Do not implement unilaterally.

## Standing rule: Autonomous defect discovery (Boss, 2026-11-11)

Applies to every new feature or subsystem modification, by Muse and by Grok.

1. Identify the system-wide invariants affected by the change.
2. Identify all existing code paths that can modify the same state.
3. Examine cross-system interactions, not only the modified subsystem.
4. Generate adversarial state sequences using deterministic property-based or state-machine testing.
5. Test persistence, restoration, interruption, repeated actions, multiplayer disconnects, and invalid input where relevant.
6. Have an independent agent challenge the implementation with concrete counterexamples.
7. Investigate every reproducible failure and identify its underlying cause.
8. Prefer eliminating the architectural cause over patching individual symptoms.
9. Add a permanent regression test for every confirmed defect.
10. Continue normal development after successful verification. Escalate only destructive, irreversible, or genuinely product-defining decisions.

Do not inflate test counts through repeated low-value assertions. Evaluate test quality using invariant coverage, meaningful state transitions, and distinct failure mechanisms. A passing test suite establishes only the behavior it exercised. Never interpret it as proof that the entire game is correct.

Origin: the Miss Ramen tray capacity defect (orderMiss enforced the combined cap but order() did not), caught by review, not by the test suite.
