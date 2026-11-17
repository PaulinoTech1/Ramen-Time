@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
if errorlevel 1 exit /b 1
if not exist .tools mkdir .tools
rem /wd flags silence PRE-EXISTING warnings in headers this TU includes, not r1-journal-story code (same set as run-story.cmd): C4018 progression.h signed/unsigned, C4127 walkup_speakers.h constant condition, C4458 session.h + miss_ramen_interior.h member hiding.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4018 /wd4127 /wd4458 /O2 /I . tests\r1_journal_story_tests.cpp /Fe:.tools\r1_journal_story_tests.exe /Fo:.tools\r1_journal_story_tests.obj
if errorlevel 1 exit /b 1
.tools\r1_journal_story_tests.exe
