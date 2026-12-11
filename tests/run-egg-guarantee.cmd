@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\egg_guarantee_tests.cpp /Fe:.tools\egg_guarantee_tests.exe /Fo:.tools\egg_guarantee_tests.obj
if errorlevel 1 exit /b 1
.tools\egg_guarantee_tests.exe