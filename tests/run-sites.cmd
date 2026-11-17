@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem Sites suite: the kSites door table, siteLine, and the Technocopia door/elevator/exit chain (Pixel 0.1.24). No /wd flags: world.h compiles clean under /W4 /WX, same as run-world.cmd.
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\sites_tests.cpp /Fe:.tools\sites_tests.exe /Fo:.tools\sites_tests.obj
if errorlevel 1 exit /b 1
.tools\sites_tests.exe
