@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\upscale_thermal_policy_tests.cpp /Fe:.tools\upscale_thermal_policy_tests.exe /Fo:.tools\upscale_thermal_policy_tests.obj
if errorlevel 1 exit /b 1
.tools\upscale_thermal_policy_tests.exe
