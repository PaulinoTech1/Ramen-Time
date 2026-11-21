@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
rem /wd4458: pre-existing warnings in headers this TU includes (miss_ramen_interior.h:142 C4458); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4458 /O2 /I . tests\miss_ramen_interior_tests.cpp /Fe:.tools\miss_ramen_interior_tests.exe /Fo:.tools\miss_ramen_interior_tests.obj
if errorlevel 1 exit /b 1
.tools\miss_ramen_interior_tests.exe
