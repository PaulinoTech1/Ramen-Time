@echo off
setlocal
rem Stage H-virtual Layer 1: the real production Java path driven by 12
rem simulated gamepads through the fake Android stubs
rem (tests/fake-android/). No android.jar: the stubs satisfy every
rem framework reference, and the compile-only gate
rem (run-controllers-compile.cmd) remains the API type-correctness
rem gate against the real android.jar. Compiles the stubs +
rem production + harness once, runs both check mains.
if not defined JAVA_HOME set "JAVA_HOME=C:\Program Files\Android\Android Studio\jbr"
if not exist .tools\virtual-gamepad mkdir .tools\virtual-gamepad
"%JAVA_HOME%\bin\javac.exe" --release 17 -encoding UTF-8 -d .tools\virtual-gamepad tests\fake-android\android\content\Context.java tests\fake-android\android\content\SharedPreferences.java tests\fake-android\android\hardware\input\InputManager.java tests\fake-android\android\os\Build.java tests\fake-android\android\os\Handler.java tests\fake-android\android\os\SystemClock.java tests\fake-android\android\os\VibrationEffect.java tests\fake-android\android\os\Vibrator.java tests\fake-android\android\os\VibratorManager.java tests\fake-android\android\util\Log.java tests\fake-android\android\view\InputDevice.java tests\fake-android\android\view\KeyEvent.java tests\fake-android\android\view\MotionEvent.java app\src\main\java\com\ramentime\game\controllers\Assignments.java app\src\main\java\com\ramentime\game\controllers\DeviceRecord.java app\src\main\java\com\ramentime\game\controllers\ControllerRegistry.java app\src\main\java\com\ramentime\game\controllers\JoinGate.java app\src\main\java\com\ramentime\game\controllers\MappingProfile.java app\src\main\java\com\ramentime\game\controllers\ProfileStore.java app\src\main\java\com\ramentime\game\controllers\NormalizedGamepad.java app\src\main\java\com\ramentime\game\controllers\ControllerMapper.java app\src\main\java\com\ramentime\game\controllers\CalibrationWizard.java app\src\main\java\com\ramentime\game\controllers\CharacterSelect.java app\src\main\java\com\ramentime\game\controllers\LobbyRows.java app\src\main\java\com\ramentime\game\controllers\HapticRouter.java app\src\main\java\com\ramentime\game\controllers\Feedback.java app\src\main\java\com\ramentime\game\controllers\AndroidFeedback.java app\src\main\java\com\ramentime\game\controllers\Controllers.java app\src\main\java\com\ramentime\game\controllers\PauseMenu.java app\src\main\java\com\ramentime\game\controllers\PadLabels.java app\src\main\java\com\ramentime\game\controllers\HapticPatterns.java tests\java-virtual\VirtualGamepad.java tests\java-virtual\VirtualGamepadChecks.java tests\java-virtual\VirtualHapticsChecks.java tests\java-virtual\ChaosGamepad.java tests\java-virtual\ChaosGamepadChecks.java
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\virtual-gamepad com.ramentime.game.controllers.VirtualGamepadChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\virtual-gamepad com.ramentime.game.controllers.ChaosGamepadChecks
if errorlevel 1 exit /b 1
"%JAVA_HOME%\bin\java.exe" -cp .tools\virtual-gamepad com.ramentime.game.controllers.VirtualHapticsChecks
if errorlevel 1 exit /b 1
