@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\first_fight_attacks_tests.cpp /Fe:.tools\first_fight_attacks_tests.exe /Fo:.tools\first_fight_attacks_tests.obj
if errorlevel 1 exit /b 1
.tools\first_fight_attacks_tests.exe
