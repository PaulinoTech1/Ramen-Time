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

## In the game (owner-approved feel, 2026-12-08)

Felt and approved by the owner on the Pixel 10 Pro XL (game 0.1.77 test build, DualSense over Bluetooth and USB). The game drives both triggers during live fights (`TriggerFeelPolicy`):

- **R2 (throw charge):** slack until a charge starts. Then a uniform force climbs with the charge, from `0x20` at the first tick to `0xFF` at full charge, in steps of 8.
- **L2 (depth, pulse and attack warning):**
  - It gets stiffer the further it's pushed, using the pad's 10-zone position effect (mode `0x21`), which the pad applies by trigger position itself. The ramp runs from strength 1 of 8 at the top to 8 at the bottom.
  - While held, it pulses: a 140 ms beat every 360 ms over a softer rest ramp (1 to 3).
  - When the boss telegraphs, beats come every 200 ms (90 ms long) and start at strength 5. While the attack executes, they start at 3.
- **Outside fights or when paused:** both off.

`DualSenseTriggers` picks a transport each tick:

1. **Bluetooth:** `BtTriggerLink` connects to `BtTriggerRelay` over loopback TCP, `127.0.0.1:47231`.
   - The earlier abstract Unix socket never worked from the game. SELinux refuses `connectto` from `untrusted_app` to the `shell` domain (avc denials, 2026-12-08).
   - The relay identifies the caller's uid from `/proc/net/tcp{,6}` and accepts only `com.ramentime.*` apps.
   - Relay protocol 2: 4-byte messages carrying two trigger feels.
   - The relay sends report 0x31 through the HID host's `sendData`, exactly as this probe does, and turns both triggers off when the game disconnects.
   - Rerun `start-relay.sh` after installing a new build.
2. **USB-C:** output report 2, when no relay is reachable.

The relay can be started two ways:

- **Shizuku:** if Shizuku is installed and running, the game asks for its permission once and starts the relay itself (`BtTriggerUserService`). Untested so far.
- **adb:** `tools/dualsense-bt/start-relay.sh [package]` (default `com.ramentime.game`; the hwtest build is `com.ramentime.hwtest`). Verified on the Pixel 10 Pro XL: the game connects (`Bluetooth trigger relay connected`, `client uid …`).

### Hardware test (repeat after changes)

1. Install the build and pair the DualSense over Bluetooth.
2. Run `tools/dualsense-bt/start-relay.sh` and check for `relay up` and `HID host ready`.
3. Launch the game, join with ✕, and start a fight (Extras & Arcade → Boss Suite).
4. `adb logcat -s RamenTrigger RamenBtRelay` should show `Bluetooth trigger relay connected` and `client uid …`.
5. Check the feel:
   - R2 tightens as a throw charges.
   - L2 stiffens with depth and pulses while held, faster on boss wind-ups.
   - Leave the fight: both triggers go slack.
6. Optional: install Shizuku, start it, `start-relay.sh stop`, relaunch the game, grant the prompt, repeat step 5.

## Run the bench probe

```
tools/dualsense-bt/run.sh 255 send R2   # full R2 resistance
tools/dualsense-bt/run.sh 0   send R2   # off
tools/dualsense-bt/run.sh 255 send L2
```

Unplug the pad first so the test proves the Bluetooth path.
