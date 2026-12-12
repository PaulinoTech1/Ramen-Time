@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\boss_models_c_tests.cpp /Fe:.tools\boss_models_c_tests.exe /Fo:.tools\boss_models_c_tests.obj
if errorlevel 1 exit /b 1
.tools\boss_models_c_tests.exe
