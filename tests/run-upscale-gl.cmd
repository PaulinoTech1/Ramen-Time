@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\VsDevCmd.bat" -arch=x64 >nul
rem /wd4267: the verbatim gl_upscaler.cpp passes sizeof(message) to glGetShaderInfoLog's GLsizei parameter; the Android -Werror build does not flag it (no -Wconversion) and the drop-in file must not be edited for the host runner.
cl /nologo /std:c++20 /EHsc /W4 /WX /wd4267 /O2 /I . /I tests\fake tests\upscale_gl_tests.cpp app\src\main\cpp\upscale\gl_upscaler.cpp /Fe:.tools\upscale_gl_tests.exe /Fo:.tools\
if errorlevel 1 exit /b 1
.tools\upscale_gl_tests.exe
