# Stage H-Virtual Layer 2 Runbook: Emulator Injection (NOT RUN)

Status: PREPARED, NOT RUN. Nothing in this directory has executed.
The tunnel to the home PC has been down since 2026-11-13 ~14:32 EST
and no PC contact was possible while these artifacts were written.
Do not present anything here as a result. The first run follows
this runbook exactly, in order, and records what actually happens.

## 0. Run conditions (all must hold before step 1)

1. Tunnel to ps5killer recovered (ssh + scp work).
2. Emulator-5554 up (x86_64, generic profile) and listed by
   `adb devices`. Target it by serial on every command: the home
   PC may have other devices attached.
3. An RT_2 build at or after the Stage H-virtual push installed
   on the emulator. Fresh emulator installs have no
   signature-conflict constraint; which build to install is the
   operator's call at run time.
4. adb reachable from the operator's shell (parameter `-Adb` on
   every script; the home PC toolchain has platform-tools under
   the muse-build Android SDK).

The emulator is a GENERIC profile, not a Pixel profile. Emulator
results are functional only: never Pixel performance, thermals,
TPU, or feel. Gamepad behavior on the emulator is bounded by
section 4 below.

## 1. Discovery first (no assertions before this)

Run `discover-input-devices.ps1`. It collects `dumpsys input`,
`getevent -i`, `getevent -p`, the `/dev/input` inventory, and the
window size into a timestamped evidence directory, and prints the
decision questions. NOTHING ELSE in this directory asserts
anything until discovery answers:

- Q1: Does the emulator expose a joystick/gamepad-class input
  node (EV_KEY with BTN_/ABS axes, joystick source bits)?
- Q2: What is its `/dev/input/eventN` node, and what are its
  event codes and axis ranges?
- Q3: What is the window size (for touch-drive coordinate scaling)?

If Q1 is NO: the sendevent template (step 3) does not run, and
the gamepad path stays virtual-only until physical hardware. That
is a recorded outcome, not a failure. Do not fake a node.

## 2. Touch drive (game paths on a real Android runtime)

Run `inject-touch-drive.ps1`. It launches the app, taps through
the lobby with the touch buttons, and captures a screenshot at
every step. It asserts NOTHING: every step prints an OBSERVE
prompt, and a human reviews the screenshots. Expected observations
(checklist; record pass/fail/notes per line):

- [ ] Lobby renders; Continue / New game visible.
- [ ] Continue loads the game (exploration or fight, per save).
- [ ] Touch INTERACT / DODGE / MAP buttons respond.
- [ ] HUD renders player rows; pause menu opens.
- [ ] No crash in logcat during the drive (capture attached).
- [ ] Counter opens and closes via touch.

These verify the 12-player GAME paths on a real runtime. They do
NOT verify gamepad paths: touch input never touches
Controllers.key()/motion().

## 3. Gamepad injection (discovery-gated template)

`inject-sendevent-template.ps1` is a TEMPLATE, not a runnable
script: it refuses to run until the discovery values (node, event
codes, axis ranges) are filled in. Once discovery names a node:

1. Fill in the parameters from discovery output. Do not guess
   codes: wrong codes inject into the wrong device.
2. Run the button-press sequence (one BTN_A down/up with SYN
   framing). Observe: does the lobby join a player? Capture
   logcat + screenshot.
3. Run the axis sequence (one ABS_X move with SYN framing).
   Observe: does the mapped stick move the character / menu?
4. Record the outcome per sequence. A sequence that injects but
   produces no game response is recorded as-is with the getevent
   capture attached; it is not retried with guessed codes.

## 4. Known injection limit (do not work around it silently)

`adb shell input keyevent` injects through the virtual keyboard
device. Controllers.key() correctly ignores it (not a gamepad),
so key-event injection CANNOT exercise the gamepad path. Only
sendevent to a real joystick-class node (if the emulator exposes
one) or real hardware can. If anyone proposes `input keyevent`
results as gamepad evidence, refuse: the runbook says otherwise.

## 5. Stop conditions

Stop and record, never fake, when:

- The emulator shows no joystick-class node (step 3 does not run).
- A sendevent sequence injects but the app does not respond
  (record with captures; do not guess new codes in the same run).
- The app crashes (capture logcat + tombstone, stop the drive).
- Any step needs a real gamepad, a real hub, or real feel: that
  is physical Stage H, queued for the hardware.

## 6. Evidence

Every script writes to a timestamped directory under the
operator's evidence folder (default: a `stage-h-virtual-evidence`
directory next to the scripts). Keep: discovery output, every
screenshot, logcat captures, and the filled-in checklist. File
names carry the run date. Evidence is part of the deliverable:
a run without captures did not happen.

## 7. What this layer never claims

Emulator results are not hardware results. A passing touch drive
does not prove gamepad routing. A passing sendevent sequence does
not prove USB enumeration, power, per-model quirks, latency, or
rumble motors. Physical Stage H (docs/stage-h-virtual-suite.md
section 7) runs the same acceptance matrix on real hardware when
it arrives, and nothing here shortens that list.
