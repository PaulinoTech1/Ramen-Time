@echo off
REM Green Hill Park tests (Historical Worcester M14).
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\green_hill_park_tests.cpp /Fe:.tools\green_hill_park_tests.exe /Fo:.tools\green_hill_park_tests.obj
.tools\green_hill_park_tests.exe
