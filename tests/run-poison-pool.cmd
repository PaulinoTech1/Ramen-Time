@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\poison_pool_tests.cpp /Fe:.tools\poison_pool_tests.exe /Fo:.tools\poison_pool_tests.obj
if errorlevel 1 exit /b 1
.tools\poison_pool_tests.exe
