@echo off
setlocal
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist .tools\layout-format mkdir .tools\layout-format
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -d .tools\layout-format app\src\main\java\com\ramentime\game\controllers\MappingProfile.java app\src\main\java\com\ramentime\game\controllers\wireless\layout\LayoutJson.java app\src\main\java\com\ramentime\game\controllers\wireless\layout\LayoutFormat.java tests\java\LayoutFormatChecks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\layout-format LayoutFormatChecks
