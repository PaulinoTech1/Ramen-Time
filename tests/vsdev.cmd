@echo off
rem Puts the MSVC x64 compiler (cl), CMake and Ninja on PATH for the
rem tests\run-*.cmd runners and tools\run-host-gate.cmd, on any Windows PC.
rem
rem Finds the newest Visual Studio 2022+ install (Community, Professional,
rem Enterprise or Build Tools) that has the C++ x64 tools, through vswhere.
rem To force one install, set RAMEN_VSDEVCMD to its VsDevCmd.bat.
rem
rem No setlocal on purpose: the compiler environment must reach the caller.
rem Does nothing when an x64 developer environment is already active, so a
rem loop of runners does not keep growing PATH. VsDevCmd's own output is
rem dropped (some installs print harmless "not recognized" notes); success
rem is judged by VCToolsInstallDir being set afterwards.
if defined VCToolsInstallDir if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto ramen_vsdev_utf8
if defined RAMEN_VSDEVCMD goto ramen_vsdev_run
set "RAMEN_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%RAMEN_VSWHERE%" goto ramen_vsdev_missing
for /f "usebackq delims=" %%i in (`call "%RAMEN_VSWHERE%" -latest -products * -version [17.0^,^) -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "RAMEN_VSDEVCMD=%%i\Common7\Tools\VsDevCmd.bat"
set "RAMEN_VSWHERE="
if not defined RAMEN_VSDEVCMD goto ramen_vsdev_missing
:ramen_vsdev_run
if not exist "%RAMEN_VSDEVCMD%" goto ramen_vsdev_missing
call "%RAMEN_VSDEVCMD%" -arch=x64 -host_arch=x64 >nul 2>&1
if not defined VCToolsInstallDir goto ramen_vsdev_missing
:ramen_vsdev_utf8
rem cl reads extra options from the CL variable: compile text as UTF-8, like
rem the phone build and CMakeLists.txt, so results do not depend on the PC's
rem Windows language/code page. An existing CL setting is left alone.
if not defined CL set "CL=/utf-8"
exit /b 0
:ramen_vsdev_missing
>&2 echo vsdev: no Visual Studio 2022+ with "Desktop development with C++" was found.
>&2 echo vsdev: install it ^(Community or Build Tools^), or set RAMEN_VSDEVCMD to a VsDevCmd.bat.
set "RAMEN_VSWHERE="
exit /b 1
