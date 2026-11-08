# Casting Security

Status: NOT_STARTED. This file is a status stub written at DM-01. No
casting session exists to secure yet. The rules below are the
directive's requirements, restated as the bar DM-12 must meet; none
of them is implemented.

## Requirements the implementation must meet

- Casting starts only on explicit per-session consent. Capture
  authorization is never reused past expiry, and the system consent
  dialog is never bypassed.
- A receiver must not gain access merely because it is on the same
  Wi-Fi network. Pairing is authenticated: cryptographically
  generated session identifiers, short expiration, explicit approval,
  revocation, and no reusable hardcoded passwords.
- Do not publish unprotected video endpoints to the local network. Do
  not create an unrestricted local HTTP server. Do not automatically
  expose the stream through Internet-facing endpoints. Do not
  configure port forwarding. Do not silently enable remote access.
- Do not write sensitive pairing tokens into ordinary logs.
- The player must always know casting is active: a persistent casting
  indicator, the receiver identified, active status shown, whether
  audio is shared, and connection health. A stop control must always
  be present.
- When casting stops: stop transmission, release the encoder, close
  the network session, revoke the pairing authorization where
  appropriate, and return to ordinary gameplay.
- No persistent surveillance: no capture or transmission before
  explicit initiation, no automatic resume after a process restart
  without an authorized reconnection policy, no unrelated screen
  content, no recording to disk unless the player separately requests
  recording.
- An unauthorized client must not receive gameplay frames and must
  not send gameplay input. A terminated session must not remain
  accessible.

## Milestones

DM-12 (pairing) implements the session and authentication design and
this file is filled in with the actual mechanism, token lifetimes,
and the security test results (unauthorized connection, expired
token, reused token, wrong receiver, malformed signaling, oversized
messages). Until then, this file is a requirements stub, not evidence.
