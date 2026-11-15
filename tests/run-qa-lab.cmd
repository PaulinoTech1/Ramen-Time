@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\qa_lab_tests.cpp /Fe:.tools\qa_lab_tests.exe /Fo:.tools\qa_lab_tests.obj
rem /wd4018 /wd4127 /wd4458: pre-existing warnings in gameplay headers (progression.h:68 C4018, walkup_speakers.h:321 C4127, session.h:2166 and miss_ramen_interior.h:135 C4458); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else. Same sites as run-replay.cmd: qa_lab_tests.cpp includes the same header set.
if errorlevel 1 exit /b 1
.tools\qa_lab_tests.exe
