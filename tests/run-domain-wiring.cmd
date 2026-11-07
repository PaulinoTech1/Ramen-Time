@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\domain_wiring_tests.cpp /Fe:.tools\domain_wiring_tests.exe /Fo:.tools\domain_wiring_tests.obj
if errorlevel 1 exit /b 1
.tools\domain_wiring_tests.exe
