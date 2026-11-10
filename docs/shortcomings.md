# Shortcomings: what the Pixel verification of ab808e91 exposed

Purpose: a record for future delegation. When more work is handed out, the
agent doing it should read this first. It lists what the host (this VM)
cannot verify, what broke on the Pixel compile, and what process gaps let
those breaks through. Boss's authoritative repair record is
`docs/fixes.md` (local on his Windows PC, not yet on GitHub). This document
records what his report established; where the exact detail lives only in
`fixes.md`, that is stated instead of guessed.

## The headline

Commit ab808e91 (MAKE WORCESTER PLAYABLE Phase 3, 15 paths, host
regression 115/115 green) did not build for Android as written. Boss
repaired it locally on the Windows PC and verified it on the Pixel: 119
native suites, Java checks, ARM64 compilation, 181 native bindings. The
repairs are local only and have not been pushed back to GitHub. My working
tree holds uncommitted Phase 4 on top of ab808e91, so the two trees have
diverged until his fixes land.

## 1. No Android or Java verification on the host (the biggest gap)

This VM has no JDK, no Android SDK, no NDK, no adb. The host loop (g++,
ctest) verifies C++ only. Every Java and JNI change ships as
IMPLEMENTED_UNVERIFIED and the first real compile is Boss's Pixel build.

Consequence, observed: my Phase 3 GameActivity.java edits contained
malformed customer/cooking save-variable names that produced 10 compiler
errors, and cooking state was written twice into the saved-state bundle.
The exact names: `restoredWorldrestoredCustomer` in the declaration (base
line 41) and `restoredWorldrestoredCooking` in the cleanup nulling (base
line 786); the duplicate write was `out.putByteArray("cooking",
captureCooking());` at base line 1062. All three were repaired in PR #2
(merged 2026-11-09 as 60cacf9a). None of that was visible here. The host
regression was green while the Android build was broken.

For delegation: any task that touches `GameActivity.java`, `native.cpp`,
or the JNI save/restore wiring must be treated as unverified until Boss
compiles it. Do not describe such work as verified. Do not push a Java or
JNI change as "done" on host results alone.

## 2. Byte-level Java edits are error-prone

GameActivity.java has mixed line endings (1010 CRLF lines, 38 LF-only
lines of 1048 total). The editor cannot match LF old text against it, so
the Phase 3 edits were made with Python byte-level scripts. That process
produced the malformed variable names in shortcoming 1. There is no local
Java syntax check of any kind, not even a parser, between the edit and the
push.

For delegation: prefer the smallest possible Java diff, verify every
identifier against the surrounding declarations by reading the file (not
from memory), and flag the change as needing Boss's compile. If a Java
syntax checker ever becomes available on the host, run it before any push.

## 3. A save record is not an autosave

Wiring a save record (RTCOOK, RTCUST) is not the same as notifying
Android's autosave mechanism. XP awards, repeat cooking results, and
customer-service changes did not consistently trigger autosave, so durable
changes could be lost even though the records themselves were correct.
Boss connected those changes to the existing save trigger.

For delegation: when a change makes durable state, check two things, not
one: the record is written correctly, and the change notifies the save
trigger. A record that is correct but never flushed is a silent loss.

## 4. Hardcoded counts and masks drift when the world grows

The default world-map discovery mask covered nine areas. The tenth area
(Quinsigamond Lake) was added and the mask was not updated, so the lake
was excluded from discovery. Boss derived the mask from the actual area
count while preserving the discovery restrictions.

The same drift pattern exists elsewhere: ingredient counts asserted in
tests (27, then 28), the broth count (5, then 6), the RTCOOK mask width
(5 bits, then 6), and the ctest suite list (114 vs 115 when the customer
suite was not picked up by a stale CTestTestfile). Each of these had to be
updated by hand when the catalog grew.

For delegation: when adding an area, an ingredient, a broth, or a suite,
search for every hardcoded count, mask, and list that names the old total
and update all of them. Prefer deriving a value from the actual count
over writing a new literal.

## 5. Save-format evolution needs a migration and a stable sentinel

An older "no area" value became the lake's area ID when the area was
added, so a Broth Walkers record written under the old meaning was
rejected under the new one. Boss added a legacy migration and a stable
sentinel in the newer save format.

