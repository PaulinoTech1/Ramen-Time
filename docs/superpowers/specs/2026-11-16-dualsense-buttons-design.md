# DualSense buttons — design

Date: 2026-11-16. Source: Boss's RT_2 play-tests and the button conversation of the same day.

## Why
The game is meant to be played on a PS5 controller. Boss wants every button used, but no ability should feel "thrown on there just because there is a button". Each new button has to deepen something the game already has: soy sauces, cooking, guard, co-op, aiming at the boss. Boss reached for R3 in a boss fight and nothing happened, so lock-on comes first.

## Decided by Boss
- **R3:** lock onto the boss.
- **L3:** taunt, which draws the boss's attention.
- **L2:** hold to aim in fights; Explore outside fights.
- **D-pad = items, with no HUD.** The chosen item pops up as an icon over the player's head.
  - Left, up and right swap between three slotted soy sauces, freely, mid-fight (option C).
  - Down drinks a to-go bowl: the ramen cooked at the counter, healing plus a short boost scaled by cook quality, one per fight.
- **Create:** hide/show the text. This is built already; a fault on the device is being diagnosed separately (`RamenInput` log).
- **Touchpad:** left as it is for now. The sauce-loadout swipe was dropped because the D-pad covers sauces.

## Goals
- Each new action works in every boss fight: the opening Golden Chicken, the rematches and every regional boss.
- Every new action shows its state in the world: on the boss, at the player's feet or over their head. There is no corner HUD.
- Up to 12 players, all independent.

## Non-goals and anti-goals
- No new HUD panels or meters.
- No button doing two unrelated things in the same context. L2 aims only in fights and explores only outside them.
- No change to boss damage or difficulty, other than what the new tools let a player do.
- Must not break remapping. Every new action goes into `MappingProfile.ACTIONS` with a DualSense default, so a player can rebind it like the others.

## Constraints (from the code)
- **Java to native packing:** Java packs 11 floats per player (`GameActivity` `pending[p*11+k]`). `native.cpp:1445` unpacks them into `ramen::Input`. New inputs mean growing that stride and the `Input` struct together, pinned by a host test of the packing contract (`jni_contract.h`).
- **Sauces:** the active sauce reaches the fight each step through `arena.soy[i]=progress.combatSoy(i)` (session.h, near line 3607). A mid-fight swap therefore only has to change which sauce `combatSoy` returns.
- **Bosses:** about 20 boss files (`gameplay/bosses/*.h`) each pick targets with their own "nearest player" logic (golden_chicken.h line 323 rotates targets). A taunt has to reach all of them through one shared helper.
- **Cooking:** a finished bowl already has `BowlEvaluation::overall` (0–100) and a grade (cooking.h line 102).
- **Saves:** sauce slots and to-go bowls are new saved state, so the save format needs a migration (`save_migration.h`). Old saves load with slots = {the currently equipped sauce, none, none} and 0 bowls.
- **Antidote:** an existing consumable. It is used with Guard plus Confirm and bought at the counter (`restaurant.h`). It stays as it is.

## Approaches considered (how to ship it)
- **A. Three builds, in Boss's priority order (chosen).**
  1. R3 lock-on and L2 aim.
  2. D-pad sauces and the to-go bowl.
  3. L3 taunt.

  Each is installed on the Pixel for a play check before the next. R3 lands first, and each build is small enough to test properly.
- B. One build with everything. It takes longer before Boss can feel anything, and one problem blocks the lot.
- C. Do the taunt early. It touches all ~20 bosses, which makes it the riskiest piece, and it isn't what Boss reached for.

## Design

### Build 1: R3 lock-on and L2 aim
- **R3 (`KEYCODE_BUTTON_THUMBR`, new action "Lock on")** toggles lock-on for that player during a fight. Outside fights it does nothing.
- **While locked:**
  - the player's aim points at the boss's centre every tick;
  - pushing the right stick past 0.5 overrides the lock for that tick, so manual aim always wins;
  - throws and charged throws use the locked aim.
