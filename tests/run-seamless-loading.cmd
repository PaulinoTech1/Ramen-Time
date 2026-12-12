@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\seamless_loading_tests.cpp /Fe:.tools\seamless_loading_tests.exe /Fo:.tools\seamless_loading_tests.obj
if errorlevel 1 exit /b 1
.tools\seamless_loading_tests.exe
