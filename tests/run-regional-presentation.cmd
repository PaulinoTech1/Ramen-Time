@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\regional_presentation_tests.cpp /Fe:.tools\regional_presentation_tests.exe /Fo:.tools\regional_presentation_tests.obj
if errorlevel 1 exit /b 1
.tools\regional_presentation_tests.exe
