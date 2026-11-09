# Pixel / repository audit

Audit date: 2026-11-08. Read-only with respect to the Pixel application and its save. New feature work is on hold at the owner's request.

## Finding

**High confidence: the installed game does not contain current GitHub feature parity.** The update was built from an older local source snapshot, rather than a checkout of current remote main. That source selection was an integration mistake. Existing local fixes must be reconciled with the newer repository before preparing another installation.

Pinned GitHub revision: `ab808e916c065ffda822a0baf6b96b690b6bfaaf` (main when inspected), "MAKE WORCESTER PLAYABLE Phase 3: first customer quest (Mabel, RTCUST 1)".

The actual Pixel APK was pulled to `artifacts/p-13.apk`. Its SHA-256 is `9AE878BA0A500F424DA5C1ADCB4120E1A682DB1F91A534EC038162B7A262E2B9`, matching the installed 0.1.3 update artifact. The package remains `com.ramentime.controllers`.

## Confirmed source gaps

| Feature in pinned GitHub code | Evidence of implementation and wiring | Older update gap |
| --- | --- | --- |
| Cooking: broth/noodle selection, heat management, tare/assembly, evaluation | `gameplay/cooking.h`; Session cooking state; cooking status/text/save/restore JNI | Cooking module and JNI absent |
| Mabel customer order, cooking/service verdict, first-service XP | `gameplay/customer.h`; Session customer state; customer save/restore JNI | Customer module and JNI absent |
| Green Hill Park and Antiquarian Society interactions | Session interaction handlers and persistent module states | Both modules and save/restore JNI absent |
| Historical discovery map and historical NPC remarks | Session discovery reconciliation and remark lookup; persistent map/NPC state | Both modules and save/restore JNI absent |
| Rail Conductor and Brine Matriarch encounters | Session constructs their encounter types and starts them at the rail platform / lake shallows | Their encounter headers absent |
| L1 guard | Java held-input transport; Arena halves direct boss damage and defers throws while guarding | No guard input/mechanic in the older update sources |
| Chicken phase-two black hole | Boss selects/spawns the well; Arena pulls players within radius; native renderer draws it | No black-hole mechanic in the older update sources |
| Chicken phase-three poison pools | Boss plants persistent toxic pools on peck attacks | No poison-pool implementation in the older boss source |

These are code-level findings, not successful playthrough claims. Existing content can also be gated by progression; the audit does not establish that every apparent missing screen is a code omission.

## Independent binary and build checks

- Extracted the native library from the pulled installed APK and enumerated its exported JNI symbols with NDK `llvm-nm`.
- Installed GameActivity exports: 157. Pinned remote native source: 179 unique GameActivity JNI names; 24 of those names are absent from the installed binary (the sets also contain removals, so the count difference is not 24).
- Missing exports include cooking/customer persistence, historical map/NPC persistence, Green Hill Park/Antiquarian persistence, regional encounter presentation, and render quality control. See `docs/evidence/repo-check/missing-jni.txt` and `jni.txt`.
- Remote tree comparison found 86 absent paths, including 10 gameplay headers. This counts files, **not 86 missing gameplay features**. See `missing.json` in the same evidence directory.
- Downloaded all 12 remote main Java source files at the pinned revision into isolated `.tools/ra` copies. Ran Android Studio JBR `javac --release 17` against installed SDK 37's `android.jar`.
- **Failed:** Java compilation returned exit 1 and 10 errors. `GameActivity.java` declares `restoredWorldrestoredCustomer` instead of `restoredCustomer`, and cleanup references undeclared `restoredWorldrestoredCooking`. See `docs/evidence/repo-check/java.log`. These files were not repaired or installed as part of this audit.
- Not run: full upstream native tests/build, complete feature-by-feature playthrough, new APK installation, save migration with the newer upstream systems, or physical acceptance of upstream features.

## Reconciliation decision

Do not install current main blindly: it has a reproduced Android compilation blocker. Use the pinned main source as the reconciliation base, repair that blocker, carry forward the existing audio packaging, pause navigation/discovery, autosave, QTE and haptic fixes, then check newer save records and feature entry paths before updating the same package. Preserve local staged arena/difficulty/HUD work for review; it has not been installed and is not evidence of what is currently on the Pixel.

The requested two-turn fireballs, charge-percent removal, attack-announcement removal and damage cues remain outstanding in this local work. Reuse upstream mechanics where applicable rather than implement a duplicate black-hole system. No game restart, reset, save clearing, second application, or install occurred during this audit.
