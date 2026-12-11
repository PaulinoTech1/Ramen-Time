@echo off
call "%~dp0vsdev.cmd"
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\fullrun_map_expansion_tests.cpp /Fe:.tools\fullrun_map_expansion_tests.exe /Fo:.tools\fullrun_map_expansion_tests.obj
if errorlevel 1 exit /b 1
.tools\fullrun_map_expansion_tests.exe
