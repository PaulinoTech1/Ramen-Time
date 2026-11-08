@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\chashu_heat_tests.cpp /Fe:.tools\chashu_heat_tests.exe /Fo:.tools\chashu_heat_tests.obj
if errorlevel 1 exit /b 1
.tools\chashu_heat_tests.exe
