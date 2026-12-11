@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\boss_tests.cpp /Fe:.tools\boss_tests.exe /Fo:.tools\boss_tests.obj
if errorlevel 1 exit /b 1
.tools\boss_tests.exe
