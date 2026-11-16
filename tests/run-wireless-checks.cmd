@echo off
setlocal
rem JVM checks for the wireless controller core (Milestone B): protocol,
rem sessions, proxy, and the Studio-layout integration test. Android-free:
rem no android.jar needed. The three pinned jars come from the verified
rem .tools cache (tools\fetch-wireless-jars.ps1); nothing runs on an
rem unverified jar. The P7 load harness (WirelessLoadChecks) additionally
rem compiles the android.util.Log stub and RamenPartyServer, as in the
rem proof harness: the stub is test-only, compiled into .tools, and
rem never on the APK classpath.
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
powershell -NoProfile -ExecutionPolicy Bypass -File tools\fetch-wireless-jars.ps1
if errorlevel 1 exit /b 1
if not exist .tools\wireless-checks mkdir .tools\wireless-checks
set "WJARS=.tools\wireless-jars\Java-WebSocket-1.6.0.jar;.tools\wireless-jars\qrcodegen-1.8.0.jar;.tools\wireless-jars\slf4j-api-2.0.13.jar"
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -cp "%WJARS%" -d .tools\wireless-checks tools\wireless-frame-proof\stub\android\util\Log.java app\src\main\java\com\ramentime\game\controllers\Assignments.java app\src\main\java\com\ramentime\game\controllers\DeviceRecord.java app\src\main\java\com\ramentime\game\controllers\ControllerRegistry.java app\src\main\java\com\ramentime\game\controllers\JoinGate.java app\src\main\java\com\ramentime\game\controllers\MappingProfile.java app\src\main\java\com\ramentime\game\controllers\NormalizedGamepad.java app\src\main\java\com\ramentime\game\controllers\wireless\layout\LayoutJson.java app\src\main\java\com\ramentime\game\controllers\wireless\layout\LayoutFormat.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessProtocol.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessSessionManager.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessSlotTable.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessRateLimiter.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessDiagnostics.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessProxy.java app\src\main\java\com\ramentime\game\controllers\wireless\BoundedDraft.java app\src\main\java\com\ramentime\game\controllers\wireless\RamenPartyServer.java app\src\main\java\com\ramentime\game\controllers\wireless\WifiAddress.java tests\java\WirelessProtocolChecks.java tests\java\WirelessSessionChecks.java tests\java\WirelessProxyChecks.java tests\java\WirelessIntegrationChecks.java tests\java\WirelessLoadChecks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp ".tools\wireless-checks;%WJARS%" com.ramentime.game.controllers.wireless.WirelessProtocolChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp ".tools\wireless-checks;%WJARS%" com.ramentime.game.controllers.wireless.WirelessSessionChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp ".tools\wireless-checks;%WJARS%" com.ramentime.game.controllers.wireless.WirelessProxyChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp ".tools\wireless-checks;%WJARS%" com.ramentime.game.controllers.wireless.WirelessIntegrationChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp ".tools\wireless-checks;%WJARS%" com.ramentime.game.controllers.wireless.WirelessLoadChecks
