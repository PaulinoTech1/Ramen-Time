@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\camera_accommodation_tests.cpp /Fe:.tools\camera_accommodation_tests.exe /Fo:.tools\camera_accommodation_tests.obj
if errorlevel 1 exit /b 1
.tools\camera_accommodation_tests.exe
