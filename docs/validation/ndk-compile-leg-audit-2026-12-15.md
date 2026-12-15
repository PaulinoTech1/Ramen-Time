# Missed Pixel compile failure audit, 2026-12-15

Boss decision 2026-12-15: audit the missed Pixel compile failure and
make an NDK compile leg required before landing.

## What happened

Main at `b92064ac` was host-green but did not compile for the Pixel.
`./gradlew :app:assembleDebug` failed under `-Werror`:
`gameplay/shop_interior_visit.h` had sixteen `break` statements
indented as if they belonged to the inner `for`, which clang reports
as `-Wmisleading-indentation`. PR #341 fixed the indentation and
recorded the hardware findings
(`docs/validation/hardware-topology-2026-12-15.md`).

## Where it came from

The `} break;` pattern count in `gameplay/shop_interior_visit.h` by
commit: 0 through Living Worcester PR4 (`fac21b2e`), 7 at Phase D1
(`ae56bfec`, PR #320), 16 at Phase D2 (`513e9025`, PR #321),
unchanged through `b92064ac`, 0 after the PR #341 fix (`05c8480b`).

## Why every host gate missed it

1. Host CMake enables no warning set: the non-Android branch of
   `CMakeLists.txt` adds only `/utf-8` under MSVC. No `-Wall`, no
   `-Wextra`, no `-Werror`, no `/W4`.
2. MSVC has no misleading-indentation warning, so the Windows host
   gate could not see it at any warning level it runs.
3. g++ does not flag this pattern even with `-Wall -Wextra -Werror`
   (verified on this VM: g++ exit 0, clang exit 1 with
   `-Werror,-Wmisleading-indentation` on the exact pattern). The VM
   host suites therefore could not see it either.
4. `app/src/main/cpp/native.cpp`, the TU that pulls the header into
   the Pixel build, only compiles in the `ANDROID` branch of
   `CMakeLists.txt`. Host tests that include the header compile it
   without warnings enabled.
5. The gate-report schema made the NDK log optional ("NDK iff native
   files changed"). A gameplay header batch did not trip that
   judgment, so absence was recorded, not failed.

Only clang with the native warning set
(`-Wall -Wextra -Werror`, `CMakeLists.txt` ramentime target and
`tools/build-native-direct.ps1`) sees this class of failure.

## The fix: required NDK compile leg

`tools/ndk-compile-leg.py`, fail-closed:

- Finds the pinned NDK r29 clang++ (`29.0.14206865`, same pin as
  `tools/build-native-direct.ps1`). Not found:
  `NDK_LEG_RESULT=UNAVAILABLE`, `NATIVE_CLANG_EXIT=127`, exit 2.
  Unavailable is a distinct failure, never a pass.
- Negative control: a scratch TU carrying the exact
  misleading-indentation pattern must be rejected
  (`NATIVE_PROBE_EXIT=1`); a compiler that accepts it makes the leg
  vacuous and fails.
- Syntax-compiles every `add_library(ramentime SHARED ...)` source
  (parsed from `CMakeLists.txt`, never hand-kept) with
  `--target=aarch64-linux-android29 -std=c++20 -Wall -Wextra -Werror
  -fsyntax-only`.
- `tools/run-host-gate.cmd` runs the leg; gate fails when the leg
  fails or is unavailable. Log: `gate-ndk.log`.
- `tools/gate-report.py` requires `--ndk-log`: absent, unavailable,
  or probe-less fails the report. `--allow-absent-ndk` records an
  explicit `ABSENT-WAIVED` waiver, never a pass.
- Selftests: `tools/ndk-compile-leg-selftest.py` (unavailable
  distinct, vacuous compiler fails, source failure named, real
  clang rejects the pattern) and `tools/gate-report-selftest.py`
  cases 12-13.

This leg is the smallest reliable compile check. It does not replace
the full native link (`tools/build-native-direct.ps1`), the Java
gate, or device proof on the Pixel.
