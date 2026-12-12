@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\box_batch_tests.cpp /Fe:.tools\box_batch_tests.exe /Fo:.tools\box_batch_tests.obj
if errorlevel 1 exit /b 1
.tools\box_batch_tests.exe
