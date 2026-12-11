@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\hurricane_bettys_interior_tests.cpp /Fe:.tools\hurricane_bettys_interior_tests.exe /Fo:.tools\hurricane_bettys_interior_tests.obj
if errorlevel 1 exit /b 1
.tools\hurricane_bettys_interior_tests.exe
