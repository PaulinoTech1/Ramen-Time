@echo off
call "%~dp0vsdev.cmd"
cl /nologo /std:c++20 /EHsc /W4 /WX /I . tests\music_assets_tests.cpp /Fe:.tools\music_assets_tests.exe /Fo:.tools\music_assets_tests.obj
if errorlevel 1 exit /b 1
.tools\music_assets_tests.exe
