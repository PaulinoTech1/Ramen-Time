@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\broth_walkers_tests.cpp /Fe:.tools\broth_walkers_tests.exe /Fo:.tools\broth_walkers_tests.obj
if errorlevel 1 exit /b 1
.tools\broth_walkers_tests.exe
