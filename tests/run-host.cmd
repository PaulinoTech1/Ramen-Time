@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\simulation_tests.cpp /Fe:.tools\simulation_tests.exe /Fo:.tools\simulation_tests.obj
if errorlevel 1 exit /b 1
.tools\simulation_tests.exe
