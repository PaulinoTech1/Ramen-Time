@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\orchard_hen_tests.cpp /Fe:.tools\orchard_hen_tests.exe /Fo:.tools\orchard_hen_tests.obj
if errorlevel 1 exit /b 1
.tools\orchard_hen_tests.exe
