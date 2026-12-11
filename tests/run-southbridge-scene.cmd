@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\southbridge_scene_tests.cpp /Fe:.tools\southbridge_scene_tests.exe /Fo:.tools\southbridge_scene_tests.obj
if errorlevel 1 exit /b 1
.tools\southbridge_scene_tests.exe
