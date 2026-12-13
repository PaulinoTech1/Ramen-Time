@echo off
call "%~dp0vsdev.cmd"
if not exist .tools mkdir .tools
rem RT-8 Boss Suite item loadout. Same /wd set as run-boss-suite-s1.cmd (pre-existing header warnings).
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\boss_suite_loadout_tests.cpp /Fe:.tools\boss_suite_loadout_tests.exe /Fo:.tools\boss_suite_loadout_tests.obj
if errorlevel 1 exit /b 1
.tools\boss_suite_loadout_tests.exe
