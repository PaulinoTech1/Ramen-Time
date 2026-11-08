@echo off
REM Historical NPCs tests (Historical Worcester M16).
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\historical_npcs_tests.cpp /Fe:.tools\historical_npcs_tests.exe /Fo:.tools\historical_npcs_tests.obj
.tools\historical_npcs_tests.exe
