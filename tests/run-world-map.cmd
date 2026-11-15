@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\world_map_tests.cpp /Fe:.tools\world_map_tests.exe /Fo:.tools\world_map_tests.obj
if errorlevel 1 exit /b 1
.tools\world_map_tests.exe
