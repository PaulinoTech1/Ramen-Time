@echo off
setlocal EnableExtensions
rem Ramen Time host test gate, for any Windows PC with Visual Studio 2022+
rem "Desktop development with C++" (that workload includes CMake and Ninja).
rem See docs/testing-on-another-pc.md.
rem
rem   tools\run-host-gate.cmd                 build + every ctest suite + bench checksum
rem                                           + required NDK compile leg
rem   tools\run-host-gate.cmd -R world_map    only the ctest suites matching a regex
rem                                           (any arguments go to ctest; bench skipped)
rem
rem Works from any current directory. Build dir: host-build\ (git-ignored),
rem override with RAMEN_HOST_BUILD_DIR. Logs land in the build dir:
rem gate-configure.log, gate-build.log, gate-ctest.log, gate-bench.log.
rem Exit code 0 only when the build, every selected suite, the bench and
rem the required NDK compile leg pass. The NDK leg (Boss decision
rem 2026-12-15) syntax-compiles every ramentime source with the pinned
rem NDK r29 clang++ -Wall -Wextra -Werror; unavailable NDK fails the
rem gate distinctly, never silently. Log: gate-ndk.log.
cd /d "%~dp0.."
call tests\vsdev.cmd
if errorlevel 1 exit /b 1
where cmake >nul 2>&1 || (>&2 echo gate: cmake not on PATH; add the "C++ CMake tools for Windows" VS component. & exit /b 1)
where ninja >nul 2>&1 || (>&2 echo gate: ninja not on PATH; add the "C++ CMake tools for Windows" VS component. & exit /b 1)

set "BUILD=%RAMEN_HOST_BUILD_DIR%"
if not defined BUILD set "BUILD=host-build"
set "JOBS=%NUMBER_OF_PROCESSORS%"
if not defined JOBS set "JOBS=4"
rem The bench checksum the game must keep (tests/profile_bench.cpp).
set "EXPECTED_CHECKSUM=2796"

if exist "%BUILD%\build.ninja" goto build
echo [gate] configuring %BUILD% (first run only)
if not exist "%BUILD%" mkdir "%BUILD%"
cmake -S . -B "%BUILD%" -G Ninja -DCMAKE_BUILD_TYPE=Release > "%BUILD%\gate-configure.log" 2>&1
if errorlevel 1 (
  >&2 echo gate: CMake configure failed; see %BUILD%\gate-configure.log
  powershell -NoProfile -Command "Get-Content -Tail 30 '%BUILD%\gate-configure.log'"
  exit /b 1
)

:build
echo [gate] building host tests with %JOBS% jobs (first build takes a while)
cmake --build "%BUILD%" -j %JOBS% > "%BUILD%\gate-build.log" 2>&1
if errorlevel 1 (
  >&2 echo gate: BUILD FAILED; see %BUILD%\gate-build.log
  powershell -NoProfile -Command "Get-Content '%BUILD%\gate-build.log' | Select-String -Pattern ' error |FAILED:' | Select-Object -First 30"
  exit /b 1
)

echo [gate] running ctest %*
ctest --test-dir "%BUILD%" -j %JOBS% --output-on-failure --no-tests=error %* > "%BUILD%\gate-ctest.log" 2>&1
set "CTEST_RC=%ERRORLEVEL%"
findstr /L /C:"tests passed" /C:"***Failed" /C:"***Timeout" /C:"***Exception" /C:"Not Run" /C:"No tests were found" "%BUILD%\gate-ctest.log"
if not "%CTEST_RC%"=="0" echo [gate] full failure output: %BUILD%\gate-ctest.log

set "BENCH_RC=0"
if not "%~1"=="" (
  echo [gate] bench skipped because a ctest filter was given
  goto ndkleg
)
echo [gate] profile bench (checksum must be %EXPECTED_CHECKSUM%)
rem Same flags as tests\run-profile-bench.cmd (keep in step); /utf-8 comes from
rem CL, set by tests\vsdev.cmd.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4456 /wd4458 /O2 /DNDEBUG /I . tests\profile_bench.cpp /Fe:"%BUILD%\profile_bench.exe" /Fo:"%BUILD%\profile_bench.obj" /link Psapi.lib > "%BUILD%\gate-bench.log" 2>&1
if errorlevel 1 (
  >&2 echo gate: bench compile failed; see %BUILD%\gate-bench.log
  set "BENCH_RC=1"
  goto ndkleg
)
"%BUILD%\profile_bench.exe" >> "%BUILD%\gate-bench.log" 2>&1
findstr /C:"HOST_BENCH_CHECKSUM=%EXPECTED_CHECKSUM%;" "%BUILD%\gate-bench.log" >nul
if errorlevel 1 (
  set "BENCH_RC=1"
  >&2 echo gate: BENCH CHECKSUM CHANGED; expected %EXPECTED_CHECKSUM%:
  findstr /C:"HOST_BENCH_CHECKSUM" "%BUILD%\gate-bench.log"
) else (
  echo [gate] HOST_BENCH_CHECKSUM=%EXPECTED_CHECKSUM% ok
)

:ndkleg
echo [gate] required NDK compile leg (tools\ndk-compile-leg.py)
set "NDK_RC=0"
where py >nul 2>&1
if not errorlevel 1 goto ndkpy
where python >nul 2>&1
if not errorlevel 1 goto ndkpython
>&2 echo gate: python not on PATH; NDK compile leg cannot run, gate fails closed.
set "NDK_RC=1"
goto done
:ndkpy
py -3 tools\ndk-compile-leg.py --log "%BUILD%\gate-ndk.log"
if errorlevel 1 set "NDK_RC=1"
goto done
:ndkpython
python tools\ndk-compile-leg.py --log "%BUILD%\gate-ndk.log"
if errorlevel 1 set "NDK_RC=1"
goto done

:done
if not "%CTEST_RC%"=="0" (echo [gate] RESULT: FAIL ^(ctest^) & exit /b 1)
if not "%BENCH_RC%"=="0" (echo [gate] RESULT: FAIL ^(bench^) & exit /b 1)
if not "%NDK_RC%"=="0" (echo [gate] RESULT: FAIL ^(ndk compile leg; see %BUILD%\gate-ndk.log^) & exit /b 1)
echo [gate] RESULT: PASS
exit /b 0
