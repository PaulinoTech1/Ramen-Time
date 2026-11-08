# Cinematic Camera System

The cinematic camera (Cinematic Combat and Visual Overhaul, M5,
Sections 13-16). It renders the correct camera position each frame from
the current cinematic state, returns smoothly to gameplay when a
cinematic ends, and stays put under reduced motion.

## Files

- `gameplay/camera.h` — `CameraFrame`, `CinematicCamera`, and the
  pose-to-frame conversion. Pure C++, fully host-tested.
- `gameplay/cinematic.h` — `CameraPose`, `CameraTimeline`, `cameraAt`,
  `cameraPoseAtProgress`.
- `gameplay/session.h` — `Session::camera` and `Session::reducedMotion`;
  the camera advances in `Session::step` and shakes on the Fourth Egg
  strike.
- `app/src/main/cpp/native.cpp` — `box()` consumes the frame;
  `currentCameraFrame` is set once per rendered frame from
  `session.camera.frame()`; the `setReducedMotion` JNI.
- `app/src/main/java/com/ramentime/game/controllers/Controllers.java` —
  the `v1.reducedMotion` preference (default false).
- `app/src/main/java/com/ramentime/game/controllers/GameActivity.java` —
  the `setReducedMotion` declaration and the `onSurfaceCreated` call.
- Tests: `tests/camera_tests.cpp` (19 checks).

## The renderer has no 3D camera

`native.cpp` does not use a view matrix. Its "camera" is a fixed oblique
projection baked into `box()`: screen x is world x scaled, screen y
mixes world y and world z, and there is a fixed vertical offset. A
`CameraFrame` is that projection, parameterized:

| Field | Gameplay value | Meaning |
|---|---|---|
| panX, panZ | 0, 0 | view center in world units |
| tiltY, tiltZ | 0.8, 0.55 | oblique projection coefficients |
| offsetY | -1.6 | vertical screen offset |
| zoom | 1.0 | the renderer's halfZ is divided by zoom (>1 = closer) |

At the gameplay frame the projection reproduces the original constants
exactly, so the gameplay view is unchanged by M5. A cinematic frame
moves the camera by panning, zooming, and tilting around that baseline.
The tilt is the view direction's elevation, expressed as a delta from
the gameplay pose's elevation, so the hand-tuned coefficients (.8/.55)
stay the baseline.

## How the camera follows a cinematic

The controller is driven by the QTE state machine, so the camera follows
the cinematic's phases, not wall-clock time, and any cinematic plays its
full timeline however long the player takes to answer:

- CinematicStart + CameraTransition (the move-in): the timeline's first
  half (progress 0 -> 0.5).
- The prompts (PromptPreparation, AwaitingInput, ResultAnimation): the
  timeline's second half (0.5 -> 1), spread evenly across the prompts.
- ReturnToGameplay / finished: the timeline is done; the controller
  blends from the frame the cinematic ended on back to the gameplay
  frame over 30 ticks (`kCameraReturnTicks`). No hard cut.

The camera advances in `Session::step` from last tick's cinematic state
(one tick of lag at 60 Hz is invisible); that placement also guarantees
the return blend and the shake countdown advance on every tick, including
the early-return branches.

## Reduced motion

When `reducedMotion` is set, the camera never leaves the gameplay frame
and any shake is cleared. The setting comes from the `v1.reducedMotion`
controller preference (default false), passed to native at surface
creation. There is no UI toggle yet: the Settings toggle is M11 (pause
menu). `feedback.reduced` is a different setting (haptics intensity),
not motion.

## Camera shake

`CinematicCamera::shake(ticks, magnitude)` adds a deterministic offset
(a seeded LCG, so a shake replays identically in tests) to the pan while
shaking. The caller triggers it on impacts. Wired so far: the Fourth Egg
failure (20 ticks, 0.3 units of pan). The transition-ring shake is M15
work (with the Phoenix cinematic). Shake is transient and never persisted.

## Bounds

The view center stays inside the 16x12 arena (|panX| <= 8, |panZ| <= 6)
and the zoom stays in [0.5, 2]. Out-of-range timeline poses are clamped
in `cameraFrameForPose`.

## Known gaps

- The camera is cinematic-only today: it does not follow the boss or the
  players during ordinary combat (the gameplay frame is fixed). A
  combat-follow camera is not in the directive's milestones.
- The Phoenix and Poltriumph timelines exist but their cinematics are not
  hooked into the Arena transitions yet (M15/M16); their camera motion
  runs only if the QTE runs.
- All JNI/Java is UNVERIFIED on device until Boss builds on the Pixel.
