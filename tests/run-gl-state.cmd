@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . /I tests\fake tests\gl_state_tests.cpp /Fe:.tools\gl_state_tests.exe /Fo:.tools\gl_state_tests.obj
if errorlevel 1 exit /b 1
.tools\gl_state_tests.exe
