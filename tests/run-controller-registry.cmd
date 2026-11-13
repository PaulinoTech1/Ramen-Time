@echo off
setlocal
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist .tools\controller-registry mkdir .tools\controller-registry
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -d .tools\controller-registry app\src\main\java\com\ramentime\game\controllers\Assignments.java app\src\main\java\com\ramentime\game\controllers\DeviceRecord.java app\src\main\java\com\ramentime\game\controllers\ControllerRegistry.java app\src\main\java\com\ramentime\game\controllers\JoinGate.java tests\java\ControllerAssignmentsTest.java tests\java\ControllerRegistryChecks.java tests\java\JoinGateChecks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\controller-registry ControllerAssignmentsTest
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\controller-registry ControllerRegistryChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\controller-registry JoinGateChecks
