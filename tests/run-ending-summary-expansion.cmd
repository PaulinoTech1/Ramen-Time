@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\ending_summary_expansion_tests.cpp /Fe:.tools\ending_summary_expansion_tests.exe /Fo:.tools\ending_summary_expansion_tests.obj
if errorlevel 1 exit /b 1
.tools\ending_summary_expansion_tests.exe
