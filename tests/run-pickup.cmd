@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\pickup_tests.cpp /Fe:.tools\pickup_tests.exe /Fo:.tools\pickup_tests.obj
if errorlevel 1 exit /b 1
.tools\pickup_tests.exe
