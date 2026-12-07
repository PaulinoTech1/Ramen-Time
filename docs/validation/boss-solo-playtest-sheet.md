# Boss Solo Playtest Sheet — `PLAY-SOLO-1` (`0.1.69-playsolo`)

**Setup:** One DualSense controller paired to Pixel 10 Pro XL (phone screen or external 1080p HDMI monitor). Build installed: `0.1.69-playsolo` (`versionCode=69`, `com.ramentime.game` / `RT_2`).

---

## Part A — Default Solo Play (Crew Companions ON)

1. **Lobby (1 controller connected, press X to join P1):**
   - [ ] Heading reads **`Solo play ready (press X on another controller to join)`** (not `"Gather your party"`).
   - [ ] CheckBox **`Crew companions (Theo & Wren join solo)`** is **checked by default**; **`Second wind (solo self-revive once per fight)`** is unchecked.
   - [ ] Select **New game** -> **Start new game** with D-pad + X.
2. **Market Arrival & Opening Dialogue (minutes 0–3):**
   - [ ] Outside 160 Green Street: June (blue), Theo (orange), and Wren (purple) walk together cleanly; Theo & Wren trail smoothly and never block or open doors for you.
   - [ ] At Kuru Kuru counter: dialogue addresses **`The three of you`** / **`You all look hungry`**; zero `{TOKEN}` leaks; TTS speaks the rendered line cleanly.
3. **Opening Golden Chicken Fight (minutes 3–6):**
   - [ ] Boss HP bar starts at **600 / 600** (solo HP — companions do not inflate boss HP).
   - [ ] Fight HUD shows **`P1 ... · Theo(NPC) 100 · Wren(NPC) 100`**.
   - [ ] Let yourself get knocked down once: confirm the fight does **not** end immediately, HUD shows **`Your crew is coming to revive you!`**, and Theo or Wren runs over to revive you at 50 HP.
   - [ ] Hold Charge (R2) near Theo or Wren: confirm they join your charge stack.
   - [ ] Verify you still do the bulk of the damage (companions cap at <= 35% of boss HP and cannot solo-kill the chicken).
4. **Recovery Errand (if defeated) -> Golden Rematch -> Seal 1 (minutes 6–20):**
   - [ ] Chef Geno's lesson routes you west (`Market -> Portland Street -> Southbridge Street`) with zero surprise gate ambushes along the way.
   - [ ] Miss Ramen exterior + interior tour completes cleanly; Collect (Square) returns to the Market.
   - [ ] Canal District -> Kettle Warden (Seal 1, 400 HP): winnable solo with Theo & Wren.

---

## Part B — Pure Solo Mode (Crew OFF) & Optional Second Wind

5. **Lobby toggle test:**
   - [ ] Uncheck **`Crew companions (Theo & Wren join solo)`**; start **New game**.
   - [ ] Outside/Inside Market: only June appears; counter dialogue reads **`You line up...`** and **`You look hungry...`** with zero `"you all"` / `"your party"` / phantom `COMPANION:` lines.
6. **Second Wind toggle test (optional):**
   - [ ] Leave Crew OFF, check **`Second wind (solo self-revive once per fight)`**, enter a fight, take a knockdown: confirm 3-second holdout then self-revive at 50 HP once per fight; second knockdown wipes cleanly.
7. **Late-game declinable ambush check (Seal 3+):**
   - [ ] After earning 3 seals, crossing an open gate offers an ambush prompt: pressing **Circle (Dodge)** slips past cleanly; pressing **Cross (Confirm)** starts the fight.

---

## Questions for Boss (2-minute debrief after playtest)

1. **Feel of Theo & Wren:** Do they feel helpful without stealing kills, or should their throw interval / 35% damage cap move up or down?
2. **Revive pacing:** Is Theo/Wren walking over and holding 1.5s to revive you fast enough in Phase 2/3, or did boss AoEs interrupt them too often?
3. **External monitor layout:** Does the desktop window / HUD readability on 1080p HDMI feel comfortable, or do you want a fullscreen toggle on external display?
4. **Pure Solo vs Crew default:** Are you happy keeping `Crew companions` ON by default for 1-player runs?
5. **Merge decision:** Ready to merge `play-solo-phase-0`..`play-solo-phase-4` into `game/main`?
