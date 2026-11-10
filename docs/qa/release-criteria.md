# Quality Fortress: Release Criteria

A candidate build fails quality acceptance when it has:

- Unresolved P0 defects (save corruption causing data loss, reliable crash
  on ordinary startup, permanently blocked campaign, invalid memory access
  with serious impact, irrecoverable application state).
- Unacceptable P1 defects (major combat mechanic broken, repeatable
  progression exploit, stuck input, severe sustained performance failure,
  significant accessibility barrier).
- Reproducible save corruption.
- Major gameplay crashes, confirmed progression deadlocks, persistent input
  lockups.
- Significant unaddressed accessibility barriers.
- Reproducible severe performance regressions (see below).
- Invalid state transitions that corrupt the campaign.

## Conditional performance gate

Enforced only when a checkpoint has valid baseline data AND repeatable
device measurements. Flag reproducible P95 frame-time +10%, P99 +15%,
memory +10%, new loading stalls, new crashes/ANRs, sustained
thermal-related loss. If the device or metric is unavailable, the check is
UNVERIFIED, never passing.

## Test gates

- Every relevant commit: fast host unit tests, critical invariants, relevant
  integration tests, save validation, compile checks.
- Every feature merge: complete host regression, targeted interaction tests,
  sanitizer build where available, compatibility checks.
- Every device-candidate build: Android build, JNI validation, device smoke
  tests, representative performance checkpoints, controller checks,
  save/reload checks.
- Every major milestone: full compatibility suite, extended stress tests,
  accessibility audit, performance comparisons, human playtesting.

A one-line documentation edit does not require a 30-minute device soak.
Risk-based selection applies.

## Severity

- P0 Critical: save corruption with data loss, startup crash, blocked
  campaign, serious invalid memory access, irrecoverable state.
- P1 High: broken major mechanic, progression exploit, stuck input, severe
  sustained performance failure, significant accessibility barrier.
- P2 Medium: localized visual defect, inconsistent noncritical dialogue,
  moderate recoverable stutter, incorrect tooltip, minor save-recovery
  inconsistency.
- P3 Low: cosmetic alignment, small animation discrepancy, minor text issue.

Severity weighs reproducibility, scope, recoverability, and user impact.
Not every test failure is critical.

## Visual re-haul evidence (2026-11-10)

This section records evidence only. No threshold in this file was changed.

- Host evidence: 19 original-stream suites plus 4 backfill suites (b03 area_dialogue, b02 susano_cinematics, c02
market_interior, d06 area_dialogue_more), 748,163 new checks, including the render-cost extension (2844 to 3152).
Checkpoint 1 ran 9/9 targeted ctest PASS and checkpoint 2 ran 14/14 PASS on the integrated tree; the checkpoint 3
targeted regression was still running when the coordinator log was last read, and no full regression has happened yet. No
Android build of the integrated tree has happened yet (the checkpoint 2 attempt was blocked on tunnel approval). Expected
gate total after integration: 165 ctest suites (base 142 + 19 + 4). Corrected 2026-11-10 at checkpoint 3 by g05: an
earlier 166 figure counted c03 street_connectivity as new, but it was already on main 10db7c0f, byte-identical to the c03
copy, so it is part of the base 142. Suite inventory is in docs/qa/test-matrix.md.
- Device evidence: none. All 20 PERF checkpoints are IMPLEMENTED_UNVERIFIED (docs/qa/visual-rehaul-qa.md, lands at integration). The conditional performance gate above stays UNVERIFIED, never passing, until repeatable device measurements exist. Budgets are in docs/visual/render-budgets.md (lands at integration).
- Known open items that do not change thresholds: Market hall + polish merged at 4068 tris vs the 2500 planning target
(overrun accepted at checkpoint 3, decision D4); atmosphere shader patch unlanded pending stream 1 review, so the
atmosphere computation has no visual effect yet; cache slots 6/6 occupied with the facade swap decision open; canal lock
count 48 vs 49 still open; lake red execute ring weak on luminance alone (1.32 clear, 1.67 rain), distinguished by RGB
distance and the preceding amber telegraph.
- The re-haul is graphics only: no gameplay change, so no new P0/P1 gameplay defect class is introduced by it. Any visual defect it ships falls under the existing P2/P3 severity lines above.
