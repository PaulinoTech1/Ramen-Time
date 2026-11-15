@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\arena_lethality_tests.cpp /Fe:.tools\arena_lethality_tests.exe /Fo:.tools\arena_lethality_tests.obj
if errorlevel 1 exit /b 1
.tools\arena_lethality_tests.exe
