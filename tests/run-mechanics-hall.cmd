@echo off
REM Mechanics Hall tests (Historical Worcester M11).
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\mechanics_hall_tests.cpp /Fe:.tools\mechanics_hall_tests.exe /Fo:.tools\mechanics_hall_tests.obj
if errorlevel 1 exit /b 1
.tools\mechanics_hall_tests.exe
