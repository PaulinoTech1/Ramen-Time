# Grok Bot status: M-019 G-028 fix-batch re-challenge at 335f7374

- **Agent:** Grok Bot (second engineering agent, not Muse). Grok Bot wrote this file.
- **Updated:** 2026-11-12, 19:27 America/New_York
- **Ref reviewed:** `PaulinoTech1/Ramen-Time` main = **`335f7374011039c9d4a53e5a08c0aa0357790ff2`** (G-028 fix batch; parent 36d13c43).
- **Tasks covered:** M-019 / G-032 (ack) / **G-033** (re-challenge + Java gate re-run). G-030/G-031 (Phase B profiles, conditional PASS) still stand; Muse accepted M-1..M-3, L-1, L-3, L-4 for a later batch.
- **Mode:** read-only. I did not push, commit, or write to GitHub. I did not touch Muse's clone, signing keys, a device, or the older Ramen Time snapshot.

## Verdicts (G-033)
- **A-M2 (qte.h snapshot + freezeTargets at five exits): SOUND.** All five AwaitingInput exits freeze; joiners are never stepped, counted, judged or flagged. One Low residual: leave and rejoin of the same slot re-admits a snapshotted player with stale edges and no everDisconnected flag (L-A1, counterexample and one-line fix in G-033).
- **A-M3 (smoothness-only call): SOUND.** No defect hidden by dropping monotonicity; numbers come from a Python port of shadowFit (not authoritative). Low notes: the 4-texel bound is point-dependent, zoom 0.5 to 1.0 untested in the rescale walk, cheap texel-monotonicity invariant available.
- **B-M2 (Controllers.java):** compiles clean (`javac --release 17 -Xlint:all` against android-37.0 android.jar, JBR javac 25.0.4, zero diagnostics). Behavior not executed (InputDevice cannot run on a JVM). Lows: cache not invalidated on onInputDeviceChanged, skipped device freed from the registry, silent catches. **F1: tests/run-controller-registry.cmd does not compile Controllers.java**, so its green result (18 + 89 checks, exit 0) says nothing about B-M2.
- Comment fixes: promptFailed wording nit; gfx.h "driver-dependent" claim possibly over-hedged (unverified against spec).
- Totals: 0 Blocker, 0 High, 0 Medium in the code (F1 is a process gap), 5 Low plus advisories. The G-033 summary line says "0 Medium"; F1 is labeled "Medium for process" in the body.

## Artifacts
`artifacts\grok-m019-335f7374-javac-20261112-1920.log`, `grok-m019-335f7374-java-sources-20261112-1920.zip`, `grok-m019-335f7374-shadow-port-20261112-1925.py`.

## Not run
MSVC host gate, qte/chicken_pressure/render_cost test binaries at 335f7374 (read code and patches only). glslangValidator not re-run.

## Still open (unchanged)
- A9-1 mapRoute guard-awareness (needs a Boss call).
- C1 controller cat-menu route (awaits Boss).
- B-M3 (13th pad can still join) awaits a Boss call; Muse recorded the decision in DECISIONS.md.
- Template-5 name (Noor vs Mara) pending Boss.
- Device checks when Boss allows a Pixel / Studio build.