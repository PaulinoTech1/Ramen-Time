@echo off
REM Blackstone Canal tests (Historical Worcester M12).
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\blackstone_canal_tests.cpp /Fe:.tools\blackstone_canal_tests.exe /Fo:.tools\blackstone_canal_tests.obj
if errorlevel 1 exit /b 1
.tools\blackstone_canal_tests.exe
