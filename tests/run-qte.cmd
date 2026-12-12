@echo off
call "%~dp0vsdev.cmd"
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\qte_tests.cpp /Fe:.tools\qte_tests.exe /Fo:.tools\qte_tests.obj
if errorlevel 1 exit /b 1
.tools\qte_tests.exe
