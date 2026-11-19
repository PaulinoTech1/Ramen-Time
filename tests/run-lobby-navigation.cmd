@echo off
setlocal
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist .tools\lobby-navigation mkdir .tools\lobby-navigation
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -d .tools\lobby-navigation app\src\main\java\com\ramentime\game\controllers\MenuNavigation.java tests\java\LobbyNavigationChecks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\lobby-navigation com.ramentime.game.controllers.LobbyNavigationChecks
