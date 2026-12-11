@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\susano_model_tests.cpp /Fe:.tools\susano_model_tests.exe /Fo:.tools\susano_model_tests.obj
if errorlevel 1 exit /b 1
.tools\susano_model_tests.exe
