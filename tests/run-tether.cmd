@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\tether_tests.cpp /Fe:.tools\tether_tests.exe /Fo:.tools\tether_tests.obj
if errorlevel 1 exit /b 1
.tools\tether_tests.exe
