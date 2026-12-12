@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\market_showcase_tests.cpp /Fe:.tools\market_showcase_tests.exe /Fo:.tools\market_showcase_tests.obj
if errorlevel 1 exit /b 1
.tools\market_showcase_tests.exe
