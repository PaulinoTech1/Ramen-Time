@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\world_map_tests.cpp /Fe:.tools\world_map_tests.exe /Fo:.tools\world_map_tests.obj
if errorlevel 1 exit /b 1
.tools\world_map_tests.exe
