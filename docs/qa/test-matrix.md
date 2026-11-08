# Quality Fortress: Test Matrix

## Systems

Combat, boss state machines, player input, co-op multiplayer, progression,
XP, equipment, ingredients, synergies, technique mastery, quests, NPC memory,
world traversal, cinematics, weather, restaurants, Technocopia, historical
discoveries, public art, Domain Expansion, save persistence, Android
lifecycle, audio, haptics, UI.

## Priority combinations and status

| Combination | Status | Evidence |
|---|---|---|
| XP + quest completion + save | HOST_TESTED | qf_xp_integrity (two bosses, Technocopia level-up, save/reload) |
| Controller disconnect + charge + pause | HOST_TESTED | qf_input_race (cancel, disconnect, release, pause sequence) |
| Save corruption + restore | HOST_TESTED | qf_save_fuzz (RTLEVEL/RTBOSS/RTDOMAIN/RTARENA) |
| Golden Chicken Phase 2 + performance | HOST_ONLY | qf_perf_checkpoint PERF-04; device BLOCKED |
| Bowl Builder + text scale + controller nav | HOST_TESTED + OPEN FINDING | qf_accessibility (content passes; 16sp fixed, no scaling = P2) |
| Combat + multiplayer + cinematics | NOT_STARTED | needs QTE + 4-player cinematic fixtures |
| Equipment + synergy + boss damage | NOT_STARTED | covered in part by progression/combat suites |
| Weather + district transition + rendering | NOT_STARTED | indoor rule covered by environment/weather suites; transition FPS is device work |
| NPC memory + story progression + restore | NOT_STARTED | npc_memory suite covers memory; cross-system restore test owed |
| Domain Expansion + revival + boss transition | BLOCKED | revival in regionals does not exist yet (Phase 3); Domain/revive share one input |
| Broth ingredients + technique mastery + level-up | HOST_TESTED (part) | qf_xp_integrity Technocopia leg; full ingredient/mastery matrix owed |
| Historical discovery + map + save | NOT_STARTED | historical suites cover discovery; cross-system save leg owed |
| Susano victory + achievement + world continuation | NOT_STARTED | secret_ending suite covers the banner; continuation leg owed |
| Menu input + controller reassignment + Android resume | NOT_STARTED | device work; host part is qf_input_race |
| GL context loss + asset reload + world streaming | NOT_STARTED | device work |

## Invariants (nonnegotiable)

```text
1 <= player_level <= 50
0 <= attribute_value <= 20
0 <= player_health <= maximum_health
0 <= regional_seal_count <= 14
0 <= active_player_count <= 4
no negative inventory quantities
no duplicated unique rewards (one seal per boss, one first-clear XP per encounter)
no impossible equipment indices (validated by validLoadout)
no nonfinite positions or velocities
no unbounded effect pools (hazards 4 slots, rain 96 streaks, eggs bounded)
no progression bypass (gates are record-checked, not flag-checked)
```

## State-machine transitions under test

COMBAT -> VICTORY (qf_xp_integrity), COMBAT -> PARTY WIPE (existing boss
suites), EXPLORATION -> BOSS ENCOUNTER (regional world tests), SAVE ->
RESTORE (qf_save_fuzz), LEVEL UP -> REWARD GRANT (qf_xp_integrity),
BOSS DEFEATED -> SEAL AWARDED (qf_xp_integrity). PAUSED -> BACKGROUND ->
RESUME and GL CONTEXT LOSS are device work, BLOCKED_DEVICE_UNAVAILABLE.
