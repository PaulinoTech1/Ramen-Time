# Receiver Compatibility

Status: NOT_STARTED. This file is a status stub written at DM-01. No
receiver exists. No television, browser, or streaming device is
claimed compatible with anything, because nothing has been tested
against any of them.

## What DM-01 established

- There is no receiver code, no transport, no discovery, and no
  pairing in the tree.
- The receiver must be view-only: it displays gameplay video and
  never runs the simulation, never moves players, never spends
  attribute points, never changes equipment, never controls combat,
  never deletes saves, never starts a campaign, never activates
  Domain Expansion.
- The directive's recommended order is a local-network receiver first
  (browser-based where feasible, WebRTC for low-latency transport),
  with Cast receiver support only after its requirements are
  validated. A local-network receiver should work without an Internet
  connection when the chosen protocol supports it; offline operation
  must not be claimed for services that need external infrastructure.

## Compatibility rules (from the directive)

- Do not claim that any arbitrary screen can receive the stream. The
  receiving device must support the chosen transport and decoding
  method.
- Do not claim universal receiver support.
- Respect the receiver's aspect ratio. No stretching, no cropping of
  essential combat information; letterboxing or adaptive framing.
- The receiver shows the normal player-visible gameplay: world,
  players, enemies, boss health, status effects, dialogue,
  cinematics, and the menus needed to understand play. No unrelated
  diagnostic text unless diagnostics are explicitly enabled.

## Milestones

DM-11 builds the first working receiver path and this file is filled
in with what was actually tested against it: device, transport,
codec, resolution, and the results. Until then, every receiver entry
is BLOCKED.
