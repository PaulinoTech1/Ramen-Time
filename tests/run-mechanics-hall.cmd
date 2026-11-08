@echo off
REM Mechanics Hall tests (Historical Worcester M11).
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\mechanics_hall_tests.cpp /Fe:.tools\mechanics_hall_tests.exe /Fo:.tools\mechanics_hall_tests.obj
.tools\mechanics_hall_tests.exe
