@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd flags silence pre-existing warnings in headers this TU includes, not tour-beat-interrupt code: C4018 signed/unsigned, C4127 constant condition, C4458 member hiding.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\tour_beat_interrupt_tests.cpp /Fe:.tools\tour_beat_interrupt_tests.exe /Fo:.tools\tour_beat_interrupt_tests.obj
if errorlevel 1 exit /b 1
.tools\tour_beat_interrupt_tests.exe
