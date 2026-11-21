@echo off
REM Union Station tests (Historical Worcester M10).
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\union_station_tests.cpp /Fe:.tools\union_station_tests.exe /Fo:.tools\union_station_tests.obj
if errorlevel 1 exit /b 1
.tools\union_station_tests.exe
