@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\pig_difficulty_tests.cpp /Fe:.tools\pig_difficulty_tests.exe /Fo:.tools\pig_difficulty_tests.obj
if errorlevel 1 exit /b 1
.tools\pig_difficulty_tests.exe
