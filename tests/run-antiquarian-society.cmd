@echo off
REM American Antiquarian Society tests (Historical Worcester M14).
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\antiquarian_society_tests.cpp /Fe:.tools\antiquarian_society_tests.exe /Fo:.tools\antiquarian_society_tests.obj
.tools\antiquarian_society_tests.exe
