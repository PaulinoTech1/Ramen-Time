@echo off
call "%~dp0vsdev.cmd"
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\character_profile_tests.cpp /Fe:.tools\character_profile_tests.exe /Fo:.tools\character_profile_tests.obj
if errorlevel 1 exit /b 1
.tools\character_profile_tests.exe
