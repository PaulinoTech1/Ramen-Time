@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\street_connectivity_tests.cpp /Fe:.tools\street_connectivity_tests.exe /Fo:.tools\street_connectivity_tests.obj
if errorlevel 1 exit /b 1
.tools\street_connectivity_tests.exe
