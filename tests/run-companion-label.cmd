@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\companion_label_tests.cpp /Fe:.tools\companion_label_tests.exe /Fo:.tools\companion_label_tests.obj
if errorlevel 1 exit /b 1
.tools\companion_label_tests.exe
