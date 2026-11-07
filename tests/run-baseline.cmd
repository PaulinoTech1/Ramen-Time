@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\baseline_difficulty.cpp /Fe:.tools\baseline_difficulty.exe /Fo:.tools\baseline_difficulty.obj
if errorlevel 1 exit /b 1
.tools\baseline_difficulty.exe
