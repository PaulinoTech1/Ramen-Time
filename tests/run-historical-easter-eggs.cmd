@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\historical_easter_eggs_tests.cpp /Fe:.tools\historical_easter_eggs_tests.exe /Fo:.tools\historical_easter_eggs_tests.obj
if errorlevel 1 exit /b 1
.tools\historical_easter_eggs_tests.exe
