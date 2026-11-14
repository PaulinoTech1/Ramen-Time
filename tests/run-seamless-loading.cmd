@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\seamless_loading_tests.cpp /Fe:.tools\seamless_loading_tests.exe /Fo:.tools\seamless_loading_tests.obj
if errorlevel 1 exit /b 1
.tools\seamless_loading_tests.exe
