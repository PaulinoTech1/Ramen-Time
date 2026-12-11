@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\gpu_timeline_tests.cpp /Fe:.tools\gpu_timeline_tests.exe /Fo:.tools\gpu_timeline_tests.obj
if errorlevel 1 exit /b 1
.tools\gpu_timeline_tests.exe
