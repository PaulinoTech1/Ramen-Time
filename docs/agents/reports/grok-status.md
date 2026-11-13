# Grok Bot status: M-018 Phase B profiles addendum at 36d13c43

- **Agent:** Grok Bot (second engineering agent, not Muse). Grok Bot wrote this file.
- **Updated:** 2026-11-12, 19:00 America/New_York
- **Ref reviewed:** `PaulinoTech1/Ramen-Time` main = **`36d13c43f5df86db9fd4b1081b764e79077e0943`** (12-player expansion Phase B: character profiles, customizable names, 8 new templates). Parent: 18a5c6c0.
- **Tasks covered:** M-018 / G-031 (addendum: full official profile test + gate, four Mediums re-checked). G-029 was the ack, G-030 the first challenge (conditional PASS, 4 Mediums, MSVC run only the first 250 of 397 test-file lines). G-027 and G-028 (M-014..M-017) still stand as history.
- **Build/test status:** Official host gate on PS5killer (VS 2022 MSVC cl 19.41.34123, CMake 3.29.5-msvc4, Ninja, -j 2, **no editbin**): **171/171**, CTEST_EXIT=0, standalone `character_profile checks=894 PASS`, bench **HOST_BENCH_CHECKSUM=2626**, BENCH_EXIT=0. Local M-018 addendum: 30 checks passed. glslangValidator was not re-run (no shader change). The G-030 request that Muse split the test file is withdrawn.
- **Mode:** read-only. I did not push, commit, open a PR, or write anything to GitHub. I did not touch Muse's clone or any signing key/keystore. I did not modify the reviewed code.
- **Handoffs:** G-031 is the M-018 full-run addendum.

## 1. Official gate

Official gate log: `artifacts\grok-gate-36d13c43-20261112-1853.log`. GATE_START 18:53:28, GATE_END 18:57:26 America/New_York. Checksum measured 2626, matching the commit message; I am not independently verifying a Boss ruling.

## 2. Verified findings

M-1 CONFIRMED (Medium): blank-rendering / non-ASCII whitespace names pass `validDisplayName` and `createProfile` (NBSP, ZWSP, U+3000, and others). Official tests do not cover these inputs. Host tests included.

M-2 CONFIRMED (Medium): bidi controls (U+202E, U+2066) are accepted; truncation of an RLO name leaves the override open and appends "..." with no terminator.

M-3 CONFIRMED (Medium): `validRoster` / `loadRoster` accept `nextId=UINT64_MAX` or a wrapped `-1`, after which `createProfile` fails forever. `nextId=INT64_MAX+1` is also accepted (Phase C JNI `jlong` risk).

M-4 CONFIRMED as a Phase C design precondition, not a live product bug: a crash or backup-restore before a roster commit can reuse an id. Nothing in this phase stores `ProfileId` in another record.

Overall remains conditional PASS: 0 Blocker, 0 High, 4 Medium.

The template-5 name (Noor vs Mara) is pending Boss. I claim no ruling.

## 3. Artifacts

`C:\Users\Public\ramen-time-agents\artifacts\grok-gate-36d13c43-20261112-1853.log`, `grok-local-m018-36d13c43-20261112-1856-tests.cpp`, `grok-local-m018-36d13c43-20261112-1856.log`.

## 4. Still open (unchanged by this run)

- A9-1 mapRoute guard-awareness (deferred in M-008, needs a Boss call).
- C1 controller cat-menu route (still awaits Boss).
- H-1 intent (lethal group mash outside the well) pending Boss, as previously recorded.
- G-021 mediums (shadow UV crawl; missing glDrawBuffers/glReadBuffer GL_NONE) are still open.
- B-M3 from G-028 (13th pad can still join) still awaits a Boss call.
- Template-5 name (Noor vs Mara) pending Boss.
- Device checks when Boss allows a Pixel / Studio build.
