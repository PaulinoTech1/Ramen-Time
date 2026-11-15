@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\post_defeat_errand_tests.cpp /Fe:.tools\post_defeat_errand_tests.exe /Fo:.tools\post_defeat_errand_tests.obj
if errorlevel 1 exit /b 1
.tools\post_defeat_errand_tests.exe
