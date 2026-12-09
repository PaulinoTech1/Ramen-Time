# M2 human-path audit

## Host results

| Mode | Seals | Save/resume checks | Combat assistance |
| --- | ---: | ---: | --- |
| Solo with crew | 14/14 | 18 | None |
| Solo without crew | 14/14 | 19 | Market retry, final Golden Chicken, Domain-charge Golden Chicken, Susano |
| Two players | 14/14 | 19 | Market retry, final Golden Chicken, Domain-charge Golden Chicken |

All three scripted runs reached the fifth bowl. Each run continued from restored campaign state and checked a mid-district resume and the completed ending. The audit compared route instructions with the map on tested legs with a displayed route, and compared the Recovery journal entry with the objective and map destination.

The campaign now counts a Golden Chicken win after an opening loss. A repeat Confirm prompt stays visible during the Archivist Chick approach when Stuggle Brother speaks. Market Recovery names Square directly. When the HUD starts along a different road than the map's route through visited districts, the map explains the difference and shows the HUD's first gate.

Combat assistance kept bot-controlled players standing while the normal victory path ran. Repeated wipes are observations for M3. They leave human difficulty and physical controls to the Pixel playtest. The host harness uses record codecs in a fresh Session, mirrored HUD text, and internal position and state for navigation and interaction checks. Android rendering, persistence and Continue remain to be exercised on hardware.

## Act checkpoints

The [playtest checkpoint ZIP](m2-playtest-checkpoints.zip) contains five checkpoints. They come from the unassisted solo-with-crew run. Each packaged market-campaign.xml preserves all 44 emitted records byte for byte. The export run had no allocated campaign ID, so it omits that optional record.

From the repository root, using new output directories:

```powershell
.\build-host\Release\human_path_audit_tests.exe --export build-host/m2-records-new
python tools/package-m2-checkpoints.py build-host/m2-records-new build-host/m2-checkpoints-new
```

The packaged files are intended for the matching debug build's market-campaign preferences. Verify Continue using an isolated debug install or a backed-up playtest profile before using them on the Pixel. Placing one in an existing install takes over that install's campaign checkpoint.
