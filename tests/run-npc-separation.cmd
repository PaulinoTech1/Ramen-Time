@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\npc_separation_tests.cpp /Fe:.tools\npc_separation_tests.exe /Fo:.tools\npc_separation_tests.obj
if errorlevel 1 exit /b 1
.tools\npc_separation_tests.exe
