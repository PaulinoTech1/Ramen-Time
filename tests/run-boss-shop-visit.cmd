@echo off
call "%~dp0vsdev.cmd"
rem /wd4458: pre-existing warnings in headers this TU includes; the CMake gate sets no /WX and tolerates them. /WX still applies to everything else.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4458 /O2 /I . tests\boss_shop_visit_tests.cpp /Fe:.tools\boss_shop_visit_tests.exe /Fo:.tools\boss_shop_visit_tests.obj
if errorlevel 1 exit /b 1
.tools\boss_shop_visit_tests.exe
