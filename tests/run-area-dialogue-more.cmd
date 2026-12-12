@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\area_dialogue_more_tests.cpp /Fe:.tools\area_dialogue_more_tests.exe /Fo:.tools\area_dialogue_more_tests.obj
if errorlevel 1 exit /b 1
.tools\area_dialogue_more_tests.exe
