@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem Lock-on fix suite: plain /W4 /WX; no /wd flags (this TU shows no pre-existing header warnings under MSVC). The rem sits ABOVE the cl line so the errorlevel check below stays valid.
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\lock_aim_tests.cpp /Fe:.tools\lock_aim_tests.exe /Fo:.tools\lock_aim_tests.obj
if errorlevel 1 exit /b 1
.tools\lock_aim_tests.exe
