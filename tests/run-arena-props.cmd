@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\arena_props_tests.cpp /Fe:.tools\arena_props_tests.exe /Fo:.tools\arena_props_tests.obj
if errorlevel 1 exit /b 1
.tools\arena_props_tests.exe
