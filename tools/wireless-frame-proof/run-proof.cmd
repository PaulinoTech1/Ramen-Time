@echo off
setlocal
rem 5-point proof against the SHIPPED wireless configuration (Milestone B
rem acceptance gate): the real RamenPartyServer behind the real proxy,
rem plus the direct-backend path proving BoundedDraft independently.
rem Exit 0 = all criteria pass. NOT part of the regression gate: run
rem explicitly at push time and whenever the transport changes.
rem The android.util.Log stub comes FIRST on the classpath: android.jar
rem stubs throw, and RamenPartyServer logs through android.util.Log.
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
powershell -NoProfile -ExecutionPolicy Bypass -File tools\fetch-wireless-jars.ps1
if errorlevel 1 exit /b 1
if not exist .tools\wireless-proof mkdir .tools\wireless-proof
set "WJARS=.tools\wireless-jars\Java-WebSocket-1.6.0.jar;.tools\wireless-jars\qrcodegen-1.8.0.jar;.tools\wireless-jars\slf4j-api-2.0.13.jar"
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -cp "%WJARS%" -d .tools\wireless-proof tools\wireless-frame-proof\stub\android\util\Log.java app\src\main\java\com\ramentime\game\controllers\Assignments.java app\src\main\java\com\ramentime\game\controllers\DeviceRecord.java app\src\main\java\com\ramentime\game\controllers\ControllerRegistry.java app\src\main\java\com\ramentime\game\controllers\JoinGate.java app\src\main\java\com\ramentime\game\controllers\MappingProfile.java app\src\main\java\com\ramentime\game\controllers\NormalizedGamepad.java app\src\main\java\com\ramentime\game\controllers\wireless\layout\LayoutJson.java app\src\main\java\com\ramentime\game\controllers\wireless\layout\LayoutFormat.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessProtocol.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessSessionManager.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessSlotTable.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessRateLimiter.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessDiagnostics.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessProxy.java app\src\main\java\com\ramentime\game\controllers\wireless\BoundedDraft.java app\src\main\java\com\ramentime\game\controllers\wireless\RamenPartyServer.java tools\wireless-frame-proof\WirelessFrameProof.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp ".tools\wireless-proof;%WJARS%" com.ramentime.game.controllers.wireless.WirelessFrameProof
