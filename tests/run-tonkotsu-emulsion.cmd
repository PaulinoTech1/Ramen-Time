@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\tonkotsu_emulsion_tests.cpp /Fe:.tools\tonkotsu_emulsion_tests.exe /Fo:.tools\tonkotsu_emulsion_tests.obj
if errorlevel 1 exit /b 1
.tools\tonkotsu_emulsion_tests.exe
