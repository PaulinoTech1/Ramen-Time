@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\truffle_trial_tests.cpp /Fe:.tools\truffle_trial_tests.exe /Fo:.tools\truffle_trial_tests.obj
if errorlevel 1 exit /b 1
.tools\truffle_trial_tests.exe
