@echo off
setlocal
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist .tools\haptic-router mkdir .tools\haptic-router
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -d .tools\haptic-router app\src\main\java\com\ramentime\game\controllers\Assignments.java app\src\main\java\com\ramentime\game\controllers\Feedback.java app\src\main\java\com\ramentime\game\controllers\HapticRouter.java app\src\main\java\com\ramentime\game\controllers\HapticPatterns.java app\src\main\java\com\ramentime\game\controllers\TriggerFeelPolicy.java app\src\main\java\com\ramentime\game\controllers\TriggerReport.java tests\java\HapticRouterChecks.java tests\java\HapticPatternsChecks.java tests\java\HapticDepth3Checks.java tests\java\HapticDepth4Checks.java tests\java\HapticDepth5Checks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\haptic-router com.ramentime.game.controllers.HapticRouterChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\haptic-router com.ramentime.game.controllers.HapticPatternsChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\haptic-router com.ramentime.game.controllers.HapticDepth3Checks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\haptic-router com.ramentime.game.controllers.HapticDepth4Checks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\haptic-router com.ramentime.game.controllers.HapticDepth5Checks
