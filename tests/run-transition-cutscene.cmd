@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd4018 /wd4127 /wd4458: pre-existing warnings in gameplay headers (progression.h:68 C4018, walkup_speakers.h:321 C4127, session.h:2166 and miss_ramen_interior.h:135 C4458); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /wd4456: pre-existing C4456 shadowing in models.h (anime builders, 's' at 479/607/724/827), hit because this suite includes models.h directly; headers untouched. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /wd4456 /O2 /I . tests\transition_cutscene_tests.cpp /Fe:.tools\transition_cutscene_tests.exe /Fo:.tools\transition_cutscene_tests.obj
if errorlevel 1 exit /b 1
.tools\transition_cutscene_tests.exe
