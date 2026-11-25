@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd4018 /wd4127 /wd4458 /wd4456: pre-existing warnings in gameplay headers (progression.h C4018, walkup_speakers.h C4127, session.h and miss_ramen_interior.h C4458, models.h C4456); the CMake gate sets no /WX and tolerates them, and this batch does not touch those headers. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /wd4456 /O2 /I . tests\market_npc_clipping_tests.cpp /Fe:.tools\market_npc_clipping_tests.exe /Fo:.tools\market_npc_clipping_tests.obj
if errorlevel 1 exit /b 1
.tools\market_npc_clipping_tests.exe
