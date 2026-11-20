@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\first_fight_attacks_tests.cpp /Fe:.tools\first_fight_attacks_tests.exe /Fo:.tools\first_fight_attacks_tests.obj
if errorlevel 1 exit /b 1
.tools\first_fight_attacks_tests.exe
