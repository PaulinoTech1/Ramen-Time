@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\pickup_feedback_tests.cpp /Fe:.tools\pickup_feedback_tests.exe /Fo:.tools\pickup_feedback_tests.obj
if errorlevel 1 exit /b 1
.tools\pickup_feedback_tests.exe
