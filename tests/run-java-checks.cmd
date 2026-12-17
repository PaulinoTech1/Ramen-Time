@echo off
setlocal
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist .tools\java-checks mkdir .tools\java-checks
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -d .tools\java-checks app\src\main\java\com\ramentime\game\controllers\HudText.java app\src\main\java\com\ramentime\game\controllers\MenuControls.java app\src\main\java\com\ramentime\game\controllers\RenderBudget.java app\src\main\java\com\ramentime\game\controllers\VoicePolicy.java app\src\main\java\com\ramentime\game\controllers\ButtonGlyphs.java tests\java\ButtonGlyphsChecks.java app\src\main\java\com\ramentime\game\controllers\FightHudPolicy.java app\src\main\java\com\ramentime\game\controllers\HudFocus.java app\src\main\java\com\ramentime\game\controllers\PauseScrollPolicy.java app\src\main\java\com\ramentime\game\controllers\LogoTexture.java tests\java\HudTextChecks.java tests\java\MenuControlsChecks.java tests\java\RenderBudgetChecks.java tests\java\VoicePolicyChecks.java tests\java\FightHudPolicyChecks.java tests\java\HudFocusChecks.java tests\java\PauseScrollPolicyChecks.java tests\java\LogoTextureChecks.java app\src\main\java\com\ramentime\game\controllers\TelemetryPolicy.java app\src\main\java\com\ramentime\game\controllers\TelemetryRecords.java app\src\main\java\com\ramentime\game\controllers\TelemetryStore.java tests\java\TelemetryChecks.java app\src\main\java\com\ramentime\game\controllers\QaLabPolicy.java app\src\main\java\com\ramentime\game\controllers\QaLabRecords.java app\src\main\java\com\ramentime\game\controllers\QaLabRunner.java tests\java\QaLabChecks.java app\src\main\java\com\ramentime\game\controllers\SafeAreaPolicy.java tests\java\SafeAreaPolicyChecks.java app\src\main\java\com\ramentime\game\controllers\VideoFramePolicy.java tests\java\VideoFramePolicyChecks.java app\src\main\java\com\ramentime\game\controllers\PickupFeedbackPolicy.java tests\java\PickupFeedbackPolicyChecks.java app\src\main\java\com\ramentime\game\controllers\TextHidePolicy.java tests\java\TextHidePolicyChecks.java app\src\main\java\com\ramentime\game\controllers\BossSuiteTimes.java tests\java\BossSuiteTimesChecks.java app\src\main\java\com\ramentime\game\controllers\JournalBridgePolicy.java tests\java\JournalBridgeChecks.java app\src\main\java\com\ramentime\game\controllers\FramePacing.java tests\java\FramePacingChecks.java app\src\main\java\com\ramentime\game\controllers\CueMixer.java tests\java\CueMixerChecks.java app\src\main\java\com\ramentime\game\controllers\GateLockBanner.java tests\java\GateLockBannerChecks.java app\src\main\java\com\ramentime\game\controllers\PromptLabels.java tests\java\PromptLabelsChecks.java app\src\main\java\com\ramentime\game\controllers\GlassTextStylePolicy.java tests\java\GlassTextStyleChecks.java tests\java\AccessibilityDepth4Checks.java app\src\main\java\com\ramentime\game\controllers\LiquidGlassDialoguePolicy.java tests\java\LiquidGlassDialogueChecks.java app\src\main\java\com\ramentime\game\controllers\AudioRoutePolicy.java tests\java\AudioRoutePolicyChecks.java app\src\main\java\com\ramentime\game\controllers\TriggerFeelPolicy.java app\src\main\java\com\ramentime\game\controllers\TriggerReport.java tests\java\TriggerFeelChecks.java app\src\main\java\com\ramentime\game\controllers\ControllerBatteryText.java app\src\main\java\com\ramentime\game\controllers\RenderBackendGuard.java tests\java\ControllerBatteryChecks.java tests\java\RenderBackendGuardChecks.java app\src\main\java\com\ramentime\game\controllers\SaveSlotPolicy.java tests\java\SaveSlotPolicyChecks.java tests\java\AudioDepth4Checks.java tests\java\AudioDepth5Checks.java tests\java\AudioDepth6Checks.java app\src\main\java\com\ramentime\game\controllers\PauseMenu.java app\src\main\java\com\ramentime\game\controllers\PadLabels.java app\src\main\java\com\ramentime\game\controllers\LobbyRows.java tests\java\MenusDepth4Checks.java tests\java\MenusDepth5Checks.java app\src\main\java\com\ramentime\game\controllers\Assignments.java app\src\main\java\com\ramentime\game\controllers\JoinGate.java app\src\main\java\com\ramentime\game\controllers\MappingProfile.java app\src\main\java\com\ramentime\game\controllers\CalibrationWizard.java app\src\main\java\com\ramentime\game\controllers\NormalizedGamepad.java app\src\main\java\com\ramentime\game\controllers\ControllerRegistry.java app\src\main\java\com\ramentime\game\controllers\DeviceRecord.java tests\java\ControllerDepth4Checks.java tests\java\ControllerDepth5Checks.java tests\java\AccessibilityDepth5Checks.java tests\java\AccessibilityDepth6Checks.java app\src\main\java\com\ramentime\game\controllers\AutosaveRetryPolicy.java tests\java\AutosaveRetryChecks.java app\src\main\java\com\ramentime\game\controllers\PerfCapturePolicy.java tests\java\PerfCaptureChecks.java app\src\main\java\com\ramentime\game\controllers\TouchTapPolicy.java tests\java\TouchTapChecks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.HudTextChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.ButtonGlyphsChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.MenuControlsChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.MenusDepth4Checks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.MenusDepth5Checks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.RenderBudgetChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.VoicePolicyChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.FightHudPolicyChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.HudFocusChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.PauseScrollPolicyChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.LogoTextureChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.TelemetryChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.QaLabChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.SafeAreaPolicyChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.VideoFramePolicyChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.PickupFeedbackPolicyChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.TextHidePolicyChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.GateLockBannerChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.BossSuiteTimesChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.JournalBridgeChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.FramePacingChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.CueMixerChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.TriggerFeelChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.ControllerBatteryChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.RenderBackendGuardChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.PromptLabelsChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.GlassTextStyleChecks
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.AccessibilityDepth4Checks
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.AccessibilityDepth5Checks
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.AccessibilityDepth6Checks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.LiquidGlassDialogueChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.AudioRoutePolicyChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.SaveSlotPolicyChecks
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.AutosaveRetryChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.TouchTapChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.AudioDepth4Checks
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.AudioDepth5Checks
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.AudioDepth6Checks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.ControllerDepth4Checks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.ControllerDepth5Checks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\java-checks com.ramentime.game.controllers.PerfCaptureChecks
if errorlevel 1 exit /b 1
