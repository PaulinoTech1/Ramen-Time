@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\environment_tests.cpp /Fe:.tools\environment_tests.exe /Fo:.tools\environment_tests.obj
if errorlevel 1 exit /b 1
.tools\environment_tests.exe
