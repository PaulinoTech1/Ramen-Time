@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\polish_kit_tests.cpp /Fe:.tools\polish_kit_tests.exe /Fo:.tools\polish_kit_tests.obj
if errorlevel 1 exit /b 1
.tools\polish_kit_tests.exe
