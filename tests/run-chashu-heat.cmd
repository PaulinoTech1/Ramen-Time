@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\chashu_heat_tests.cpp /Fe:.tools\chashu_heat_tests.exe /Fo:.tools\chashu_heat_tests.obj
if errorlevel 1 exit /b 1
.tools\chashu_heat_tests.exe
