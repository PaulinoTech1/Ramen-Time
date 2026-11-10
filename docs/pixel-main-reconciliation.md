# Pixel main reconciliation

Date: 2026-11-09. Status: divergence is real and verified; do not install the
main-branch candidate over the Pixel game until the merge below lands and the
original signing key is available. No uninstall, install, data clearing, or
device launch was performed as part of this assessment.

## The two lines

There are two Ramen Time lines, and they have diverged.

- `main` (this repo). HEAD at writing: `0f2d24b3` (Fourteen Seals M13
  Campaign, 2026-11-09). It carries Phases 0-10 (Operation Make Worcester
  Playable), Fourteen Seals M3-M13, and the 133/133 (M9) to 134/134 (M10)
  host regression. It does not carry the Pixel GLES renderer optimization.
- `pixel-10-pro-xl-development`, commit `cfbe49fd` ("Optimize Pixel GLES
  renderer and update Worcester story flow", 2026-11-09 07:14 EST, 78 files).
  This is what is installed on the Pixel as `com.ramentime.controllers`,
  version code 13, version name 0.1.13. It is based on old head `84cc89a4`,
  before M3-M13 and before several Phase 4-10 additions. It is not on main.

An earlier slice of Pixel work was merged to main as PR #2 (merge commit
`60cacf9a`, 115 files). `cfbe49fd` came after that merge and is not on main.
A GitHub compare of main M9 (`1e33bf8`) against `cfbe49fd` reports the two
sides diverged, 78 files differing. The compare of main M13 against
`cfbe49fd` is the same shape, plus M10-M13.

## Verified facts (high confidence)

Verified 2026-11-09 by comparing the Pixel's installed APK against the
main-branch candidate APK, and by GitHub API compare of the two commits.
APK hashes were checked byte for byte; the Pixel APK hash matches the
baseline record exactly.

- Pixel installed APK SHA-256:
  `e47665983dbca85574282a3cf15df2d673a78e330039e3a81e4884292364b5ba`
- Pixel signing certificate SHA-256:
  `ebe76e91ca99647793f663b253658de7399541daeba5191f3013d5a0a963732a`
- Pixel: `com.ramentime.controllers`, code 13, name 0.1.13, serial
  `58270DLCQ004Q8`, last update 2026-11-09 06:49:36. Its native library is
  14.8 MB, unstripped, with debug info and a symbol table.
- Main candidate built 2026-11-09 13:00 on the work PC (`:app:assembleDebug`
  passed): `com.ramentime.controllers`, code 14, name 0.1.14, 8,894,787 bytes
  unsigned. Its native library is 3.6 MB, stripped. The size gap is debug
  info and stripping, not a missing game.
- The candidate was signed for fresh-install testing only, with a new
  muse-build debug key (certificate SHA-256
  `baea7edf58099b0b089284ce9742c28dd54f384168eb747db1d3d23151921a9a`). That
  key does not match the Pixel original, so it cannot update v0.1.13 in
  place. It was not installed. The Pixel still runs v0.1.13.
- The original signing key is the home PC's debug keystore (alias
  `androiddebugkey`, Android debug password convention). It is not on the
  work PC, not in GitHub, and cannot be recovered from the Pixel APK. The
  work PC's default debug keystore does not match and is rejected by the
  build's certificate check.

## Feature comparison: what each side has

Counts below are string occurrences in the built native libraries, used
only to confirm presence or absence of a system. A count of 1 in the Pixel
library means a registry name only, not the full boss logic.

| Feature | Pixel v0.1.13 (`cfbe49fd`) | Main M9/M13 candidate |
|---|---|---|
| Fourteen Seals M3-M9 boss logic (Chalk Comb, Lattice Bantam, Blizzard Broody, Orchard Hen, Chimney Rooster, Bellringer, Archivist Chick) | Registry names only | Full logic (Bellringer 709 occurrences vs 4 on Pixel) |
| Fourteen Seals M10-M13 (Broth Broker, Lantern Fowl, Integration, Campaign) | Absent | On main (M10 134/134, M13 pushed) |
| Phase 4 `pressure_broth`, Phase 9 Super Bowl / `emperor_chashu` | Absent (0 occurrences) | Present |
| GLES renderer optimization (GPU-resident geometry, bounded buffer streaming, profiling; `GpuClock`, `glStats`, `stream.h`, `boxes.h`, `fixture.h`, `game.vert` / `game.frag`) | Present (symbols in the Pixel library) | Absent |
| Actor pose and box instance systems (`actor_pose.h`, `box_instance.h`) | Present | Absent |
| Story tweaks in `cfbe49fd` (Chef Geno's title, Kuru Kuru's quiet standing in world dialogue, chicken-defeat exploration fix) | Present | Absent (main has its own dialogue versions) |
| Vulkan experiments (`vk_game.cpp` / `vk_game.h`) | In source only, not in the built APK | Not in the built APK either |
| Hardware diagnostics and lab tools (`config/pixel10proxl_capabilities.json`, `docs/hardware/*`, `tools/hw-*.py`, `lab/` Android app) | In source only | Not on main |

Net effect: installing the main candidate over v0.1.13 would gain M3-M13 and
Phase 4-10 content and lose the renderer optimization, the actor pose and
box instance systems, and the `cfbe49fd` story tweaks. That trade was
rejected by the owner on 2026-11-09. Do not repeat it without a new decision.

