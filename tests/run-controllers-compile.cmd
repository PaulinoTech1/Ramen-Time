@echo off
setlocal
rem Compile-only gate for the Android-dependent controller sources
rem (Grok G-033 F1): tests/run-controller-registry.cmd compiles only
rem the Android-free policy classes, so it can never gate
rem Controllers.java. This script compiles the full controllers
rem package (Controllers closure plus the activities and helpers)
rem against the SDK android.jar. It proves syntax and API
rem type-correctness only: InputDevice, VibratorManager, and Binder
rem behavior cannot execute on a plain JVM.
rem SKIP paths use goto, never paren blocks: a ')' in JAVA_HOME or
rem ANDROID_HOME closed the old paren blocks and exited 255
rem (Grok G-037 L-F1). A SKIP writes .tools\controllers-compile\SKIPPED
rem and a successful compile removes it, so the gate runner can tell
rem a skip from a compile (Grok G-037 A-F2).
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if exist "%JAVA_HOME%\bin\javac.exe" goto :haveJdk
echo SKIP: no JDK at JAVA_HOME=%JAVA_HOME%
goto :skip
:haveJdk
if not defined ANDROID_HOME set "ANDROID_HOME=%LOCALAPPDATA%\Android\Sdk"
if exist "%ANDROID_HOME%\platforms\android-37.0\android.jar" goto :haveJar
echo SKIP: no android.jar at %ANDROID_HOME%\platforms\android-37.0
goto :skip
:haveJar
if not exist .tools\controllers-compile mkdir .tools\controllers-compile
if exist .tools\controllers-compile\SKIPPED del .tools\controllers-compile\SKIPPED
powershell -NoProfile -ExecutionPolicy Bypass -File tools\fetch-wireless-jars.ps1
if errorlevel 1 exit /b 1
rem Sources come from tools\list-controller-sources.ps1 (whole package, never a hand list).
powershell -NoProfile -ExecutionPolicy Bypass -File tools\list-controller-sources.ps1 .tools\controllers-compile\sources.txt
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -Xlint:all -cp "%ANDROID_HOME%\platforms\android-37.0\android.jar;.tools\wireless-jars\Java-WebSocket-1.6.0.jar;.tools\wireless-jars\qrcodegen-1.8.0.jar;.tools\wireless-jars\slf4j-api-2.0.13.jar" -d .tools\controllers-compile @.tools\controllers-compile\sources.txt
if errorlevel 1 exit /b 1
echo controllers compile: OK
exit /b 0
:skip
if not exist .tools\controllers-compile mkdir .tools\controllers-compile
echo skipped > .tools\controllers-compile\SKIPPED
exit /b 0
