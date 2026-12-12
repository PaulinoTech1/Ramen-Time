@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . /I tests\fake tests\stream_tests.cpp /Fe:.tools\stream_tests.exe /Fo:.tools\stream_tests.obj
if errorlevel 1 exit /b 1
.tools\stream_tests.exe
