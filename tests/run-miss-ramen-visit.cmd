@echo off
call "%~dp0vsdev.cmd"
rem /wd4458: pre-existing warnings in headers this TU includes; the CMake gate sets no /WX and tolerates them. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4458 /O2 /I . tests\miss_ramen_visit_tests.cpp /Fe:.tools\miss_ramen_visit_tests.exe /Fo:.tools\miss_ramen_visit_tests.obj
if errorlevel 1 exit /b 1
.tools\miss_ramen_visit_tests.exe
