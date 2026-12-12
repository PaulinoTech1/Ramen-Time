@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\opening_tests.cpp /Fe:.tools\opening_tests.exe /Fo:.tools\opening_tests.obj
if errorlevel 1 exit /b 1
.tools\opening_tests.exe
