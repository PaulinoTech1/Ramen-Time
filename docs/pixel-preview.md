# Live Pixel preview

Use this Windows workflow to watch Ramen Time changes on a physical Pixel. Keep the mirror open while rebuilding. Each successful iteration installs the preview APK and launches it again, so native C++ changes appear after the rebuild and restart.

## Open the mirror

Connect a Pixel with Android debugging already authorized. Use the SDK's ADB for both the mirror and deployment.

```powershell
winget install --exact --id Genymobile.scrcpy --source winget
```

Open a fresh PowerShell after installing scrcpy. If the SDK is installed elsewhere, set `ANDROID_HOME` to its root.

```powershell
$sdk = $env:ANDROID_HOME
if (!$sdk) { $sdk = Join-Path $env:LOCALAPPDATA 'Android/Sdk' }
$env:ADB = Join-Path $sdk 'platform-tools/adb.exe'
& $env:ADB devices -l
$serial = 'REPLACE_WITH_PIXEL_SERIAL'
scrcpy --serial=$serial --no-audio
```

## Build and show an edit

From the repository root in a second PowerShell, set `JAVA_HOME` to the JDK used by Android Studio if needed. Set `RAMEN_DEBUG_KEYSTORE` to your existing local debug keystore and reuse that keystore across preview installs.

```powershell
$env:RAMEN_DEBUG_KEYSTORE = "$env:USERPROFILE/.android/debug.keystore"
.\tools\pixel-preview.ps1 -Serial 'REPLACE_WITH_PIXEL_SERIAL'
```

Run the last command after each edit you want to see. Add `-Offline` if the Gradle dependencies are cached. A failed build stops before installation. The preview uses `com.ramentime.preview` with its own saves, and repeated installs keep those preview saves. The standard game remains available under its existing app ID.

On a successful iteration, look for a successful APK install and `Status: ok` from Android, then use the mirror to check the affected screen or action.

[Official scrcpy Windows instructions](https://github.com/Genymobile/scrcpy/blob/master/doc/windows.md)
