@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem Batch H fix suite: H-F1 journal reward gating, D7-4 unvisited gate names, H-F2 plaque gating, H-F3 winter generalization, H-F4 Geno title, H-F7 site-line gating, H-F8 landmark cut, H-F9 Vance clause cut, H-F11 hunger note, H-FH-1 tutorial re-offer, H-L1 defeat errand clause, H-F13 counter-Leave trace, H-R1 rumor deferral. /wd4018 /wd4127 /wd4458: pre-existing warnings in headers this TU includes (session.h, progression.h, miss_ramen_interior.h); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\h_batch_tests.cpp /Fe:.tools\h_batch_tests.exe /Fo:.tools\h_batch_tests.obj
if errorlevel 1 exit /b 1
.tools\h_batch_tests.exe
