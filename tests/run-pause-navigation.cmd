@echo off
setlocal
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist .tools\pause-navigation mkdir .tools\pause-navigation
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -d .tools\pause-navigation app\src\main\java\com\ramentime\game\controllers\PauseMenu.java app\src\main\java\com\ramentime\game\controllers\MenuNavigation.java tests\java\PauseNavigationChecks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\pause-navigation com.ramentime.game.controllers.PauseNavigationChecks
