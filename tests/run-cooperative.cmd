@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\cooperative_tests.cpp /Fe:.tools\cooperative_tests.exe /Fo:.tools\cooperative_tests.obj
if errorlevel 1 exit /b 1
.tools\cooperative_tests.exe