For delegation: a value that means "none" must never be an ID that a
future entry can take. When a save format gains a new value, add a
migration for records written under the old meaning and keep the sentinel
stable. Treat any save rejection of an old record as a defect, not as
expected behavior.

## 6. Strict-warning parity: the host build is more lenient than Windows

The strict Windows build caught issues the host g++ build did not:
Truffle Tyrant parameters shadowing class fields, unused variables and
functions in several tests, and a Windows-incompatible environment
lookup. Boss corrected these while retaining strict compiler warnings.

For delegation: a clean host build is not evidence the Windows build is
clean. Do not claim a change is warning-free unless the strict build has
run. When writing tests, remove unused variables and functions instead of
leaving them, and never use a platform-specific lookup without checking
the Windows path.

## 7. No shared integration point: the two trees diverge

Boss's Windows tree carries local changes that are not on GitHub, and my
tree carries uncommitted Phase 4 on top of ab808e91. Combining the two
exposed integration problems that neither tree showed alone: duplicate
ground-impact vibration handling, mismatched HUD text-sizing calls,
native cleanup calls placed outside their methods during conflict
resolution, batched graphics needing a flush before attack rings reused
the same graphics buffer, and combat test fixtures that expected damage
values from before the intended difficulty changes (corrected while
retaining dodge, revival, and QTE-protection checks).

For delegation: do not push from this tree while Boss's fixes are local
only. The next push must be built on the corrected base, not on
ab808e91. Until the fixes land on GitHub, treat ab808e91 as a known-broken
base for Android, even though the host regression is green.

## 8. Threading at the JNI boundary cannot be host-tested

Pixel testing caught a crash the host could never see: the display-scale
hook updated the HUD from the graphics thread. Moving that update onto
Android's UI thread fixed it, and Continue restored the paused scene.

For delegation: any change that touches the HUD, the display scale, or a
callback from the graphics thread must be reviewed for which thread it
runs on. The host has no UI thread and no graphics thread, so this class
of defect is invisible here by construction.

## 9. Workstation tooling is fragile

Two failures during this work were tooling problems, not game defects:
a proxy failure and a stalled CMake probe. Source retrieval and testing
used documented alternatives. Separately, the push tool walks the whole
working tree and does not respect .gitignore, so build/ must be parked
outside the repo before pushing (a stall of 18 minutes was caused by
72 MB of build artifacts being uploaded as blobs). And two concurrent
builds on the same build directory corrupted each other, producing a
spurious 112/114 result (restaurant and culinary failing) that a later
clean run showed as 114/114 green.

For delegation: never run two builds against the same build directory at
once. Park build/ outside the repo before any push. If a build or a probe
stalls with near-zero CPU, check the tooling (proxy, build directory
contents) before suspecting the game code.

## 10. Standing known issue: the per-character XP ledger (P1, gated)

Late-joining players can receive repeat-clear XP on their personal first
boss clear. This is the known P1 finding from the Quality Fortress work.
It is gated on Boss's save-format decision and must not be implemented
unilaterally. It is listed here so a future agent does not "fix" it
without that decision.

## What this document does not contain

The exact corrected fixtures live in `docs/fixes.md`, which arrived on
GitHub with PR #2 (merged 2026-11-09 as 60cacf9a). The malformed names
and the duplicate write are now named in shortcoming 1 above. If a
future task needs the fixture details, read `fixes.md` first.

## Delegation checklist (read before starting work)

- Touching Java or JNI? It is unverified until Boss compiles it. Say so.
- Adding an area, ingredient, broth, or suite? Search for every
  hardcoded count, mask, and list naming the old total.
- Making durable state? Check the record AND the autosave notification.
- Changing a save format? Add a migration and keep the sentinel stable.
- Writing tests? Remove unused variables and functions; check the
  Windows path for any platform-specific call.
- Pushing? Park build/ outside the repo, verify the remote HEAD, run a
  single clean build (never two at once), and confirm the test list
  counts the new suite (re-run `cmake -S . -B build` if it does not).
- Boss's local fixes not yet on GitHub? Do not push from this tree.
