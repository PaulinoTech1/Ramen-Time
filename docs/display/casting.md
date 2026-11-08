# Casting (Ramen Time Cast)

Status: NOT_STARTED. This file is a status stub written at DM-01. No
casting code exists in the tree. Nothing here is a claim that casting
works.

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
