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

## In the game (0.1.78, built 2026-12-07, not yet tested in a fight)

The game drives both triggers during live fights:

- **R2 (throw charge), depth ramp since 2026-12-08:** resistance increases the further R2 is pushed down. This uses the pad's 10-zone position effect (mode `0x21`), so the pad applies it by trigger position with no round trip through the game. At rest in a fight, the ramp runs from strength 1 of 8 at the top to 4 at the bottom. While charging, the bottom is always 8 and the top rises with the charge, from 2 to 6 at full charge. Set in `TriggerFeelPolicy.rightFeel`; not yet felt on the pad.
- **L2 (attack warning):** light brace in a fight, maximum while the boss telegraphs, heavy while the attack executes.
- **Outside fights or when paused:** both off.

`DualSenseTriggers` picks a transport each tick:

1. **Bluetooth:** `BtTriggerLink` connects to `BtTriggerRelay` on the abstract socket `ramen_dualsense_triggers_v2` (relay protocol 2: 4-byte messages carrying two trigger feels; a relay left running from an older install listens on the old name and is never used, so rerun `start-relay.sh` after installing). The relay runs with adb-shell identity and sends report 0x31 through the HID host's `sendData`, exactly as this probe does. It accepts only `com.ramentime.*` apps and turns both triggers off when the game disconnects.
2. **USB-C:** output report 2, when no relay is reachable.

The relay can be started two ways:

- **Shizuku:** if Shizuku is installed and running, the game asks for its permission once and starts the relay itself (`BtTriggerUserService`). Untested so far.
- **adb:** `tools/dualsense-bt/start-relay.sh [package]` (default `com.ramentime.game`; the hwtest build is `com.ramentime.hwtest`). Verified to start and reach the HID host on the Pixel 10 Pro XL.

### Hardware test still to do

1. Install the build, pair the DualSense over Bluetooth, unplug any USB cable.
2. `tools/dualsense-bt/start-relay.sh com.ramentime.hwtest` and check for `relay up` and `HID host ready`.
3. Launch the game, join with ✕, start a fight (Extras & Arcade → Boss Suite).
4. `adb logcat -s RamenTrigger RamenBtRelay` should show `Bluetooth trigger relay connected` and `client uid …`.
5. Feel R2 while charging and L2 on boss wind-ups. Leave the fight: both should go slack.
   - R2 depth ramp: in a fight, press R2 slowly. It should get stiffer the deeper it goes, light near the top and hardest at the bottom, and the whole pull should get heavier while a shot charges. If R2 feels uniform or slack instead, the pad is not taking mode `0x21`; report it so R2 can fall back to mode 1.
6. Optional: install Shizuku, start it, `start-relay.sh stop`, relaunch the game, grant the prompt, repeat step 5.

## Run the bench probe

```
tools/dualsense-bt/run.sh 255 send R2   # full R2 resistance
tools/dualsense-bt/run.sh 0   send R2   # off
tools/dualsense-bt/run.sh 255 send L2
```

Unplug the pad first so the test proves the Bluetooth path.
