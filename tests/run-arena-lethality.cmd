@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\arena_lethality_tests.cpp /Fe:.tools\arena_lethality_tests.exe /Fo:.tools\arena_lethality_tests.obj
if errorlevel 1 exit /b 1
.tools\arena_lethality_tests.exe
