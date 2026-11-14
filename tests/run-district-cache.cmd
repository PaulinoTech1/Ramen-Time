@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\district_cache_tests.cpp /Fe:.tools\district_cache_tests.exe /Fo:.tools\district_cache_tests.obj
if errorlevel 1 exit /b 1
.tools\district_cache_tests.exe
