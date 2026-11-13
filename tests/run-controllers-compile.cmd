@echo off
setlocal
rem Compile-only gate for the Android-dependent controller sources
rem (Grok G-033 F1): tests/run-controller-registry.cmd compiles only
rem the Android-free policy classes, so it can never gate
rem Controllers.java. This script compiles Controllers and its
rem closure against the SDK android.jar. It proves syntax and API
rem type-correctness only: InputDevice, VibratorManager, and Binder
rem behavior cannot execute on a plain JVM.
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist "%JAVA_HOME%\bin\javac.exe" (
 echo SKIP: no JDK at JAVA_HOME=%JAVA_HOME%
 exit /b 0
)
if not defined ANDROID_HOME set "ANDROID_HOME=%LOCALAPPDATA%\Android\Sdk"
if not exist "%ANDROID_HOME%\platforms\android-37.0\android.jar" (
 echo SKIP: no android.jar at %ANDROID_HOME%\platforms\android-37.0
 exit /b 0
)
if not exist .tools\controllers-compile mkdir .tools\controllers-compile
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -Xlint:all -cp "%ANDROID_HOME%\platforms\android-37.0\android.jar" -d .tools\controllers-compile app\src\main\java\com\ramentime\game\controllers\Controllers.java app\src\main\java\com\ramentime\game\controllers\AndroidFeedback.java app\src\main\java\com\ramentime\game\controllers\Feedback.java app\src\main\java\com\ramentime\game\controllers\CuePlayer.java app\src\main\java\com\ramentime\game\controllers\Assignments.java app\src\main\java\com\ramentime\game\controllers\DeviceRecord.java app\src\main\java\com\ramentime\game\controllers\ControllerRegistry.java
if errorlevel 1 exit /b 1
echo controllers compile: OK
