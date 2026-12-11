@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\black_hole_tests.cpp /Fe:.tools\black_hole_tests.exe /Fo:.tools\black_hole_tests.obj
if errorlevel 1 exit /b 1
.tools\black_hole_tests.exe
