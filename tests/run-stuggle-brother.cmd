@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\stuggle_brother_tests.cpp /Fe:.tools\stuggle_brother_tests.exe /Fo:.tools\stuggle_brother_tests.obj
if errorlevel 1 exit /b 1
.tools\stuggle_brother_tests.exe
