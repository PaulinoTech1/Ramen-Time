@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\totality_wall_tests.cpp /Fe:.tools\totality_wall_tests.exe /Fo:.tools\totality_wall_tests.obj
if errorlevel 1 exit /b 1
.tools\totality_wall_tests.exe
