# Casting (Ramen Time Cast)

Status: DM-08 DONE (system casting documented and exposed in the
Display settings panel). No capture, encoder, or receiver code exists
in the tree. Nothing here claims casting works beyond the system
workflow below.

## DM-08: system screen mirroring (the supported workflow today)

Ramen Time Cast (app-only capture) is not built. Until it is, the
supported way to show gameplay on another screen is Android system
screen mirroring, which the game documents and points at from the
Display settings panel (Pause > Settings > Cast Gameplay):

1. On the Pixel, open Quick Settings and tap Screen cast (also called
   Cast or Smart View depending on the Android build).
2. Pick the TV, monitor receiver, or computer that appears. The
   phone connects with the receiver's own flow; the game does not
   manage the connection.
3. Play as normal. Controllers stay connected to the Pixel; the
   receiver is view-only.

Limits the player must know (the settings panel states them):

- Mirroring shares the WHOLE screen, not just the game. Notifications
  and other apps are visible on the receiver while casting. Do not
  open anything private mid-cast.
- Mirroring is a system feature, not a Ramen Time feature. The game
  cannot start it, stop it, pick a receiver, or report its latency.
  Stop it from Quick Settings, not from the game.
- The game keeps running locally while mirroring; stopping the cast
  returns to local play with no save or progress impact.

No manifest permission change was needed for this: mirroring is the
system's capture, not the app's. The permissions DM-09 needs
(INTERNET, RECORD_AUDIO, FOREGROUND_SERVICE with the media
projection type) are still absent, deliberately, until the capture
prototype exists.

## What DM-01 established

- Zero hits in the Java and C++ trees for MediaProjection,
  VirtualDisplay, MediaCodec, Cast, WebRTC, and DisplayManager.
  That is still true after DM-08: this milestone adds documentation
  and a settings row, not capture code.
- One authoritative simulation exists (`ramen::Session` in
  `native.cpp`), and the frame function is the single place gameplay
  is drawn. A casting path must capture from that frame function. It
  must not create a second simulation on the receiver.
- Controllers stay on the Pixel. The receiver is view-only by design;
  no input protocol exists and none is planned before the basic cast
  works.
- Audio: `MusicController` handles audio focus and `CuePlayer` plays
  cues. There is no game sound-effects engine and no audio capture
  path, so casting audio has no source yet.

## Design direction (from the directive, not yet decided in code)

- Recommended first path: supported app-only MediaProjection for
  capture, then a local-network receiver (WebRTC first) with a
  browser-based receiver where feasible. Cast SDK support comes only
  after the local-network path is validated.
- System screen mirroring and app-specific streaming are different
  things. Mirroring can expose notifications and other apps; app-only
  capture is preferred, and the player must be warned when mirroring
  is the path in use.
- Casting requires explicit per-session consent. No capture before
  initiation, no silent resume after a restart, no recording to disk
  unless the player separately requests it.

## Milestones

DM-08 (system casting) documents and exposes the supported system
workflows. DM-09 (capture prototype) builds authorized gameplay
capture. DM-10 (hardware encoding) produces a live encoded stream.
DM-11 (receiver) builds one working receiver path. DM-12 (pairing)
adds authentication and session management. DM-13 (audio) adds
optional game audio. DM-14 (casting UI) adds start, stop, status,
and settings. Tests DISP-06 through DISP-15 are BLOCKED until then.

## What DM-01 established

- Zero hits in the Java and C++ trees for MediaProjection,
  VirtualDisplay, MediaCodec, Cast, WebRTC, and DisplayManager.
- Manifest permissions: VIBRATE only. No INTERNET, no RECORD_AUDIO,
  no FOREGROUND_SERVICE. A MediaProjection capture needs a foreground
  service with the media projection type; a local-network receiver
  needs INTERNET.
- One authoritative simulation exists (`ramen::Session` in
  `native.cpp`), and the frame function is the single place gameplay
  is drawn. A casting path must capture from that frame function. It
  must not create a second simulation on the receiver.
- Controllers stay on the Pixel. The receiver is view-only by design;
  no input protocol exists and none is planned before the basic cast
  works.
- Audio: `MusicController` handles audio focus and `CuePlayer` plays
  cues. There is no game sound-effects engine and no audio capture
  path, so casting audio has no source yet.

## Design direction (from the directive, not yet decided in code)

- Recommended first path: supported app-only MediaProjection for
  capture, then a local-network receiver (WebRTC first) with a
  browser-based receiver where feasible. Cast SDK support comes only
  after the local-network path is validated.
- System screen mirroring and app-specific streaming are different
  things. Mirroring can expose notifications and other apps; app-only
  capture is preferred, and the player must be warned when mirroring
  is the path in use.
- Casting requires explicit per-session consent. No capture before
  initiation, no silent resume after a restart, no recording to disk
  unless the player separately requests it.

## Milestones

DM-08 (system casting) documents and exposes the supported system
workflows. DM-09 (capture prototype) builds authorized gameplay
capture. DM-10 (hardware encoding) produces a live encoded stream.
DM-11 (receiver) builds one working receiver path. DM-12 (pairing)
adds authentication and session management. DM-13 (audio) adds
optional game audio. DM-14 (casting UI) adds start, stop, status,
and settings. Tests DISP-06 through DISP-15 are BLOCKED until then.
