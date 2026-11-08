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
