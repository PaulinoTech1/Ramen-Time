@echo off
REM Union Station tests (Historical Worcester M10).
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\union_station_tests.cpp /Fe:.tools\union_station_tests.exe /Fo:.tools\union_station_tests.obj
.tools\union_station_tests.exe
