# PLAY-SOLO-1 Phase 2: Solo First-Ten-Minutes Acceptance Script

- **Target pacing (D-6):** 15–25 minutes for a first-time solo human player to clear the opening, Recovery errand (if defeated), rematch, and **Seal 1 (Kettle Warden)**.
- **Controller:** 1 DualSense (or 1 virtual HID pad) connected as Player 1 (June).
- **Decisions applied:** D-4 (no solo open-gate ambushes before Seal 3; decline prompt via Circle/Dodge thereafter), D-5 (`BlizzardBroody` in `AreaId::ElmPark`, `BrothBroker` in `AreaId::ShrewsburyStreet`), D-7 (opening loss path reads as intended), evening NPC roster extended past 18:00 (`Geno` 24h, `Mara` 08–22, `Okafor` 10–21, `Dev` 09–23, `Priya` 11–22).

---

## Numbered Steps & Expected Screen Text

### A. Opening (Minutes 0–3)
1. **Lobby (1 pad connected, press X to join P1):**
   - Expected heading: `Solo play ready (press X on another controller to join)` (never `"Gather your party"`).
   - Expected slot row: `Player 1: Ready`.
   - Action: Select **New game** → confirm **Start new game**.
2. **Arrival Story (3 pages, optional Moves Practice offer):**
   - Expected page 1: `You came for lunch.` + `New here? Press Circle for moves practice, or press X to start lunch.`
   - Expected page 2: `The lunch rush.`
   - Expected page 3: `Follow the steam.` + `Beyond lunch, fourteen seal holders wait across Worcester...`
   - Action: Press **X** (Confirm) to advance each page (or press **Circle** to run the 20-lesson solo-true Moves Practice).
3. **Outside Market (`160 GREEN STREET`):**
   - Expected banner: `160 GREEN STREET | Walk through the lit center doorway.`
   - Action: Walk north through the lit center doorway.
4. **Inside Market (`KURU KURU RAMEN`):**
   - Expected banner: `Find the north ramen counter.` → near counter: `KURU KURU RAMEN` / `Press X to order one bowl.`
   - Action: Walk to the north counter and press **X**.
5. **Counter Dialogue (9 lines, party-true solo address):**
   - Line 1: `WORCESTER PUBLIC MARKET: You step up to a ramen counter inside the market. Steam, shoyu and sesame hang in the air.` *(never `"Your party lines up"`)*
   - Line 4: `COUNTER COOK: You look hungry. Make that two ajitama.` *(never `"You all look hungry"`)*
   - Lines 2 & 5: Pick any bowl / response; the cook locks **FOUR AJITAMA**.
6. **Entrance & Fourth Egg QTE (skippable via 1s R2 hold):**
   - Expected banner: `THE MARKET GOES QUIET` → `THE GOLDEN CHICKEN` → `DODGE!` QTE prompt.
   - Action: Press **Circle** on the prompt to avoid the opening 20-damage hit (or hold **R2** for 1 s to skip the entrance).
7. **Opening Golden Chicken Fight (3 × 600 HP):**
   - Expected HUD: `The Golden Chicken — Phase I 600 / 600`, solo player status (plus Crew companions when Crew is ON in Phase 3).

### B. Branch 1 — On Opening Defeat (Expected First-Timer Path, Minutes 3–12)
8. **Chef Geno's Recovery Lesson:**
   - Expected screen: `Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen): Lesson` / `You're cooked` / `Losing the first Golden Chicken is expected. Level up, then come back. The errand, your first cook and serving Mabel pay 100 XP, enough for Level 2.` / `Take the west gate to Portland Street, then the south gate to Southbridge Street.`
   - Action: Wait for the lesson beat to arm, release buttons, press **X** to enter Market exploration.
9. **Unguarded Recovery Route (`Market → Portland Street → Southbridge Street`):**
   - Expected guide head in Market: `Next: The errand: finish the tour at Miss Ramen on Southbridge Street. Take the west gate.`
   - Action: Walk to west gate, press **X** → arrives on `Portland Street` (unguarded, 0 ambushes).
   - Expected guide head on Portland Street: `Next: The errand: finish the tour at Miss Ramen on Southbridge Street. Take the south gate via Green Street and Franklin Street.`
   - Action: Walk to south gate, press **X** → arrives on `Southbridge Street` (unguarded, 0 ambushes).
10. **Miss Ramen Tour (`Southbridge Street`, west side `(-5, -2)`):**
    - Expected guide: `Outside examines left: 5 of 5.` → press **X** five times (step 4 shows solo closing line, never `COMPANION:`).
    - Expected guide: `Tour beats left inside: 5 of 5.` → press **X** five times (awards 50 XP, clears `stayInAreaReason`, step 4 shows solo closing line).
11. **Return to Market & Rematch Prep:**
    - Expected guide: `Next: The errand is done. Press Square (Collect) to return to the Market, then open the Bowl Builder at the ramen counter... First cook 25 XP and Mabel's first service 25 XP reach Level 2.`
    - Action: Press **Square** (Collect) → `You return to the Worcester Public Market.` *(never `"The party returns"`)*; open counter (**Square**), cook first Chintan bowl (+25 XP), serve Mabel (+25 XP → Level 2), eat until Satisfied, and choose `"Challenge the Golden Chicken again"`.

### C. Branch 2 — On Opening Victory → Seal 1 (Minutes 12–20)
12. **First Seal Objective (`Kettle Warden`, Canal District):**
    - Expected guide head in Market: `Next: A seal holder waits in Canal District. Seals 0/14. Take the east gate.`
    - Action: Cross the unguarded Market east gate into `Canal District` (0 ambushes).
13. **Challenge Kettle Warden (`Canal District`, pressure house `(5, -2)`):**
    - Expected guide: `Next: A seal holder waits at the pressure house, here in the Canal District. Seals 0/14. Walk to the pressure house and press Confirm to challenge it.`
    - Action: Walk to `(5, -2)`, press **X** → `The Kettle Warden: Step off the pressure line, cook!...` (solo) or `cooks!` (with crew).
    - Defeating Kettle Warden awards Seal 1/14 and opens `Harding Street Pressure Kettle`.
