@echo off
setlocal
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist .tools\phase-f-checks mkdir .tools\phase-f-checks
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -d .tools\phase-f-checks app\src\main\java\com\ramentime\game\controllers\HexText.java app\src\main\java\com\ramentime\game\controllers\PromptLabels.java app\src\main\java\com\ramentime\game\controllers\LobbyRows.java app\src\main\java\com\ramentime\game\controllers\CharacterSelect.java app\src\main\java\com\ramentime\game\controllers\MigrationDriver.java tests\java\HexTextChecks.java tests\java\PromptLabelsChecks.java tests\java\LobbyRowsChecks.java tests\java\CharacterSelectChecks.java tests\java\MigrationDriverChecks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\phase-f-checks com.ramentime.game.controllers.HexTextChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\phase-f-checks com.ramentime.game.controllers.PromptLabelsChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\phase-f-checks com.ramentime.game.controllers.LobbyRowsChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\phase-f-checks com.ramentime.game.controllers.CharacterSelectChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\phase-f-checks com.ramentime.game.controllers.MigrationDriverChecks