- **Shown in the world:** a thin ring under the boss in the locked player's colour. Several players' rings stack as concentric rings.
- **Lock clears** when the fight ends, when the player is downed, or when R3 is pressed again.
- **L2 (`AXIS_LTRIGGER`, the existing "Explore" binding)** is context-dependent:
  - in a fight, holding it past half travel is Aim: walk speed ×0.5 and a short dotted line on the ground from the player along their aim, ending at the landing point of an uncharged throw;
  - outside fights it keeps Explore.
- **Tests:**
  - lock sets the aim toward the boss, and the stick overrides it;
  - lock clears on fight end and on being downed;
  - aim-hold halves walk speed only in fights;
  - the dotted line's end matches the throw range;
  - the 12-player packing round-trips.

### Build 2: D-pad sauces and the to-go bowl
- **Sauce rack.** Each player has three sauce slots (left, up, right).
  - **Filling it:** in the soy shop, pressing D-pad left, up or right while an owned sauce is highlighted puts it in that slot. Confirm still buys or equips as today, and equipping also fills the first slot.
  - **Swapping mid-fight:** D-pad left, up or right switches the active sauce after a 0.5-second pour, during which the player can't throw. Pressing the active slot again does nothing.
  - **Icon:** the sauce's icon (a small bottle in that sauce's colour) pops up over the player's head for 2 seconds after each swap, then disappears. This is the no-HUD item display Boss asked for.
- **To-go bowl.**
  - **Getting one:** finishing a cooked bowl at the counter gives the cooking player one to-go bowl (most they can carry: 1).
  - **Drinking it:** D-pad down drinks it mid-fight. That heals `10 + overall/4` HP (10–35) and gives 8 seconds of 15% less boss damage when `overall` is 70 or more.
  - **Icon:** a small bowl icon pops up over the head for 2 seconds.
  - **No bowl:** pressing down with no bowl shows a crossed-out bowl icon for 1 second and nothing else happens.
- **Saving:** the slots and bowl count are saved per player (save migration as above).
- **Tests:**
  - slot assignment in the shop;
  - a swap changes `combatSoy` after 30 ticks, with no throws in between;
  - the bowl heals per quality and the 70 threshold applies;
  - you can't drink without a bowl;
  - the icon timers;
  - old saves migrate.

### Build 3: L3 taunt
- **L3 (`KEYCODE_BUTTON_THUMBL`, new action "Taunt")** in a fight bangs a ladle. For 4 seconds the boss treats the taunting player as its preferred target, with a 15-second cooldown per player.
- **One helper decides.** A single shared helper, `bossPreferredTarget(const Arena&, int defaultTarget)`, returns the taunter when a taunt is live and the taunter is alive and within the arena; otherwise it returns the default. Every boss's existing target pick calls it, so each keeps its own logic for everything else.
- **Shown in the world:** a short ladle-bang burst over the taunter's head when it starts, and a small "!" over the boss pointing at the taunter while the taunt lasts.
- **Tests:**
  - with a taunt live, every boss targets the taunter;
  - the cooldown works;
  - a downed taunter releases the taunt;
  - no taunt means boss behaviour is byte-identical, using the existing boss test suites plus the `HOST_BENCH_CHECKSUM`, which must not change when no one taunts.

## Left to the builder (my calls; Boss may override)
- Ring, line and icon sizes and colours.
- The pour time (0.5 s), icon time (2 s), taunt time and cooldown (4 s / 15 s), and the bowl formula. All are constants in one place for tuning after Boss plays.
- Which `Input` fields carry the new buttons. Proposed: `lockToggle` (edge), `aimHold` (held), `taunt` (edge), `item` (0 none, 1 left, 2 up, 3 right, 4 down, edge).
- The DualSense defaults: Lock on = R3, Taunt = L3, Sauce L/U/R and Bowl = D-pad. Like every other action, they can be remapped in the Controllers screen.
