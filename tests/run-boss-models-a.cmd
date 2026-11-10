@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\boss_models_a_tests.cpp /Fe:.tools\boss_models_a_tests.exe /Fo:.tools\boss_models_a_tests.obj
if errorlevel 1 exit /b 1
.tools\boss_models_a_tests.exe
