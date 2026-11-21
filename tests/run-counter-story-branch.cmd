@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd4018 /wd4127 /wd4458: pre-existing warnings in headers this TU includes (miss_ramen_interior.h:142 C4458, progression.h:80 C4018, session.h:3045 C4458, walkup_speakers.h:321 C4127); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\counter_story_branch_tests.cpp /Fe:.tools\counter_story_branch_tests.exe /Fo:.tools\counter_story_branch_tests.obj
if errorlevel 1 exit /b 1
.tools\counter_story_branch_tests.exe
