@echo off
REM Historical map tests (Historical Worcester M15).
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\historical_map_tests.cpp /Fe:.tools\historical_map_tests.exe /Fo:.tools\historical_map_tests.obj
.tools\historical_map_tests.exe
