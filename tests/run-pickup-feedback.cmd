@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\pickup_feedback_tests.cpp /Fe:.tools\pickup_feedback_tests.exe /Fo:.tools\pickup_feedback_tests.obj
if errorlevel 1 exit /b 1
.tools\pickup_feedback_tests.exe
