@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\common_scene_tests.cpp /Fe:.tools\common_scene_tests.exe /Fo:.tools\common_scene_tests.obj
if errorlevel 1 exit /b 1
.tools\common_scene_tests.exe
