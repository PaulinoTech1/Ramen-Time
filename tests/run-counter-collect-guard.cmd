@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd flags silence pre-existing warnings in headers this TU includes, not counter-collect-guard code: C4018 signed/unsigned, C4127 constant condition, C4458 member hiding.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\counter_collect_guard_tests.cpp /Fe:.tools\counter_collect_guard_tests.exe /Fo:.tools\counter_collect_guard_tests.obj
if errorlevel 1 exit /b 1
.tools\counter_collect_guard_tests.exe
