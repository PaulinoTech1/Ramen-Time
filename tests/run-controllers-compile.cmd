@echo off
setlocal
rem Compile-only gate for the Android-dependent controller sources
rem (Grok G-033 F1): tests/run-controller-registry.cmd compiles only
rem the Android-free policy classes, so it can never gate
rem Controllers.java. This script compiles the full controllers
rem package (Controllers closure plus the activities and helpers)
rem against the SDK android.jar. It proves syntax and API
rem type-correctness only: InputDevice, VibratorManager, and Binder
rem behavior cannot execute on a plain JVM.
rem SKIP paths use goto, never paren blocks: a ')' in JAVA_HOME or
rem ANDROID_HOME closed the old paren blocks and exited 255
rem (Grok G-037 L-F1). A SKIP writes .tools\controllers-compile\SKIPPED
rem and a successful compile removes it, so the gate runner can tell
rem a skip from a compile (Grok G-037 A-F2).
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if exist "%JAVA_HOME%\bin\javac.exe" goto :haveJdk
echo SKIP: no JDK at JAVA_HOME=%JAVA_HOME%
goto :skip
:haveJdk
if not defined ANDROID_HOME set "ANDROID_HOME=%LOCALAPPDATA%\Android\Sdk"
if exist "%ANDROID_HOME%\platforms\android-37.0\android.jar" goto :haveJar
echo SKIP: no android.jar at %ANDROID_HOME%\platforms\android-37.0
goto :skip
:haveJar
if not exist .tools\controllers-compile mkdir .tools\controllers-compile
if exist .tools\controllers-compile\SKIPPED del .tools\controllers-compile\SKIPPED
powershell -NoProfile -ExecutionPolicy Bypass -File tools\fetch-wireless-jars.ps1
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -Xlint:all -cp "%ANDROID_HOME%\platforms\android-37.0\android.jar;.tools\wireless-jars\Java-WebSocket-1.6.0.jar;.tools\wireless-jars\qrcodegen-1.8.0.jar;.tools\wireless-jars\slf4j-api-2.0.13.jar" -d .tools\controllers-compile app\src\main\java\com\ramentime\game\controllers\Controllers.java app\src\main\java\com\ramentime\game\controllers\AndroidFeedback.java app\src\main\java\com\ramentime\game\controllers\Feedback.java app\src\main\java\com\ramentime\game\controllers\CuePlayer.java app\src\main\java\com\ramentime\game\controllers\Assignments.java app\src\main\java\com\ramentime\game\controllers\DeviceRecord.java app\src\main\java\com\ramentime\game\controllers\ControllerRegistry.java app\src\main\java\com\ramentime\game\controllers\JoinGate.java app\src\main\java\com\ramentime\game\controllers\MappingProfile.java app\src\main\java\com\ramentime\game\controllers\ProfileStore.java app\src\main\java\com\ramentime\game\controllers\NormalizedGamepad.java app\src\main\java\com\ramentime\game\controllers\ControllerMapper.java app\src\main\java\com\ramentime\game\controllers\HexText.java app\src\main\java\com\ramentime\game\controllers\PromptLabels.java app\src\main\java\com\ramentime\game\controllers\LobbyRows.java app\src\main\java\com\ramentime\game\controllers\CharacterSelect.java app\src\main\java\com\ramentime\game\controllers\MigrationDriver.java app\src\main\java\com\ramentime\game\controllers\HapticRouter.java app\src\main\java\com\ramentime\game\controllers\GameActivity.java app\src\main\java\com\ramentime\game\controllers\LogoTexture.java app\src\main\java\com\ramentime\game\controllers\TelemetryPolicy.java app\src\main\java\com\ramentime\game\controllers\TelemetryRecords.java app\src\main\java\com\ramentime\game\controllers\TelemetryStore.java app\src\main\java\com\ramentime\game\controllers\QaLabPolicy.java app\src\main\java\com\ramentime\game\controllers\QaLabRecords.java app\src\main\java\com\ramentime\game\controllers\QaLabRunner.java app\src\main\java\com\ramentime\game\controllers\ControllerActivity.java app\src\main\java\com\ramentime\game\controllers\GameHudView.java app\src\main\java\com\ramentime\game\controllers\FightHudPolicy.java app\src\main\java\com\ramentime\game\controllers\PickupFeedbackPolicy.java app\src\main\java\com\ramentime\game\controllers\SafeAreaPolicy.java app\src\main\java\com\ramentime\game\controllers\HudFocus.java app\src\main\java\com\ramentime\game\controllers\PauseScrollPolicy.java app\src\main\java\com\ramentime\game\controllers\PauseMenu.java app\src\main\java\com\ramentime\game\controllers\HudText.java app\src\main\java\com\ramentime\game\controllers\MenuControls.java app\src\main\java\com\ramentime\game\controllers\MenuNavigation.java app\src\main\java\com\ramentime\game\controllers\CalibrationWizard.java app\src\main\java\com\ramentime\game\controllers\CalibrationActivity.java app\src\main\java\com\ramentime\game\controllers\FrameTiming.java app\src\main\java\com\ramentime\game\controllers\MusicController.java app\src\main\java\com\ramentime\game\controllers\MusicPolicy.java app\src\main\java\com\ramentime\game\controllers\VoicePolicy.java app\src\main\java\com\ramentime\game\controllers\VoiceSpeaker.java app\src\main\java\com\ramentime\game\controllers\RenderBudget.java app\src\main\java\com\ramentime\game\controllers\TriggerActivity.java app\src\main\java\com\ramentime\game\controllers\TriggerReport.java app\src\main\java\com\ramentime\game\controllers\wireless\layout\LayoutJson.java app\src\main\java\com\ramentime\game\controllers\wireless\layout\LayoutFormat.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessProtocol.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessSessionManager.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessSlotTable.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessRateLimiter.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessDiagnostics.java app\src\main\java\com\ramentime\game\controllers\wireless\WirelessProxy.java app\src\main\java\com\ramentime\game\controllers\wireless\BoundedDraft.java app\src\main\java\com\ramentime\game\controllers\wireless\WifiAddress.java app\src\main\java\com\ramentime\game\controllers\wireless\PartyQrCode.java app\src\main\java\com\ramentime\game\controllers\wireless\RamenPartyServer.java app\src\main\java\com\ramentime\game\controllers\wireless\RamenPartyHost.java app\src\main\java\com\ramentime\game\controllers\wireless\RamenPartyService.java app\src\main\java\com\ramentime\game\controllers\wireless\RamenPartyPanel.java
if errorlevel 1 exit /b 1
echo controllers compile: OK
exit /b 0
:skip
if not exist .tools\controllers-compile mkdir .tools\controllers-compile
echo skipped > .tools\controllers-compile\SKIPPED
exit /b 0
