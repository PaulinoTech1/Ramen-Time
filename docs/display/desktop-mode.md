# Desktop Mode

Status: NOT_STARTED. This file is a status stub written at DM-01. It
records what the baseline audit established and what is still unknown.
It is not a design, and it promises nothing that has not been tested.

## What DM-01 established

- The app is resizeable by default at targetSdk 37, but no desktop
  behavior is declared in the manifest (`GameActivity` sets only
  `screenOrientation="landscape"`; no `configChanges`, no
  `resizeableActivity`, no multi-window attributes).
- A resize path exists and is used on the phone:
  `GLSurfaceView.onSurfaceChanged` calls the native `resize(w, h)`,
  which sets `glViewport` and the aspect. Direct rendering at the
  surface size; no internal render resolution.
- The projection is aspect-fair by construction (full arena visible at
  every aspect ratio; wider windows show more environment, never more
  gameplay information). See `architecture.md`.
- The fixed timestep cannot produce a catch-up burst after a resize
  stall (accumulator capped at 0.1 s, at most 6 ticks per frame).
- The session restore path is comprehensive in code (about 40 records
  plus native statics), but it has never run against a desktop-mode
  recreation, and it has no record for a live regional fight.

## Known defects that gate desktop mode

- D1: HUD height uses global display metrics, not window metrics
  (`GameActivity.java:382,482`).
- D2: immersive mode forcibly hides system bars on every focus gain,
  including in a desktop window.
- D3: regional fights render the stale opening scene.
- D4: no save/restore path for a live regional fight.

## What is still unknown (needs a monitor)

Windowed, maximized, and fullscreen behavior; display migration;
monitor hot-plug while running; GL context behavior on display
switch; HUD layout at desktop window sizes; controller behavior
across display transitions. Tests DISP-02, DISP-03, DISP-04, DISP-05
are BLOCKED.

## Milestones

DM-02 (window metrics) fixes D1 and D2. DM-03 (desktop resizing)
exercises real window sizing. DM-04 (display transitions) covers
hot-plug, migration, recreation, and D4. DM-05 (responsive HUD)
adapts the HUD and menus to larger windows. DM-07 validates
controllers across display changes. This file is filled in as those
milestones land, with device evidence, not before.
