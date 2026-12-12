@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\market_interior_tests.cpp /Fe:.tools\market_interior_tests.exe /Fo:.tools\market_interior_tests.obj
if errorlevel 1 exit /b 1
.tools\market_interior_tests.exe
