@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem Teach-batch suite: H-FH-2 section 2 text pins (Cook label, second-defeat lesson), section 2d named Kettle counterplay card, section 3 M7 next-step pointer (journal + counter byte-identical, fallback), section 8d D9-5 journal behavior, section 8f ricochet-434 save/load. /wd4018 /wd4127 /wd4458: pre-existing warnings in headers this TU includes (session.h, progression.h, miss_ramen_interior.h); the CMake gate sets no /WX and tolerates them, and this batch does not touch the headers. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\h_teach_tests.cpp /Fe:.tools\h_teach_tests.exe /Fo:.tools\h_teach_tests.obj
if errorlevel 1 exit /b 1
.tools\h_teach_tests.exe
