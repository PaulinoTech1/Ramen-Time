@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\entry_state_tests.cpp /Fe:.tools\entry_state_tests.exe /Fo:.tools\entry_state_tests.obj
rem /wd4018 /wd4127 /wd4458: same pre-existing gameplay-header warnings as run-qa-lab.cmd (progression.h, walkup_speakers.h, session.h, miss_ramen_interior.h). Not introduced here.
if errorlevel 1 exit /b 1
.tools\entry_state_tests.exe
