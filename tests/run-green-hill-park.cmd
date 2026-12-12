@echo off
REM Green Hill Park tests (Historical Worcester M14).
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\green_hill_park_tests.cpp /Fe:.tools\green_hill_park_tests.exe /Fo:.tools\green_hill_park_tests.obj
if errorlevel 1 exit /b 1
.tools\green_hill_park_tests.exe
