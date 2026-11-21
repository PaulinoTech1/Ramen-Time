@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd4018 /wd4127 /wd4458 /wd4456: /wd flags silence PRE-EXISTING warnings in headers this TU includes via boss_model_set.h (C4456 models.h local hiding; same set as run-domain-show.cmd), not job-pool code.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4458 /wd4127 /wd4456 /O2 /I . tests\job_pool_tests.cpp /Fe:.tools\job_pool_tests.exe /Fo:.tools\job_pool_tests.obj
if errorlevel 1 exit /b 1
.tools\job_pool_tests.exe
