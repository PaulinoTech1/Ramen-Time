@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\public_art_tests.cpp /Fe:.tools\public_art_tests.exe /Fo:.tools\public_art_tests.obj
if errorlevel 1 exit /b 1
.tools\public_art_tests.exe
