@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd flags silence PRE-EXISTING warnings in headers this TU includes, not r2-bridge code (same set as run-r4-journal.cmd, same session.h include set, plus the voice_text.h include covered by run-voice.cmd's subset): C4018 progression.h signed/unsigned, C4458 miss_ramen_interior.h + session.h member hiding, C4127 walkup_speakers.h constant condition, C4456 models.h local hiding.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4458 /wd4127 /wd4456 /O2 /I . tests\r2_bridge_tests.cpp /Fe:.tools\r2_bridge_tests.exe /Fo:.tools\r2_bridge_tests.obj
if errorlevel 1 exit /b 1
.tools\r2_bridge_tests.exe
