# Testing Ramen Time on another PC

Everything below runs from a fresh clone; nothing depends on the main
development PC. Host tests need only Visual Studio. Android Studio and the
phone are optional extras.

## 1. Install (once)

- **Git for Windows**: https://git-scm.com/download/win
- **Visual Studio 2022 or newer**: the free Community edition, or "Build
  Tools for Visual Studio". In the installer tick the
  **Desktop development with C++** workload. Its default components include
  MSVC, the Windows SDK and "C++ CMake tools for Windows" (CMake + Ninja),
  which is all the host tests need. Any install folder or edition works;
  `tests\vsdev.cmd` finds it with vswhere.

Optional, for the phone side only:

- **Android Studio** (bundles the JBR Java runtime), SDK platform 37 and
  NDK `29.0.14206865` (SDK Manager > SDK Tools > NDK, "Show package details").

## 2. Get the code

```powershell
git clone https://github.com/PaulinoTech1/Ramen-Time.git
cd Ramen-Time
```

Work that is not merged yet lives on its PR branch. Check it out to test it,
for example `git checkout world-traversal-2026-12-11` (PR #273, which also
contains PR #272). After the PRs are merged, `main` has everything.

Git's `core.autocrlf` setting does not matter: `.gitattributes` keeps the
`.cmd` runners CRLF and the byte-compared golden files exact either way.

## 3. Run the host test gate

From PowerShell or a Command Prompt, in the repo folder:

```powershell
tools\run-host-gate.cmd
```

From Git Bash: `cmd //c 'tools\run-host-gate.cmd'`.

It configures `host-build\` on the first run, builds every test program,
runs every ctest suite in parallel, then builds and runs the profile bench.
A good run ends with:

```
100% tests passed, 0 tests failed out of 553
[gate] HOST_BENCH_CHECKSUM=2796 ok
[gate] RESULT: PASS
```

A good run also prints NDK_LEG_RESULT=PASS in gate-ndk.log.

The exit code is 0 only on PASS. The suite count grows as tests are added;
what matters is `0 tests failed`. The checksum must stay 2796 (re-baselined by the owner 2026-12-15, see docs/agents/DECISIONS.md): a change
there means game behaviour changed.

The first build compiles about 500 test programs and takes several minutes
(about 12 minutes on a 24-thread PC). Later runs rebuild only what changed.

Useful variants:

| Command | What it does |
|---|---|
| `tools\run-host-gate.cmd -R world_map` | only suites whose name matches the regex (arguments go to ctest; bench skipped) |
| `tools\run-host-gate.cmd -R "world\|r1_"` | several patterns |
| `tests\run-world-map.cmd` | one suite's stand-alone runner (run from the repo root) |
| `set RAMEN_HOST_BUILD_DIR=host-build-b` | use another build folder |

Logs are in the build folder: `gate-configure.log`, `gate-build.log`,
`gate-ctest.log` (full output of failing suites) and `gate-bench.log`.

## 4. Phone-side checks

- The required NDK compile leg runs inside `tools\run-host-gate.cmd`
  (Boss decision 2026-12-15): every `ramentime` source syntax-compiled
  with the pinned NDK r29 clang++ `-Wall -Wextra -Werror`. It needs
  the NDK above and Python on PATH; unavailable NDK fails the gate
  distinctly (`NDK_LEG_RESULT=UNAVAILABLE` in `gate-ndk.log`), never
  silently. Standalone: `python3 tools/ndk-compile-leg.py`.
- Full native ARM64 compile/link with the phone's exact flags
  (`-Werror`), needs the NDK above:
  `powershell -ExecutionPolicy Bypass -File tools\build-native-direct.ps1`
  (add `-Sdk D:\path\to\Android\Sdk` if the SDK is not in the default place).
- Java/Gradle gate: `powershell -ExecutionPolicy Bypass -File tools\java-gate.ps1 -Keystore <path>`.
  It needs a debug keystore to sign the test build. To produce an APK that
  installs over the game already on the Pixel (RT_2, `com.ramentime.game`)
  it must be the same key as the main PC's `%USERPROFILE%\.android\debug.keystore`.
  Copy that file privately if needed; never commit it (`*.keystore` is git-ignored).
  Install steps and rules (never uninstall RT_2 or clear its data):
  `docs/build.md` and `docs/engine-efficiency-handoff.md`.

## Troubleshooting

| Message | Fix |
|---|---|
| `vsdev: no Visual Studio 2022+ with "Desktop development with C++" was found` | Install that workload, or `set RAMEN_VSDEVCMD=<path to VsDevCmd.bat>` |
| `gate: cmake not on PATH` / `ninja not on PATH` | Add "C++ CMake tools for Windows" in the Visual Studio Installer |
| `CMake configure failed` after moving or copying the repo | Delete `host-build\` and run again (a build folder is tied to one path) |
| `pwsh`/PowerShell blocks `.ps1` scripts | Use `powershell -ExecutionPolicy Bypass -File ...` as above |
