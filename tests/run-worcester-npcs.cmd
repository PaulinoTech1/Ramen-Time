@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\worcester_npcs_tests.cpp /Fe:.tools\worcester_npcs_tests.exe /Fo:.tools\worcester_npcs_tests.obj
if errorlevel 1 exit /b 1
.tools\worcester_npcs_tests.exe
