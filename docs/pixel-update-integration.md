# Existing Pixel game update — 2026-11-08

Assessment (High confidence): the complete current local Java/C++/asset tree was built and installed over the existing `com.ramentime.controllers` game. Continue Game restored the paused fight (P1 June, HP 35, eggs 14); a screenshot confirms native rendering. No New Game, uninstall, clear-data, reset or alternate package installation was performed. The app remains paused.

Source was copied from `C:\Users\PS5Killer\AndroidStudioProjects\Ramen Time` into this workspace, preserving the original directory and this workspace's existing `.idea`. Generated caches, APKs, private evidence and signing keys were excluded. This is a local source copy, not a verified GitHub clone or synchronization; network cloning failed earlier. No Git repository was initialized and nothing was pushed.

## Contract and assumptions

| Assumption | Status | Impact if wrong | Validation |
|---|---|---|---|
| Update must retain installed game identity and signer | Verified | Separate app or rejected update | Pulled installed APK; matched package and SHA-256 signing certificate before installation |
| Existing source is the intended feature set | Owner requested all local features | Wrong feature scope | Inspected Session, Java/JNI, progression docs and tests; built all current sources/assets |
| Existing saves must survive | Partially verified | Lost campaign progress | `adb install -r`, original first-install time retained, Continue restored paused fight; focused codec/migration tests passed |

Scope: prepare and integrate existing features, repair observed integration defects, update the same game. Preserve source schemas, strict compilation, existing assets and permissions. No claim of a complete or fully accepted game. Historical Domain/progression notes describe older states; this update packages the current source rather than changing its feature gates.

## Changes

- `gameplay/bowl_builder.h`: report accepted equipment/attribute edits from the modal, without triggering saves for navigation, rejected spending or held confirmation.
- `gameplay/session.h`: connect those edits to CampaignProgress's existing revision; Java's existing revision-driven persistence captures levels/loadouts immediately while the modal remains open.
- `tests/bowl_builder_tests.cpp`: integration regression for the save signal, held/rejected input, per-player ownership and restored edited records.
- `tests/pressure_challenge_tests.cpp`: remove an unused navigation helper that prevented strict MSVC compilation; assertions and warning policy retained.
- `tools/build-controller-diagnostics.ps1`: accept an explicit existing signing key and isolated output directory, add version metadata (code 1, name 0.1.1), and handle successful native stderr notes while still failing on nonzero compiler/tool exits.
- `tools/prepare-pixel-update.ps1`: require an installed package, specific device and existing key; build ARM64; check package, version, signer and all Java native exports; retain prior APK and uniquely named evidence. Optional `-Install` uses replacement installation and verifies the pulled installed APK hash. It does not launch the app or start a campaign.

All current local systems are packaged, including progression, expanded soy sauces, independent builds, Bowl Builder attributes, technique mastery/noodles/challenges, quests, cinematics, world/NPC content, music and save handling. These largely existed before this task; the autosave integration is the gameplay change made here.

## Verification

Passed: Java compilation targeting 17, NDK r29 ARM64 API 29 compilation/linking with `-Wall -Wextra -Werror`, asset packaging, zip alignment, APK signature verification, matching existing signer and package, version increase from absent/zero to 1, and 155/155 JNI method exports.

Passed under MSVC C++20 `/W4 /WX /O2`: bowl_builder (96 checks), progression (34631), progression_integration (47), culinary (164), bowl_builder_display, mastery, noodle, pressure_challenge (85), cooperative_builds (90), session_integration (165), winter (21258), campaign (114), story (86), quests (328), cinematic (38), world_map. Some inherited test programs print `checks=0` as a label for their failure counter; their assertions did run and exited successfully. Do not interpret that label as a measured assertion count.

Regression evidence: the new builder test against the original Session fails with `loadout edit signals autosave before closing`; the patched Session passes. Raw logs in `docs/evidence/update-integration`.

Initial preparation failures were corrected: Windows PowerShell treated native stderr notes as terminating errors; an intermediate argument wrapper mishandled javac options; the legacy APK's absent version code required explicit zero handling. Initial strict pressure-challenge compilation failed on unused `navX` (C4505/C2220); removing the unused helper fixed it. No compiler warning checks were relaxed. Retained preparation directories contain failed build logs where generated.

Device: `adb install -r` returned Success. Pulled installed APK SHA-256 exactly matches the candidate. First installation remains 2026-11-06 23:36:07. Launcher cold start returned Status ok; Continue opened the existing paused native fight. Package enumeration lists only `com.ramentime.controllers` for Ramen Time. The lobby detected two gamepads; their inputs were not exercised. Screenshot and UI dumps are local private evidence.

APK: `artifacts/ramen-time-update-20261108-212709-209.apk`

SHA-256: `3135179B7080F9943568A42F01BFBF93BDD15A80A2FE0A90435A2F192C3DD3EC`

Preparation evidence: `docs/evidence/pixel-update-20261108-212709-209`; installation/launch/test evidence: `docs/evidence/update-integration`. The preparation result correctly records `installed=false` at preparation time; the separate installation record documents the later successful install.

Not run: Gradle/lint/JVM tests, exhaustive native regression, full feature-by-feature device playthrough, physical controller acceptance, audio acceptance, sustained performance and crash-durability testing. Private app storage could not be independently backed up by this workflow; the retained previous APK is not a save backup. Existing fight restoration and codec tests do not prove every historical record survived. Downgrade compatibility is not guaranteed.

## Repeat preparation

```powershell
powershell -NoProfile -File tools/prepare-pixel-update.ps1 `
  -Serial '<current adb device serial>' `
  -SigningKeystore '<existing game debug.keystore>'
# Add -Install to replace the installed game after reviewing the prepared update.
```

The existing local debug key uses the inherited Android debug password convention. This is a local development update, not a release-signing workflow. Keep that key external to source control. The ordinary `:app` Gradle module has package `com.ramentime.game`, so do not install its output as an update to this Pixel game. Future releases must raise the version code when needed; this script refuses downgrades.
