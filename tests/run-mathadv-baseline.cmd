@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4127 /wd4456 /wd4458 /O2 /I . /I tests\fake tests\mathadv_baseline_tests.cpp /Fe:.tools\mathadv_baseline_tests.exe /Fo:.tools\mathadv_baseline_tests.obj
rem /wd4127 /wd4456 /wd4458: pre-existing warnings in gameplay headers in this TU (walkup_speakers.h:321 C4127, models.h:462/590/707/810 C4456, gfx.h:289 C4458 where a warmup() local named depth hides the GpuScene::depth member); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else. Same sites as run-qa-lab.cmd and run-models.cmd.
if errorlevel 1 exit /b 1
.tools\mathadv_baseline_tests.exe
