# Engineering and Medical Ramen: Design Proposal

**Status: PROPOSAL. NOT APPROVED. NOT DECIDED. NOT IMPLEMENTED.**

This document is prep only, written 2026-11-10 for milestone 15 (schedule
backlog 4). Nothing in it is a decision. Every design idea below is marked
PROPOSAL or OPEN QUESTION. Boss's word is required before any of it is built,
and before any of it is treated as canon. No code was changed to produce this
document, and no gameplay was implemented.

## 1. What already exists (verified in this repo copy, base main HEAD 10db7c0f)

There is no existing engineering-ramen or medical-ramen design document.
There is no `docs/design/` directory before this file. What exists instead is
a set of scattered, mostly implemented engineering-flavored pieces, plus a
medical-flavored quest that exists only as a registry row. Detail follows.

### 1.1 Engineering ramen: partially exists, in pieces

- **Technocopia NPCs** (`gameplay/technocopia.h:24-32`): four engineering and
  science NPCs already speak in the game. The Broth Optimizer ("Programmer,
  obsessed with efficiency. Excellent at coding, weak at defining what makes
  ramen good."), the Chemist ("Careful experimental researcher. Values
  repeatability and uncertainty; corrects unsupported claims."), the Embedded
  Engineer ("Builds sensors and control systems. Practical, resourceful,
  occasionally frustrated by hardware."), and the CFD Engineer ("Reduced-order
  models and offline CFD. Technically accurate, answers extremely narrow
  questions."). A fifth NPC, the Ramen Chef, collaborates with them and
  "understands flavor, texture, and customers." These NPCs are Tier 2 in the
  NPC memory system (`docs/narrative/npc_memory.md:18-19, 37-40`).
- **Perfect Pressure challenge** (Phase 4, `docs/gameplay_systems.md:79`,
  `docs/progression.md:159`): the engineers' pressure challenge (pressure
  1-3 atm, duration 5-20 min, power 1-5, broth 2-6 cups; quality 0-100,
  success at 70+) feeds the culinary loop. On success the player gains the
  Pressure Extraction technique, the Forged Iron Bowl, and **Pressure Broth**
  (ingredient index 27, `gameplay/ingredients.h`). Pressure Broth is a broth
  foundation with a wider heat band (75-97 instead of 80-95) and no combat
  build effect. The design note is explicit: "the engineers' model optimized
  energy, time, and cost and never asked whether anyone wanted to eat the
  result; the player cooks with it and the evaluation judges the taste."
- **Technocopia research ingredients** (`gameplay/ingredients.h`, indices
  20-21): Calibrated Tare (Technocopia pH analysis) and Precision Tare
  Blueprint (Technocopia pH of Happiness). These are engineering-flavored
  tares earned by research quests, not by leveling.
- **Ramen.exe** (`gameplay/technocopia.h:119`): a Technocopia quest chain
  (states 0 not started through 5 done, with chef-collaboration, technically
  perfect, and components endings). The embedded engineer remembers it
  afterward (`docs/narrative/npc_memory.md:137`).
- **Competition engineer score** (`gameplay/competition.h:6, 33`,
  `docs/gameplay_systems.md:83`): in the Phase 8 Last Bowl competition, the
  engineer score is Technique, and it is deliberately NOT objectively
  superior (weights 10/30/10, average below 17). A technique-maximizing bowl
  scores 55/65/55 and does not earn the highest praise; a balanced bowl and
  a human bowl do. This is an existing design stance: engineering precision
  is one valid lens on a bowl, not the best one.
- **The Lattice Bantam** (`docs/boss_catalog.md`, M4): a regional boss, "a
  chicken engineer in a machine-shop apron, obsessed with finite elements,
  load paths, and tolerance stack-up," at the machine shop on Norwich Street.
  Its attacks are Load-Bearing Error, Kinematic Chain, and Tolerance Stack.
  Engineering flavor already exists at boss scale.

### 1.2 Medical ramen: almost nothing exists

- **The Medicinal Bowl quest, registry row only** (`gameplay/quests.h:27`,
  `docs/narrative/quest_catalog.md:27`): quest 10, id `medicinal_bowl`,
  categories Sad and Happy, length Long, reward Antivenom Shoyu, status
  **Planned**. There is no quest design, no dialogue, no state machine, and
  no scene anywhere in the repo. The narrative validation tests
  (`tests/narrative_validation_tests.cpp`) only check that the registry row
  is internally consistent.
- **Antivenom Shoyu, data only** (`gameplay/soy.h:26`,
  `gameplay/quests.h:47-48`): "Poison never stacks past one dose", listed in
  `kQuestSoyNames` as the Medicinal Bowl reward. It is data only, not
  buyable or equipable until its quest arrives, and it must stay mechanically
  distinct from the 7 shop sauces (per `docs/narrative/quest_catalog.md`:
  Antivenom is poison resistance by equipment rules, not Garlic's halved
  tick rate).
- **Solo Bowl / Hospital Visitor** (`gameplay/hospital.h`, 81 lines;
  `docs/narrative/quest_catalog.md`, Quest 01): the only implemented
  hospital-adjacent content. A young man orders two bowls to go near the
  hospital ("Hospital ramen is no good."), then one day orders one bowl, with
  no explanation and no named outcome. Rules from the directive, in the
  header: do not announce that anyone died; do not let the player investigate
  hospital records; do not reward witnessing grief with combat power. The
  achievement is restrained: the words SOLO BOWL and nothing else. Save
  record RTSOLO 1. This is the tone precedent any medical ramen content
  would have to match.
- **No hospital area exists in the world.** A grep of `docs/world_map.md`,
  `docs/living_worcester.md`, `docs/world.md`, `docs/worcester-flavor.md`,
  and `docs/historical_worcester.md` finds no hospital, clinic, or medical
  location. The only hospital mention in world docs is a film-shoot note in
  `docs/broth_walkers.md:30` (Denholm and McKay, 484 Main St, used as "New
  York City Hospital" in a production), which is not a game location.

### 1.3 Prior decisions that bind this proposal

These are recorded decisions, not suggestions. Any proposal below that
conflicts with them needs Boss to overturn the earlier decision explicitly.

- **Medical stories were deliberately not implemented in the opening pass.**
  `docs/narrative_canon.md:32`: "Winter romance, fortune teller, university,
  piracy and medical/holistic/divination stories were deliberately not
  implemented in this pass." Repeated at lines 42 and 61. `docs/agent_handoff.md:57`
  and `:137`, and `docs/development_status.md:33` and `:45`, record the same
  scope line: "no ... medical storyline" / "no ... medical arc".
- **Medical/pharmaceutical/holistic ramen are fictional, not advice.**
  `docs/narrative_canon.md:12`. And line 64: "Academic/engineering ramen,
  recipe piracy and fictional medical/pharmaceutical/holistic ramen remain
  future content. Do not run full CFD in gameplay without a demonstrated need
  or present fictional treatment as real advice."
- **No new enforcement from side quests.** `docs/narrative/quest_catalog.md`:
  "no side quest invents new enforcement. Chickens enforce four or more
  ajitama on a single bowl, nothing else."
- **No Domain unlock from quests.** Same source: Domain Expansion was
  unlocked by Boss on 2026-11-07 via Ramen Convergence (M10), the only Domain
  unlock call site.

## 2. The cooking system this proposal must fit (verified)

- **Stages** (`gameplay/cooking.h:18-44, 124`): the cooking modal runs
  Broth, Noodles, Heat, Tare, Assembly, Done. The directive describes it as
  four stages (broth selection, noodle preparation, tare/seasoning,
  assembly) with Heat as the one live mechanic between Noodles and Tare
  (hold Confirm to heat, release to cool; doneness rises only in the band
  80-95, scorch above 95, doneness 100 advances). Any new ramen content
  should reuse these stages, not add a new modal.
- **Evaluation** (`gameplay/cooking.h`): five axes, each 0-100, overall the
  mean: TEXTURE, BALANCE, TEMPERATURE, COMPOSITION, TECHNIQUE. There is no
  globally optimal recipe: every broth reaches the same ceiling through a
  different harmonious tare pairing, and a non-harmonious pairing still cooks
  a good bowl. "Taste is not presented as science: the numbers are the
  cook's judgment of technique and balance, not a measurement of flavor."
  That sentence is a hard constraint on engineering ramen: precision
  instruments can inform the cook, they cannot replace the cook's judgment.
- **Ingredients** (`gameplay/ingredients.h`): 29 ingredients, indices 0-28,
  ids append-only, `ownedIngredients` bitmask in loadouts
  (`gameplay/bowl_builder.h:25`). New ingredients append at index 29 and
  later; existing indices never move, so save bitmasks stay valid. Current
  groups: tares, aroma oils, toppings, broths (indices 22-27, including
  Pressure Broth at 27), noodles (indices 16-19), Technocopia tares
  (indices 20-21), Emperor Chashu (index 28, culinary trophy, no combat
  effect).
- **Progression** (`gameplay/levels.h:29`, `docs/progression.md:18-19`,
  `gameplay/cooking.h:50`, `gameplay/session.h:1181-1184`): max level 50,
  cumulative XP 122,500. First bowl with each broth foundation pays 25 XP
  once, via the RTCOOK mask (currently 6 bits, 0-63, bounded first-bowl total
  150, provisional pending the content-budget doc). Cooking consumes no
  loadout ingredients and no tickets; the counter pantry supplies the pot.
  Rewards are one-time milestones, never repeatable farms.
- **Save records** (`gameplay/cooking.h:328-335`, `gameplay/session.h:693`,
  `gameplay/hospital.h`): RTCOOK 1, RTQUEST 1, RTSOLO 1, RTPROGRESS 3, all
  with `mealHash` integrity and transactional rejection of corrupt records.
  Any new persistent state needs either a new record (same pattern) or a
  version bump with migration. No save-format change without a migration
  decision from Boss.

## 3. Proposal: engineering ramen (PROPOSAL, needs Boss's word)

### 3.1 Concept (PROPOSAL)

Engineering ramen means: ramen approached as a system to measure, model, and
tune, by people who love the craft enough to argue about it. The existing
Technocopia cast already embodies this. The proposal is to extend that cast
and their tools into the cooking loop, not to add a separate engineering game
mode.

Concretely, and all PROPOSAL:

- **A Technocopia cooking extension, not a new area.** The engineers already
  have a research floor and a ramen chef collaborator. New engineering ramen
  content would live there and at the Steam Lantern counter, reusing the
  existing cooking modal.
- **Measurement as flavor, not as truth.** PROPOSAL: the engineers offer
  instruments (a pH reading, a temperature log, a tolerance-style checklist)
  that surface as extra text in the cooking modal, for example a pH number
  next to a tare choice, or a heat-band readout during the Heat stage. The
  evaluation axes stay the cook's judgment; no instrument changes a score.
  This follows the existing stance that the engineer score (Technique) is
  not objectively superior, and the cooking.h rule that taste is not
  presented as science.
- **Candidate new ingredients (PROPOSAL, names not decided):** appended at
  indices 29+, following the Technocopia precedent (indices 20-21) and the
  Pressure Broth precedent (index 27, culinary effect only, no combat stat).
  Candidates to be chosen or rejected by Boss: a calibrated broth foundation
  with a wider or differently shaped heat band (like Pressure Broth's 75-97);
  a tolerance tare that forgives a slightly off pairing; a sensor topping
  that reports the heat band state in text. Any combat build effect would
  need its own decision; the default proposal is culinary-only effects, in
  line with Pressure Broth and Emperor Chashu.
- **Candidate quest shape (PROPOSAL):** a short Technocopia research quest
  in the style of Ramen.exe: the engineers ask the player to cook the same
  broth three ways and record what changes, then the chef settles the
  argument by taste. Reward would be a new ingredient or a technique, never
  a Domain unlock and never a new enforcement rule. Whether this is a new
  quest or an extension of the existing Technocopia quests is an open
  question for Boss.

### 3.2 What engineering ramen is NOT (PROPOSAL boundary)

- Not full CFD in gameplay. Canon already forbids it without a demonstrated
  need (`docs/narrative_canon.md:64`).
- Not a second cooking system. One modal, one evaluation, one ingredient
  catalog.
- Not a claim that the optimized bowl is the best bowl. The competition
  already decided this: Technique is one lens, not the winner.

## 4. Proposal: medical ramen (PROPOSAL, needs Boss's word)

### 4.1 Concept (PROPOSAL)

Medical ramen means: ramen as comfort for people adjacent to illness and
care, in the restrained register Solo Bowl already established. It does NOT
mean ramen as treatment, cure, or advice. Canon is explicit
(`docs/narrative_canon.md:12`): medical/pharmaceutical/holistic ramen are
fictional, not advice. Any design that reads as a health claim is out.

Concretely, and all PROPOSAL:

- **The Medicinal Bowl quest, designed at last (PROPOSAL).** The registry
  row already fixes the frame: Sad and Happy, Long, reward Antivenom Shoyu
  (`gameplay/quests.h:27`). PROPOSAL sketch, to be approved or replaced:
  a hospital worker (night-shift nurse, orderly, or visitor; NPC undecided,
  see open questions) asks for a bowl that is gentle, warm, and easy to eat
  after a long shift, or a bowl to carry to someone. The quest would be
  about showing up repeatedly, like Solo Bowl's counter-visit clock, and
  about the cook learning what "gentle" means as a cooking judgment (soft
  texture target, warm temperature, balanced tare, no chili heat), not about
  any ingredient having a medical property. The Antivenom Shoyu reward stays
  as data defines it: poison resistance in combat, a game mechanic with a
  fictional name, not a medical claim.
- **Tone rules carried over from Solo Bowl (PROPOSAL, following existing
  directive):** do not name any illness, patient, or outcome; do not let the
  player investigate hospital records; do not reward witnessing grief or
  exhaustion with combat power (the Antivenom Shoyu is a quest reward for
  completing the cooking task, not a reward for witnessing suffering, and
  that distinction should be explicit in the quest text if Boss approves
  this shape); the achievement, if any, stays restrained.
- **No hospital area by default (PROPOSAL).** The hospital stays offscreen,
  as it is in Solo Bowl ("near the hospital", never entered). A hospital
  interior or a named Worcester hospital would be a separate, larger
  decision. Real Worcester hospitals (UMass Memorial, Saint Vincent) are
  real institutions; using a real name for a fictional ramen quest needs
  Boss's explicit word, and the default proposal is to keep the hospital
  unnamed, matching Solo Bowl.
- **Candidate ingredients (PROPOSAL, names not decided):** appended at
  indices 29+, culinary-only, for example a gentle broth foundation or a
  soft noodle preparation tied to the quest. No ingredient may carry a
  medical effect description. Effect text would be cooking text (heat band,
  texture) or combat text in the existing fictional style, never a health
  claim.

### 4.2 What medical ramen is NOT (PROPOSAL boundary)

- Not medical advice, not a health claim, not a depiction of treatment.
  Any line that could be read as advice gets cut.
- Not a medical storyline in the sense the opening pass excluded. This
  proposal asks Boss to revisit that exclusion for one quest, not to lift it
  wholesale. If Boss says no, the Medicinal Bowl stays a registry row and
  this section is dead.
- Not an investigation. No hospital records, no patient, no outcome, no
  reveal.

## 5. Constraints both halves share

- **Offline-first.** No network, no lookup, no external data. All content
  is authored text and data in the repo.
- **No save-format change without a migration decision.** New quest state
  goes in RTQUEST (existing quest log) or a new record in the established
  pattern. New ingredients append to the bitmask. The RTCOOK first-bowl
  milestone mask grows only by Boss-approved decision, with the bounded XP
  total recomputed (currently 150 provisional).
- **Recognizable Worcester.** Technocopia, Norwich Street, the Steam Lantern
  counter, and the existing areas are the setting. New locations, if any,
  should be real Worcester places or clearly fictional ones, and Boss
  decides which.
- **No new enforcement, no Domain unlock, no combat power for witnessing
  suffering.** Existing rules, restated above.
- **No em dashes in authored game text or docs.** House style.
- **Scope: design and prep only.** This document authorizes no code, no
  dialogue, no ingredients, and no quest implementation.

## 6. Open questions for Boss

1. **Medical scope:** should the opening-pass exclusion of medical stories
   be revisited for the Medicinal Bowl alone, or does it stand? If it stands,
   section 4 is dead and the quest stays Planned.
2. **Medicinal Bowl NPC:** who asks for the bowl? A night-shift hospital
   worker, the Solo Bowl visitor returning, a new NPC, or someone else?
   And which area do they appear in?
3. **Medicinal Bowl shape:** quest (RTQUEST stages, Long, Antivenom Shoyu
   as already registered) or free-play content (a repeatable gentle-bowl
   request with no quest log entry and no soy reward)? The registry row
   assumes quest; free-play would need the row revisited.
4. **Reward:** is Antivenom Shoyu ("Poison never stacks past one dose")
   still the right reward for the Medicinal Bowl, or should the reward
   change? It is currently data only and must stay mechanically distinct
   from the shop sauces.
5. **Hospital naming:** does the hospital stay unnamed (Solo Bowl
   precedent), get a fictional name, or reference a real Worcester hospital?
   Default proposal is unnamed.
6. **Engineering ramen shape:** a new short Technocopia quest, an extension
   of Ramen.exe / the pH quests, or free-play instrument text in the cooking
   modal with no quest at all?
7. **New ingredients:** approve in principle appending culinary-only
   ingredients at indices 29+ for these themes, or keep the catalog at 29
   until a specific quest needs one? Candidate names in sections 3.1 and
   4.1 are placeholders, not decisions.
8. **Instruments in the cooking modal:** should the engineers' readings
   (pH, temperature log) appear as extra text during cooking, or stay in
   dialogue only? Any modal text change is a UI decision.
9. **Tone check on medical content:** is the Solo Bowl restraint rule set
   (no named illness, no records, no outcome, no combat power for
   witnessing) the right rule set for the Medicinal Bowl, or should it be
   stricter or looser?
10. **Priority:** is this content for the current milestone arc at all, or
    backlog after the visual re-haul? No implementation starts until Boss
    names the milestone.

## 7. Risks

- **Health-claim risk.** Any medical ramen line can be misread as advice,
  in game or out of it. Mitigation is the canon rule (fictional, not
  advice), the Solo Bowl restraint rules, and a text review pass before any
  dialogue ships. Residual risk: a player still reads a fictional comfort
  bowl as a recommendation. State it once here; do not repeat it in the
  quest text.
- **Tone risk.** Solo Bowl works because it withholds explanation. A
  Medicinal Bowl that explains too much, names an illness, or resolves a
  stranger's suffering with a bowl would break the register and trivialize
  the subject. The quest design must be reviewed against the Solo Bowl
  header rules line by line.
- **Scope creep risk.** Engineering ramen can easily become a second
  cooking system (instruments, models, optimization scores). The guardrail
  is one modal, one evaluation, culinary-only ingredient effects, and no
  full CFD.
- **Save-compat risk.** New ingredients and new quest state are safe only
  if appended (bitmask) and versioned (new record or RTQUEST scratch use).
  Any reordering or reuse of an index corrupts old saves. The append-only
  rule in `gameplay/ingredients.h` is the control.
- **XP budget risk.** Each new broth foundation that pays a first-bowl
  milestone adds 25 XP to the bounded total (currently 150 provisional).
  The content-budget doc is still pending; new broth milestones need its
  number updated, not silently extended.
- **Prior-decision risk.** The medical exclusion was a deliberate decision
  recorded in four places (see section 1.3). Building medical content
  without Boss explicitly revisiting it would contradict the canon doc.
  This proposal does not do that; it asks.

## 8. Suggested next steps (prep only, after Boss answers)

1. Boss answers the open questions in section 6, especially 1, 3, and 10.
2. If medical scope is approved, draft the Medicinal Bowl quest beat by
   beat (visits, choices, endings) in the Solo Bowl register, for review
   before any code.
3. If engineering scope is approved, name the candidate ingredients and
   decide quest vs free-play, then draft the Technocopia dialogue.
4. Update the content-budget XP total if any new broth milestone is added.
5. Only then: implementation as a separate milestone, with host tests and
   the narrative validation suite extended to cover the new quest.
