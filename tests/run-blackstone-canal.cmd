@echo off
REM Blackstone Canal tests (Historical Worcester M12).
cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I . tests\blackstone_canal_tests.cpp /Fe:.tools\blackstone_canal_tests.exe /Fo:.tools\blackstone_canal_tests.obj
.tools\blackstone_canal_tests.exe
