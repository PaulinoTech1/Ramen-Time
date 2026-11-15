@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4456 /O2 /I . tests\models_tests.cpp /Fe:.tools\models_tests.exe /Fo:.tools\models_tests.obj
rem /wd4456: pre-existing shadowing warnings in gameplay/models.h:462/590/707/810 (C4456); the CMake gate sets no /WX and tolerates them, and this batch does not touch the header. /WX still applies to everything else.
if errorlevel 1 exit /b 1
.tools\models_tests.exe
