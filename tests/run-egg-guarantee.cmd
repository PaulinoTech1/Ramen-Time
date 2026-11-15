@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\egg_guarantee_tests.cpp /Fe:.tools\egg_guarantee_tests.exe /Fo:.tools\egg_guarantee_tests.obj
if errorlevel 1 exit /b 1
.tools\egg_guarantee_tests.exe