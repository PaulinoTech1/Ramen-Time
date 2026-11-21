@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd4018 /wd4127 /wd4458: pre-existing warnings in gameplay headers (progression.h:80 C4018, walkup_speakers.h:321 C4127, session.h:3045 and miss_ramen_interior.h:142 C4458); the CMake gate sets no /WX and tolerates them, and Batch D does not touch the headers. /WX still applies to everything else. Comment above the cl line: a rem between cl and the errorlevel check would reset ERRORLEVEL.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\text_focus_tests.cpp /Fe:.tools\text_focus_tests.exe /Fo:.tools\text_focus_tests.obj
if errorlevel 1 exit /b 1
.tools\text_focus_tests.exe
