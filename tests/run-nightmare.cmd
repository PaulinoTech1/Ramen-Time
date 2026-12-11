@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\nightmare_tests.cpp /Fe:.tools\nightmare_tests.exe /Fo:.tools\nightmare_tests.obj
if errorlevel 1 exit /b 1
.tools\nightmare_tests.exe
