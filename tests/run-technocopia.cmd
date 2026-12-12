@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\technocopia_tests.cpp /Fe:.tools\technocopia_tests.exe /Fo:.tools\technocopia_tests.obj
if errorlevel 1 exit /b 1
.tools\technocopia_tests.exe
