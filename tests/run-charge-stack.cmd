@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd4018 /wd4127 /wd4458: pre-existing warnings in headers this TU includes (progression.h:80 C4018, walkup_speakers.h:321 C4127, miss_ramen_interior.h:150 + session.h:1532/1557/3254 C4458); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else. Proven by the Batch G PC gate (2026-11-21): this TU was never compiled under plain /W4 /WX before, and the G hunks are nowhere near those lines. Headers untouched. The rem sits ABOVE the cl line so the errorlevel check below stays valid.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\charge_stack_tests.cpp /Fe:.tools\charge_stack_tests.exe /Fo:.tools\charge_stack_tests.obj
if errorlevel 1 exit /b 1
.tools\charge_stack_tests.exe
