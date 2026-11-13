@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . /I tests\fake tests\render_cache_tests.cpp /Fe:.tools\render_cache_tests.exe /Fo:.tools\render_cache_tests.obj
if errorlevel 1 exit /b 1
.tools\render_cache_tests.exe
