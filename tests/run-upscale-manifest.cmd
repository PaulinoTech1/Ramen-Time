@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\upscale_manifest_tests.cpp /Fe:.tools\upscale_manifest_tests.exe /Fo:.tools\upscale_manifest_tests.obj
if errorlevel 1 exit /b 1
.tools\upscale_manifest_tests.exe
