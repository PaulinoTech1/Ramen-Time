@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\poltriumph_tests.cpp /Fe:.tools\poltriumph_tests.exe /Fo:.tools\poltriumph_tests.obj
if errorlevel 1 exit /b 1
.tools\poltriumph_tests.exe
