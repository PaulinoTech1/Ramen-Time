@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd4127 /wd4456: pre-existing warnings in headers this TU includes (models.h:575/703/822/925 C4456, walkup_speakers.h:321 C4127); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4127 /wd4456 /O2 /I . tests\npc_resident_tests.cpp /Fe:.tools\npc_resident_tests.exe /Fo:.tools\npc_resident_tests.obj
if errorlevel 1 exit /b 1
.tools\npc_resident_tests.exe
