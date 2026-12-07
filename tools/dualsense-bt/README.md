# DualSense adaptive triggers over Bluetooth (bench probe)

**Result (2026-12-07, Pixel 10 Pro XL, Android SDK 37, DualSense 054c:0ce6, USB cable unplugged):**
the owner felt full R2 resistance and full L2 resistance sent over Bluetooth by `BtTrigger`.

## Why the game can't do this alone

- A normal app has no path to the pad's Bluetooth HID link. `/dev/hidraw*` is `system:system 0660`
  (SELinux `hidraw_device`), and the Linux `hid-playstation` driver exposes rumble, lightbar and
  LEDs, but no trigger effects.
- The system Bluetooth HID host (`android.bluetooth.BluetoothHidHost`) has hidden `sendData` and
  `setReport` calls. They need `BLUETOOTH_PRIVILEGED`, which `com.android.shell` holds.

## What the probe does

Run with adb shell privileges through `app_process`, the probe:

1. Builds a lightweight `ActivityThread` system context (the scrcpy technique).
2. Calls `ActivityThread.initializeMainlineModules()`. Without it, the Bluetooth mainline module
   isn't wired up and `BluetoothAdapter` is `null`.
3. Gets the `HID_HOST` profile proxy (profile 4) and finds the bonded DualSense.
4. Sends a 78-byte Bluetooth output report via `BluetoothHidHost.sendData`:

| Bytes | Content |
|---|---|
| 0 | `0x31` (report ID) |
| 1 | seq tag |
| 2 | `0x10` (output tag) |
| 3–49 | 47-byte common block (the USB report 2 body without its ID). `valid_flag0` is `0x04` for R2 or `0x08` for L2. The R2 effect starts at common+10 and the L2 effect at common+21: mode `0x01` continuous, start, force. |
| 74–77 | little-endian CRC-32 over `0xA2` plus bytes 0–73 |

`sendData` returned `true`, and the pad responded on both triggers.

## Shipping options (not built yet)

The game needs a helper with shell privileges to relay trigger commands:

- **Shizuku:** a user-started privileged service, set up over wireless debugging, that apps can bind to.
- **A one-tap wireless-ADB start** of a small relay process.

USB-C (`DualSenseTriggers`, already in the game) stays the no-setup fallback.

## Run

```
tools/dualsense-bt/run.sh 255 send R2   # full R2 resistance
tools/dualsense-bt/run.sh 0   send R2   # off
tools/dualsense-bt/run.sh 255 send L2
```

Unplug the pad first so the test proves the Bluetooth path.
