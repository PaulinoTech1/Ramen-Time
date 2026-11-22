@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem R7.10a torn-commit restore-mixing test (H-D9-6): a new RTQUEST beside old loadouts leaves the loadout grant absent. /wd4018 /wd4127 /wd4458: pre-existing warnings in headers this TU includes (session.h, progression.h); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\h_torn_commit_tests.cpp /Fe:.tools\h_torn_commit_tests.exe /Fo:.tools\h_torn_commit_tests.obj
if errorlevel 1 exit /b 1
.tools\h_torn_commit_tests.exe
