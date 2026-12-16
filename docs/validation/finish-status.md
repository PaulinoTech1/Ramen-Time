# Finish status (plan: docs/superpowers/plans/2026-12-16-finished-product.md)

Last updated: 2026-12-16 by Claude (Haiku 5.5)
Next task: 0.2 Host gate baseline
Blocked on: owner decisions DEC-1 to DEC-9 (answer: PENDING). Owner hardware for HW-0 onward.

| Task | State | Branch / PR | Evidence | Date |
|---|---|---|---|---|
| 0.1 | IN_PROGRESS | finish/0.1-status | - | 2026-12-16 |
| 0.2 | TODO | finish/0.2-baseline | - | - |
| 0.3 | TODO | finish/0.3-build-rc | - | - |
| 0.4 | TODO | finish/0.4-doc-gate-numbers | - | - |
| 0.5 | TODO | finish/0.5-virtual-gamepad | - | - |
| 1.1 | TODO | finish/1.1-defect-audit | - | - |
| 1.2 | TODO | finish/1.2-<id>-<slug> | - | - |
| 1.3 | TODO | finish/1.3-<id>-<slug> | - | - |
| 1.4 | TODO | - | - | - |
| 2.1 | TODO | - | - | - |
| 2.2 | TODO | finish/2.2-checkpoint-package | - | - |
| 3.1 | TODO | (HW-0, Thu Dec 17) | - | - |
| 3.2 | TODO | (HW-1, Fri Dec 18) | - | - |
| 3.3 | TODO | (HW-2, Tue Dec 22) | - | - |
| 3.4 | TODO | (HW-3, Sat Dec 26) | - | - |
| 4.1 | TODO | finish/4.1-<OP-id>-notes | - | - |
| 4.2 | TODO | - | - | - |
| 5.1 | TODO | (HW-4, Mon Dec 28) | - | - |
| 5.2 | TODO | (OP-4) | - | - |
| 6.1 | TODO | finish/6.1-release-docs | - | - |
| 6.2 | TODO | (in 6.1 PR) | - | - |
| 6.3 | TODO | (SHIP, Wed Dec 30) | - | - |
| 6.4 | TODO | - | - | - |

## Owner decisions (plan section 2)

| ID | Answer |
|---|---|
| DEC-1 | PENDING |
| DEC-2 | PENDING |
| DEC-3 | PENDING |
| DEC-4 | PENDING |
| DEC-5 | PENDING |
| DEC-6 | PENDING |
| DEC-7 | PENDING |
| DEC-8 | PENDING |
| DEC-9 | PENDING |

Owner question (not yet asked in chat): "Please answer decisions DEC-1 to DEC-9 in section 2 of the plan, or say 'use the defaults'."

## Defect ledger

Certification defects D1–D11 come from `docs/validation/hardware-certification-58eddb6.md`. D12–D15 come from the Dec 15 reports. The Task 1.1 table's "DEC-1..DEC-9" rows are these D1–D9 (see ruling in the workspace ledger).

| ID | Sev | Source | State | Fix PR | Device-verified |
|---|---|---|---|---|---|
| D1 | P3 | Cert 58eddb6: drawer close loses focus | TODO | - | NOT_RUN |
| D2 | P2 | Cert: title not full-screen on 1080p | TODO | - | NOT_RUN(needs HDMI, HW-2) |
| D3 | P2 | Cert: misleading New game warning | TODO | - | NOT_RUN |
| D4 | P2 | Cert: target-hit callout never shown | TODO | - | NOT_RUN |
| D5 | P3 | Cert: rim accent tint overwritten | TODO | - | NOT_RUN |
| D6 | P3 | Cert: combat card rim grey | TODO | - | NOT_RUN |
| D7 | P1 | Cert: boss-fight HUD takes over screen (fixed e256d95) | TODO | - | NOT_RUN(HW-0) |
| D8 | P2 | Cert: D-pad does not switch counter tabs | TODO | - | NOT_RUN |
| D9 | P2 | Cert: GC during play (DEC-6 bar) | TODO | - | NOT_RUN(HW-1, HW-2) |
| D10 | P3 | Cert: ghost HUD backdrop | TODO | - | NOT_RUN(HW-2) |
| D11 | P3 | Cert: double focus marker in Settings | TODO | - | NOT_RUN |
| D12 | P2 | Boss Suite touch bar covers Start fight (Dec 15 perf) | TODO | - | NOT_RUN |
| D13 | P2 | run-virtual-gamepad.cmd compile failure (Dec 15) | TODO | - | NOT_RUN |
| D14 | P3 | Old install map showed Main Street (Dec 15) | TODO | - | NOT_RUN(HW-0) |
| D15 | P1 | South walk from Market does not reach Lake (Dec 15) | TODO | - | NOT_RUN(HW-0) |
