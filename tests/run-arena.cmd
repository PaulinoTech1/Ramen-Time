@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\arena_tests.cpp /Fe:.tools\arena_tests.exe /Fo:.tools\arena_tests.obj
if errorlevel 1 exit /b 1
.tools\arena_tests.exe
