@echo off
setlocal
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist .tools\haptic-router mkdir .tools\haptic-router
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -d .tools\haptic-router app\src\main\java\com\ramentime\game\controllers\Assignments.java app\src\main\java\com\ramentime\game\controllers\Feedback.java app\src\main\java\com\ramentime\game\controllers\HapticRouter.java app\src\main\java\com\ramentime\game\controllers\HapticPatterns.java tests\java\HapticRouterChecks.java tests\java\HapticPatternsChecks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\haptic-router com.ramentime.game.controllers.HapticRouterChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\haptic-router com.ramentime.game.controllers.HapticPatternsChecks

