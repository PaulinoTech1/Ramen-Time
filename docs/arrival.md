# Story before exploration

New campaigns begin with three player-paced arrival beats outside the Market: arriving for lunch, observing the lunch rush, and finding Steam Lantern. Walking stays locked during these beats. Each requires at least 90 simulation ticks of reading time and a fresh confirmation; holding a button cannot advance multiple beats.

The player then walks into the Market and orders through the existing conversation. The four-ajitama order and chicken entrance lead into the real, winnable fight. A defeat leads to the protected Chef Geno scene (Tenka Manmen no Hasha · Ajitama Musō no Shinsen), then an explicit acknowledgement releases the player into Worcester exploration. Winning retains the existing victory path. Established characters and their dialogue are preserved.

The ramen reading happens later: after acknowledging Geno, visiting at least three areas, and returning to the Market. Completed readings stay completed.

RTOPEN 4 adds the arrival page to the opening record. Versions 1–3 remain readable and skip the new arrival; existing campaigns are not restarted. Read timers and held-input state are transient. The arena checkpoint format is unchanged. Older executables cannot read RTOPEN 4, so downgrading after saving a new opening is not supported.

Verification: `arrival_tests` covers blocked movement, held-button suppression, persistence, legacy migration, malformed-page rejection, ordering, fight entry, defeat, Geno acknowledgement, and subsequent world movement. Fixture 14 previews arrival in memory with campaign saving disabled; it does not start a new owner campaign.

## Validation on 2026-11-10

- Native full run: 142/143 passed. The sole failure was `market_space`, whose legacy fixture relabeled a current payload as version 2. Corrected the fixture to omit the new field and recalculate its checksum; all 38 market-space checks then passed. Production code was unchanged after the full run. Original failure evidence is retained.
- Focused arrival, opening, walk-in, fortune, boss-flow and checkpoint suites passed; arrival includes 13 checks. Java: 11 HUD, 37 menu-control and 12 render-budget checks passed.
- Android debug build passed using the existing signing key. Installed v0.1.16 as a replacement for v0.1.15; application identity, UID and first-install time were preserved. APK SHA256: `b23ccdf1226651b38e397e38e626c7179c91989f8804f3aaab101392a7f7891d`.
- Physical Pixel: captured and inspected the save-free arrival preview, then restored the owner's normal Continue and verified it paused. No owner New Game, campaign reset, uninstall or storage clear. This is visual fixture validation, not a complete manual controller playthrough of a fresh campaign.
- Changes remain local; this update was not pushed to GitHub.
