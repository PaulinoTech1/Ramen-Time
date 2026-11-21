@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if not exist .tools mkdir .tools
rem /wd4018 /wd4127 /wd4458 /wd4456: pre-existing warnings in headers this TU includes (miss_ramen_interior.h:142 C4458, models.h:575/703/822/925 C4456, progression.h:80 C4018, session.h:3045 C4458, walkup_speakers.h:321 C4127); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /wd4456 /O2 /I . tests\perf_scaling_tests.cpp /Fe:.tools\perf_scaling_tests.exe /Fo:.tools\perf_scaling_tests.obj
if errorlevel 1 exit /b 1
.tools\perf_scaling_tests.exe
