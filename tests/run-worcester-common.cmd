@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\worcester_common_tests.cpp /Fe:.tools\worcester_common_tests.exe /Fo:.tools\worcester_common_tests.obj
if errorlevel 1 exit /b 1
.tools\worcester_common_tests.exe
