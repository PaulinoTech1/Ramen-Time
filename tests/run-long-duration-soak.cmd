@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd4018 /wd4127 /wd4458: pre-existing warnings in untouched headers in this TU (progression.h:68 C4018, walkup_speakers.h:321 C4127, miss_ramen_interior.h:135 + session.h:2166 C4458); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . /I tests\fake tests\long_duration_soak_tests.cpp /Fe:.tools\long_duration_soak_tests.exe /Fo:.tools\long_duration_soak_tests.obj
if errorlevel 1 exit /b 1
.tools\long_duration_soak_tests.exe
