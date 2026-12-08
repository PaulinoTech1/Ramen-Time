# Plan: a complete human-playable path by December 30, 2026

Owner's direction (2026-12-08): reach a complete path that a person can play from New Game to the ending by **December 30**. Avoid new features unless they directly improve short-term playability.

## What "done" means

A person with one DualSense, playing on the Pixel 10 Pro XL (phone screen or external monitor), can:

1. Start a **New game** and get through the Practice Rooster warm-up, the opening and the opening Golden Chicken, whether they win or lose it.
2. Always know **what to do next and where to go**, from the HUD guidance, the map and the journal, without outside help.
3. Earn all **14 seals**, beat the **Golden Chicken rematch** and the **Susano Chicken**, and reach **THE FIFTH BOWL** ending and the Campaign Complete summary.
4. **Quit and resume** at any point without losing progress or getting stuck.
5. Never hit a soft-lock, a crash, an unwinnable fight, or a screen that can't be closed. Solo, solo with crew, and 2 players must each work.
6. Do it at a steady 60 fps, without the phone overheating during a normal session.

Not required by Dec 30: new bosses, districts, modes or systems; optional content (Kaedama NG+, festivals, side quests) beyond "doesn't break the main path"; DualSense Bluetooth trigger polish.

## Rules for the period
- **Feature freeze.** Fixes, clarity, guidance, pacing, difficulty tuning and stability only. A new feature needs a direct, short-term playability reason, written in its PR.
- Every change goes to a branch and a PR; the owner merges.
- No regressions: the host suite must stay at least as green as `main`. Once Milestone 1 is done, it must stay fully green.
- "Verified" means run on the Pixel, or played by the owner. Host tests alone are labeled as host-only.

## Milestones

### M1 — Make the test suite trustworthy (Dec 8–11)
`main` has 37 failing host suites. Several guard exactly what a human depends on: next-step guidance, wayfinding, gate travel, the journal, story progression, the party tether and save/replay. While they are red they protect nothing.
- Find the commit that started each failure. Classify it as an **intentional change** (update the test to the new behavior) or a **regression** (fix the game).
- Re-baseline the golden replay hashes only once every simulation change since the last baseline is shown to be intentional.
- Exit: the full host suite passes, with a written classification for every one of the 37.

### M2 — Walk the whole path on the PC (Dec 11–15)
- Extend `full_campaign_run_tests` into a **human-path audit**. At every step of the bot's run, check that the guidance line is non-empty, names a reachable place, agrees with the map and journal, and that the action it asks for is possible from where the player stands. Do the same for solo, solo with crew, and 2 players.
- Check save and resume at every objective boundary, including mid-district and right after each boss.
- **Playtest saves:** export real saves from the bot run at each act boundary (after the opening, Seal 3, Seal 7, Seal 14, before Susano), so the owner can start a device session at any act without replaying hours. This is test tooling only and doesn't ship.
- Exit: no empty, misleading or unreachable guidance anywhere on the path; save/resume works at every boundary.

### M3 — Owner playtests on the Pixel, act by act (Dec 15–22)
- Act 1: New game → Practice Rooster → opening → Geno → errand → rematch → Seal 1
- Act 2: Seals 2–7
- Act 3: Seals 8–14 and the Golden rematch
- Finale: Susano → THE FIFTH BOWL
- After each session, triage the owner's notes into blocker, confusing or annoying, and fix blockers and confusing spots the same week.
- Tune difficulty for a human. The bot proves fights are winnable, not that they're fair.
- Finish the open certification defects: D2 (title backdrop), D9 (GC hitches), D10 (ghost backdrop).

### M4 — Fix pass and stability (Dec 22–27)
- Fix everything marked blocker or confusing in M3.
- 15-minute soaks during exploration and fights at 60 fps; check `gc_count`, crashes and thermals.

### M5 — Full run and freeze (Dec 27–30)
- The owner plays New Game to THE FIFTH BOWL in one save.
- Release-candidate build, tagged, with a short known-issues list.

## Where things stand (Dec 8)
- The scripted bot finishes the whole campaign on the PC (FULL-RUN-1: 14/14 seals, Golden rematch, Susano, ending, 0 issues). No human has finished it.
- Tutorial refinement (PR #16) and most certification defects are fixed on the PC; neither is verified on the device yet.
- 37 host suites are red on `main` (M1).
