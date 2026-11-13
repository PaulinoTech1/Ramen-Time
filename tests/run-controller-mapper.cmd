@echo off
setlocal
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist .tools\controller-mapper mkdir .tools\controller-mapper
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -d .tools\controller-mapper app\src\main\java\com\ramentime\game\controllers\MappingProfile.java app\src\main\java\com\ramentime\game\controllers\ProfileStore.java app\src\main\java\com\ramentime\game\controllers\NormalizedGamepad.java app\src\main\java\com\ramentime\game\controllers\ControllerMapper.java app\src\main\java\com\ramentime\game\controllers\CalibrationWizard.java tests\java\MappingProfileChecks.java tests\java\ProfileStoreChecks.java tests\java\ControllerMapperChecks.java tests\java\CalibrationWizardChecks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\controller-mapper MappingProfileChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\controller-mapper ProfileStoreChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\controller-mapper ControllerMapperChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\controller-mapper CalibrationWizardChecks
