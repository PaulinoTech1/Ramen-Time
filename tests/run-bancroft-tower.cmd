@echo off
REM Bancroft Tower tests (Historical Worcester M13).
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\bancroft_tower_tests.cpp /Fe:.tools\bancroft_tower_tests.exe /Fo:.tools\bancroft_tower_tests.obj
.tools\bancroft_tower_tests.exe