## Why the candidate cannot replace v0.1.13 yet

Two independent blockers, either one alone stops an in-place update.

1. Signing. Android rejects an update whose signing certificate differs
   from the installed app. The candidate is built from main and signed, if
   at all, with a key that is not the Pixel original. The original key is
   on the home PC. Until it is available on the build PC, the only install
   path is uninstall then fresh install, which loses saves and the
   `cfbe49fd` features above.
2. Feature trade. See the table. The merge that would keep both sides has
   not landed.

## Reconciliation plan

This is the order that keeps both sides. Do not skip steps.

1. Get the original signing key onto the build PC. Copy
   `%USERPROFILE%\.android\debug.keystore` from the home PC to a private
   location on the build PC. Do not paste the keystore or any password in
   chat, do not send the file to an agent, and do not commit it. The build
   accepts it as `pixelSigningKeystore` (private user Gradle properties, or
   `-PpixelSigningKeystore=C:/private/original.keystore`). The certificate
   must match the Pixel baseline (`ebe76e91...732a`) before configuration
   succeeds; a mismatched key is rejected. A Tailscale setup on the home PC
   is the owner's chosen route to reach it.
2. Merge `cfbe49fd` to main. Base is old head `84cc89a4`; expect conflicts
   in `app/src/main/cpp/native.cpp`, `app/src/main/cpp/gfx.h`, and
   `CMakeLists.txt`, against Phases 4-10 and M3-M13. Keep the GLES
   production backend; keep the Vulkan experiments separate (`vk_game.cpp`
   / `vk_game.h` are not production). Keep the story tweaks (Geno title,
   Kuru Kuru standing, chicken-defeat exploration fix) and the actor pose
   and box instance systems, or record explicitly in the merge commit
   which of them was dropped and why. This merge is a separate owner
   decision; it has not been approved as part of this document.
3. After the merge, run the host regression (it was 133/133 at M9,
   134/134 at M10; re-verify at the merge head), then build
   `:app:assembleDebug` with the pinned toolchain (NDK 29.0.14206865,
   CMake 3.22.1, Gradle 9.6.0, AGP 9.5.0). The next candidate keeps code
   14 / name 0.1.14 only if it is the same candidate; if the merge changes
   the build, reserve the next free code and record it in
   `pixel-build.properties`.
4. Sign the merged candidate with the original key and install it as an
   update (`adb install -r`, or `tools/prepare-pixel-update.ps1 -Install`
   after reviewing the prepared update). Do not uninstall, clear data, or
   start a new campaign as part of the update. Verify the pulled installed
   APK hash matches the candidate, the version code increased, and Continue
   restores the existing save.
5. Verify on device: launch, logcat for crashes and `RamenProbe` frame
   profiles, thermal over a sustained session (long-duration thermal
   acceptance for the renderer optimization is still pending), and a
   screencap. Confirm the M3-M13 bosses and the renderer optimization are
   both present in the same build. Save compatibility for the merged build
   is unverified until this step passes.

## Current state at writing (2026-11-09)

- Work PC (`paulinopower1`, Tailscale 100.89.136.8) holds an uncommitted
  working tree at HEAD `c8812c3` (M7): 21 M9 files synced by file transfer
  (15 modified, 6 new, SHA-256 verified), plus Codex PC build-setup
  changes (`app/build.gradle.kts` package identity to
  `com.ramentime.controllers` code 14 / 0.1.14, `README.md`,
  `docs/build.md`, `tools/build-controller-diagnostics.ps1`,
  `docs/pixel-pc-build.md`, `pixel-build.properties`). Those PC changes are
  not in this commit and are not on main; a `git checkout -- .` on the PC
  would discard them, so commit or save them first. The
  `app/build.gradle.kts` identity change is a separate decision from this
  document; it is not pushed here.
- The work PC's Tailscale tunnel to this VM failed at push time (proxy
  CONNECT error, `UNKNOWN port 65535`, twice), so the PC files could not be
  transferred for this commit. `docs/pixel-pc-build.md` and
  `pixel-build.properties` therefore remain on the work PC only; commit
  them from the PC when it is reachable, or transfer them and push them as
  a follow-up.
- The VM clone is clean at remote main HEAD `0f2d24b3` (M13); this commit
  adds only this file.
- The Pixel is not currently connected to the work PC over adb (empty
  device list since 2026-11-09 13:35). Reconnect it by USB, unlock it, and
  allow USB debugging before any device step.
- Known separate defect, not a blocker for this document: unit-test
  compilation fails because `HudTextChecks.java` references a missing
  `HudText.combatCue(int, int)`. The `:app:assembleDebug` build passes.

## References

- `docs/pixel-update-integration.md` (2026-11-08): the prior Pixel update
  that used the original key and `tools/prepare-pixel-update.ps1` to
  replace-install over the existing game while keeping saves. That is the
  workflow step 4 above follows.
- `docs/pixel-pc-build.md` (work PC only, uncommitted): Codex PC build
  setup, the v0.1.13 baseline record, and the unsigned v0.1.14 candidate.
- `pixel-build.properties` (work PC only, uncommitted): installed
  v0.1.13 identity and hashes, and the reserved v0.1.14 code and name.
- `tools/prepare-pixel-update.ps1`: compares a candidate with the attached
  Pixel before any optional install; its legacy signing path expects the
  original `androiddebugkey` alias and the Android debug password
  convention.
