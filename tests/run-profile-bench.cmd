@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /DNDEBUG /I . tests\profile_bench.cpp /Fe:.tools\profile_bench.exe /Fo:.tools\profile_bench.obj /link Psapi.lib
if errorlevel 1 exit /b 1
.tools\profile_bench.exe