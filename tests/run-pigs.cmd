@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\pigs_tests.cpp /Fe:.tools\pigs_tests.exe /Fo:.tools\pigs_tests.obj
if errorlevel 1 exit /b 1
.tools\pigs_tests.exe
