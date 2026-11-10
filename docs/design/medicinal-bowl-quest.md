# The Medicinal Bowl: Quest Design Proposal

**Status: PROPOSAL. NOT APPROVED. NOT DECIDED. NOT IMPLEMENTED.**

This document is prep only, written 2026-11-10 for milestone 15 (schedule
backlog 4, worker d04). Nothing in it is a decision. Every design idea below
is marked PROPOSAL or OPEN QUESTION. Boss's word is required before any of
it is built, and before any of it is treated as canon. No code was changed
to produce this document, and no gameplay was implemented.

It builds on b05's `docs/design/engineering-medical-ramen.md` (read-only,
worker b05 copy) and details the Medicinal Bowl quest specifically. It also
corrects one b05 finding: see section 2.

Base: main HEAD 10db7c0f. All line references below are to this repo copy
(`~/workspace/ramen-time-workers/d04`).

## 1. What already exists (verified in this repo copy)

### 1.1 The registry row

- **Quest 10, id `medicinal_bowl`** (`gameplay/quests.h:27`,
  `docs/narrative/quest_catalog.md:27`): title The Medicinal Bowl,
  categories Sad and Happy, length Long, soy reward Antivenom Shoyu,
  achievement none, status **Planned** in the catalog.
- The registry is the source of truth for quest data. The catalog doc is
  the human-readable copy; where they disagree, the header wins.

### 1.2 The quest is already authored as data (see section 2)

- **Story quest 9** (`gameplay/story_quests.h`, the `{9, ...}` entry):
  trigger Counter, NPC "The lab researcher", two beats, three branch
  options, Antivenom Shoyu as the reward on two of the three options.
- **It is wired into the session** (`gameplay/session.h:1112, 1902`):
  `storySync` discovers and activates Counter quests on counter visits,
  and `storyStep` runs a pending Counter choice. The generic story engine
  drives it; there is no hand-built state machine for this quest.
- **Validation covers it** (`tests/narrative_validation_tests.cpp:112`):
  quest 9 is listed among the reward quests checked for internal
  consistency (every referenced quest, soy, achievement, bowl, ingredient,
  and technique exists; every quest sauce is obtainable; no Domain unlock).

### 1.3 The reward data

- **Antivenom Shoyu** (`gameplay/soy.h:26`): "Poison never stacks past
  one dose", quest sauce ordinal 10, price 0, granted by "The Medicinal
  Bowl". It is data only until its quest grants it; it is never bought.
- **Mechanically distinct from the shop sauces** (`gameplay/quests.h:47-48`,
  `docs/narrative/quest_catalog.md:75`): Antivenom is poison resistance
  by equipment rules, not Garlic's halved tick rate. Black Garlic Shoyu
  (`gameplay/soy.h:24`) reads "Poison hurts half as often; teammate
  infection remains possible". Antivenom caps poison at one dose instead.

### 1.4 The tone precedent: Solo Bowl

- **Solo Bowl** (`gameplay/hospital.h`, 81 lines; quest 1, Done
  2026-11-07): a young man orders two bowls to go near the hospital
  ("Hospital ramen is no good."), then one day orders one bowl, with no
  explanation and no named outcome. Counter visits are the story clock.
  Rules from the directive, in the header: do not announce that anyone
  died; do not let the player investigate hospital records; do not reward
  witnessing grief with combat power. The achievement is restrained: the
  words SOLO BOWL and nothing else. No music, no large reward, no soy
  sauce. Save record RTSOLO 1. This is the tone precedent for any
  hospital-adjacent content, including this quest.
- **No hospital area exists in the world.** A grep of
  `docs/world_map.md` and `docs/living_worcester.md` finds no hospital,
  clinic, or medical location. The only hospital mention in world docs is
  a film-shoot note in `docs/broth_walkers.md:30` (Denholm and McKay,
  484 Main St, used as "New York City Hospital" in a production), which
  is not a game location.

### 1.5 The canon constraints that bind this proposal

These are recorded decisions, not suggestions. Any proposal below that
conflicts with them needs Boss to overturn the earlier decision explicitly.

- **Medical stories were deliberately not implemented in the opening pass.**
  `docs/narrative_canon.md:32`: "Winter romance, fortune teller,
  university, piracy and medical/holistic/divination stories were
  deliberately not implemented in this pass." Repeated at lines 42 and 61.
  `docs/agent_handoff.md:57` and `:137`, and
  `docs/development_status.md:33` and `:45`, record the same scope line:
  "no ... medical storyline" / "no ... medical arc".
- **Medical/pharmaceutical/holistic ramen are fictional, not advice.**
  `docs/narrative_canon.md:12`. And line 64: "Academic/engineering ramen,
  recipe piracy and fictional medical/pharmaceutical/holistic ramen remain
  future content. Do not run full CFD in gameplay without a demonstrated
  need or present fictional treatment as real advice."
- **No new enforcement from side quests.**
  `docs/narrative/quest_catalog.md`: "no side quest invents new
  enforcement. Chickens enforce four or more ajitama on a single bowl,
  nothing else."
- **No Domain unlock from quests.** Same source: Domain Expansion was
  unlocked by Boss on 2026-11-07 via Ramen Convergence (M10), the only
  Domain unlock call site.
- **A reward is never combat power for witnessing suffering.**
  `gameplay/story_quests.h` header: "the sauce rewards here are for a
  distinct gameplay or culinary achievement (the experiment, the debate
  victory, the delivery, the performance)."

## 2. Correction to b05 (verified, not a proposal)

b05 section 1.2 states of the Medicinal Bowl: "There is no quest design,
no dialogue, no state machine, and no scene anywhere in the repo. The
narrative validation tests only check that the registry row is internally
consistent."

That is not accurate for the data-driven layer. A quest design and dialogue
already exist, authored as data in `gameplay/story_quests.h` (quest 9),
wired through the generic story engine, and covered by the narrative
validation suite. What is true in b05's statement:

- There is no hand-built state machine for this quest (unlike Solo Bowl's
  `gameplay/hospital.h`).
- There is no cooking step, no hospital scene, and no hospital area.
- The catalog still lists the quest as Planned.

The full authored content, quoted in paraphrase so this doc stays a design
record rather than a second copy of the code (exact text lives in
`gameplay/story_quests.h`, quest 9 entry):

- **Beat 1, counter visit 10:** "A researcher from the medical school is
  at the counter with a stack of papers. She is studying whether ramen
  ingredients have measurable effects. She is careful about every word."
- **Beat 2, counter visit 11:** "Her results are modest: a warm meal, a
  calm hour, a measurable drop in stress. A colleague has published larger
  claims. The colleague's data is, she says carefully, 'optimistic.'"
- **Branch, counter visit 12:** three options.
  - "Responsible science", ending Happy (1): she publishes the modest
    results, with all the caveats attached. A small lab cites them. She
    gives you a bottle of Antivenom Shoyu, developed from the careful
    work, with the warning printed on the label. Reward: Antivenom Shoyu.
  - "The fraud is exposed", ending Sad (2): the colleague's data does not
    hold. The lab loses its funding, and the researcher loses her
    collaborator. She keeps the careful work. It is not enough, and it is
    everything. Reward: none.
  - "Inconclusive", ending Ambiguous (3): the results stay inconclusive.
    She keeps studying. The bottle she gives you is labeled with a
    question mark and a date. 'For the work,' she says. 'Not the answer.'
    Reward: Antivenom Shoyu.

Consequence for this proposal: the design work here is not to invent the
quest from nothing. It is to (a) record what is already authored, (b) check
it against the Solo Bowl restraint rules and the canon exclusion, (c)
propose the gaps that remain (cooking step, fiction notice, catalog status,
NPC identity), and (d) ask Boss the questions that decide whether any of
it stands. If Boss rejects the authored shape, the quest 9 data entry is
what gets revised or removed, not a blank page.

## 3. Quest structure, in existing quest-system terms

All of this section is verified existing structure, except where marked
PROPOSAL. Terms are the ones the codebase already uses.

| Element | Value (verified) |
|---|---|
| Registry index | 9 (quest 10 in 1-based catalog numbering) |
| Quest id | `medicinal_bowl` |
| Title | The Medicinal Bowl |
| Categories | Sad, Happy (`kQuestSad \| kQuestHappy`) |
| Length | Long |
| Soy reward | Antivenom Shoyu (on 2 of 3 branch options, not on all) |
| Achievement | None (registry field empty; no achievement is granted) |
| Engine | Data-driven story quest (`kStoryQuests`, `gameplay/story_quests.h`) |
| Trigger | Counter (`StoryTrigger::Counter`) |
| Clock | Counter visits (`story.visits`); visits are the established time unit, as in Solo Bowl and the winter romance |
| Discovery | `storySync` on counter visit 10 (`beats[0].minVisits`): `discover(9)` then `activate(9)`; QuestLog stage 0 to 1 to 2 |
| Beat 1 | Counter visit 10 (researcher introduced) |
| Beat 2 | Counter visit 11 (modest results; colleague's optimistic claims) |
| Branch | Counter visit 12 (`storyBranchClock` = last beat visit + 1); branch stays open until the player chooses |
| Choice | `storyChoose`: records `choices[9]`, `chosenAt[9]`, completes with the option's ending code (1 Happy, 2 Sad, 3 Ambiguous); forward-only stage 2 to 3 |
| Result text | Shown on the next counter visit after the choice (`chosenAt + 1`) |
| Reward grant | `storyChoose` calls `progress.grantSoy(Antivenom)` when the chosen option names it; the `choices[9] != 0` guard makes the grant once-only |
| Persistence | RTQUEST 2 (`gameplay/quests.h`): stages, endings, achievements, choices, marks, chosenAt, all under `mealHash` integrity with transactional rejection of corrupt records. No new save record is needed for this quest as authored. No RTSOLO-style record exists for it, and none is proposed as required. |
| No cooking step | The quest as authored is dialogue and choice only. It does not open the cooking modal, unlike the restaurant (quest 15), competition (quest 23), and late-night (quest 13) modal chains. See section 8 for the PROPOSAL to add one. |
| No combat gate | No option sets `needsVictory`; no boss win is required to choose. |
| No Domain unlock | None. No option, beat, or reward touches Domain Expansion. |
| No new enforcement | None. Nothing in the quest changes the four-ajitama rule or adds any other enforcement. |

### 3.1 NPC

- **NPC as authored:** "The lab researcher", described in the beats as "a
  researcher from the medical school". She has no personal name, no
  scheduled location beyond the counter, and no persistent NPC-memory entry
  in the authored data.
- **PROPOSAL (needs Boss's word):** keep her unnamed. A name would make
  her a recurring character and invite follow-up content; the authored
  shape is a one-quest visitor, like the other story-quest NPCs ("The
  debate teams", "The mathematician", "The student"), who are roles, not
  named residents. If Boss wants her named or recurring, that is a
  separate decision with its own dialogue and memory implications.

### 3.2 Area

- **Area as authored:** the Steam Lantern counter, in the Market area.
  The quest is Counter-triggered, so every beat, the branch, and the
  result text happen at the counter. The player never travels for it.
- **PROPOSAL (needs Boss's word):** keep it at the counter. The hospital
  stays offscreen and unnamed, exactly as in Solo Bowl ("near the
  hospital", never entered). No hospital interior, no hospital exterior,
  no named Worcester hospital. Real Worcester hospitals (UMass Memorial,
  Saint Vincent) are real institutions; using a real name for a fictional
  ramen quest needs Boss's explicit word, and the default proposal is to
  keep the hospital unnamed. The researcher is "from the medical school",
  with no institution named, and the proposal keeps it that way.

### 3.3 Endings

- The registry categories (Sad, Happy) match the authored options: Happy
  (Responsible science), Sad (fraud exposed), Ambiguous (Inconclusive).
  A completed quest records exactly one ending code in RTQUEST. The Sad
  ending grants no reward, which is the existing pattern for story quests
  (a sad outcome can end with nothing; the reward is tied to the option,
  not to completion itself).

## 4. How Antivenom Shoyu fits

- **Data:** `gameplay/soy.h:26`, "Poison never stacks past one dose",
  ordinal 10, price 0, quest "The Medicinal Bowl". It is one of the 11
  quest sauces (ordinals 7-17), earned by completing its quest, never
  bought.
- **Distinctness:** Antivenom caps poison at one dose. Black Garlic Shoyu
  (shop sauce, 6 tickets) halves how often poison hurts, and teammate
  infection remains possible. The two effects are different mechanics,
  and the registry comment (`gameplay/quests.h:47-48`) requires that
  distinction. No change to either effect is proposed.
- **What the reward is for:** the authored reward text ties the bottle to
  the researcher's careful work ("developed from the careful work, with
  the warning printed on the label" / "For the work, not the answer."),
  not to any illness, patient, or suffering the player witnessed. That
  matches the story engine's own rule (`gameplay/story_quests.h` header):
  sauce rewards are for a distinct gameplay or culinary achievement, here
  the experiment and the honest publication of modest results. This
  distinction should stay explicit in any future revision of the quest
  text.
- **Reward on two options, not one:** PROPOSAL question, not a defect.
  Both the Happy and the Ambiguous endings grant the bottle; the Sad
  ending grants nothing. That is consistent with the story-quest pattern
  (several quests grant the same sauce on more than one option; e.g. the
  Last Bowl grants Harmony Shoyu on all five options), but Boss may prefer
  a single reward path. See open question 4.
- **No combat power for witnessing grief:** the quest as authored contains
  no grief, no patient, and no outcome to witness. The researcher's
  collaborator loses funding in the Sad ending, which is a professional
  loss, not a medical outcome. The reward is for the work, and the Sad
  ending, which is the closest the quest comes to a loss, grants nothing.
  This is compliant as authored. Any future revision that adds a patient,
  an illness, or a bedside scene would need to re-check this rule.

## 5. Solo Bowl restraint rules, applied to this quest

The rules are from the Solo Bowl directive, recorded in
`gameplay/hospital.h`. Applied here, line by line, against the quest as
authored:

1. **Do not announce that anyone died.** Compliant. Nobody dies, nobody
   is ill, and no outcome is announced. The Sad ending is a lost grant
   and a lost collaboration, not a death.
2. **Do not let the player investigate hospital records.** Compliant.
   There are no records, no hospital, and no investigation step. The
   player only listens at the counter and chooses what happens next.
3. **Do not reward witnessing grief with combat power.** Compliant, see
   section 4. The reward is for the researcher's careful work, and the
   only loss in the quest grants no reward.
4. **No named outcome.** Compliant. No illness, patient, or medical
   outcome is named anywhere in the authored text. The colleague's data
   is called "optimistic", the results "modest" and "inconclusive". No
   disease, treatment, or prognosis appears.
5. **Restrained presentation.** Compliant as authored: plain counter text
   in the generic story engine, no achievement, no music cue, no large
   reward. The quest's only reward is the soy sauce, which is the
   registry's stated reward, not a bonus.
6. **Counter visits are the clock.** Compliant. Beats at visits 10 and
   11, branch at 12, result on the visit after the choice. No day counter
   is introduced.

PROPOSAL (needs Boss's word): adopt these six checks as the acceptance
checklist for any future revision of this quest. Any beat, option, or
result text that fails one of them gets cut or rewritten before it ships.

## 6. What "medicinal" means in fiction

- **It does not mean treatment.** The quest as authored is about research
  ethics, not about ramen healing anyone. The researcher studies "whether
  ramen ingredients have measurable effects" and finds modest results: "a
  warm meal, a calm hour, a measurable drop in stress." The dramatic
  question is whether modest, honest results survive next to a colleague's
  inflated claims. The bowl is comfort and a warm meal, never a cure.
- **Canon wording:** `docs/narrative_canon.md:12`:
  "medical/pharmaceutical/holistic ramen are fictional, not advice." Line
  64 repeats the guard: do not "present fictional treatment as real
  advice." The quest honors this by never describing an ingredient as
  having a medical property, never prescribing anything, and never
  claiming a health effect beyond a warm meal and a calm hour, which the
  text frames as modest, caveated findings, not recommendations.
- **The name Antivenom Shoyu is fictional game mechanics.** "Poison never
  stacks past one dose" is a combat rule about the Poltriumph chicken's
  poison, not a claim about any real substance. The bottle is "developed
  from the careful work" in fiction, with "the warning printed on the
  label" in fiction. No real-world antivenom, ingredient, or dosage is
  named or implied.
- **The "medicinal" in the title refers to the researcher's field, not to
  the bowl.** The bowl the player eats is ordinary ramen. No bowl in the
  quest is described as medicinal, and no cooking step exists that would
  let the player brew a medicine. If a cooking step is ever added (section
  8), its success criteria must be cooking judgments (texture, balance,
  temperature), not medical properties.
- **PROPOSAL (needs Boss's word):** add an explicit fiction guard to the
  quest result text only if Boss wants one. The cat-safe ramen content
  carries an exact repeated safety notice (`docs/narrative_canon.md`),
  because feeding animals is an action a player could copy. This quest
  describes no action a player could copy (no recipe, no dosage, no
  ingredient claim), so the default proposal is no notice. If Boss prefers
  a guard anyway, the proposed wording is a single line in the result text
  of the reward options, not in the beats: "Fiction only: this game's
  medicinal ramen is not medical advice." That wording is PROPOSAL, not
  approved text.

## 7. What this quest is NOT

- Not medical advice, not a health claim, not a depiction of treatment.
  Any line that could be read as advice gets cut.
- Not a medical storyline in the sense the opening pass excluded. See
  section 9, open question 1: this proposal asks Boss whether the
  already-authored quest 9 stands as a narrow exception or should be
  revised back to a registry row.
- Not an investigation. No hospital records, no patient, no outcome, no
  reveal.
- Not a second cooking system. If a cooking step is added, it reuses the
  existing cooking modal and evaluation axes, one modal, one evaluation.
- Not a hospital location. No interior, no exterior, no named hospital.
- Not a new enforcement, not a Domain unlock, not a new achievement.

## 8. Proposed extensions (all PROPOSAL, need Boss's word)

These are gaps or options, not part of the authored quest. None is
approved. Each needs its own yes before any code.

1. **A cooking step.** PROPOSAL: give the quest a cooked bowl, so the
   Medicinal Bowl is a bowl the player actually cooks, not only a story
   the player watches. Shape, following the existing modal-chain pattern
   of quests 13, 15, and 23 (a dedicated modal stage that requests a cook,
   records the result, and only then reaches the branch): after beat 2,
   the researcher asks the player to cook a gentle bowl, and the branch
   opens only after a bowl is cooked. Success criteria would be cooking
   judgments only, for example soft texture target, warm temperature,
   balanced tare, no chili heat, judged on the existing five evaluation
   axes, with a Solid (60) or better threshold in the style of the Phase
   3 customer quest precedent (match plus Solid 60 or better). The reward
   would then be for the cooked bowl plus the honest science, which
   strengthens the "reward is for the work" distinction. This is the
   largest change proposed here; it converts a dialogue-only quest into a
   modal-chain quest and needs its own design pass before implementation.
   Default if Boss says no: the quest stays dialogue-only, and the title
   refers to the researcher's field.
2. **A gentle-bowl ingredient.** PROPOSAL, only if the cooking step is
   approved: a culinary-only ingredient appended at index 29 or later
   (append-only rule, `gameplay/ingredients.h`; existing indices never
   move), for example a gentle broth foundation or a soft noodle
   preparation tied to the quest. Effect text would be cooking text (heat
   band, texture) or combat text in the existing fictional style, never a
   health claim. No ingredient may carry a medical effect description.
   Default: no new ingredient; the quest uses the existing catalog.
3. **Catalog status update.** PROPOSAL: update
   `docs/narrative/quest_catalog.md` row 10 from Planned to reflect that
   the quest data is authored and wired, once Boss confirms what "Done"
   means for a data-driven story quest (host-verified via the narrative
   validation suite, versus needing a device playthrough). The catalog is
   currently stale relative to the code; the fix is a doc edit, not code,
   and it should not be made until Boss confirms the authored shape stands.
4. **NPC identity.** PROPOSAL: keep "The lab researcher" unnamed and
   role-titled, per section 3.1. Naming her, giving her a schedule, or
   adding NPC-memory entries is a separate decision.
5. **Fiction guard line.** PROPOSAL: default no notice (section 6); add
   the single proposed line only if Boss wants it.

## 9. Open questions for Boss

1. **Medical scope:** the opening pass deliberately excluded medical
   stories (`docs/narrative_canon.md:32, 42, 61`). Quest 9 as authored is
   already a medical-adjacent story (a medical-school researcher, modest
   results versus inflated claims). Does the exclusion stand, in which case
   the authored quest 9 data should be revised or removed and the quest
   stays a Planned registry row? Or is quest 9 a narrow, already-authored
   exception that stands, because it is about research ethics and never
   depicts treatment, illness, or a patient? This is the gating question;
   questions 2-8 are moot if the answer is that the exclusion stands.
2. **Hospital naming:** does the hospital stay unnamed and offscreen (Solo
   Bowl precedent, and the current authored shape), get a fictional name,
   or reference a real Worcester hospital? Default proposal is unnamed.
3. **NPC:** is "The lab researcher" the right asker, or should the quest
   be re-centered on someone else (a night-shift hospital worker, the Solo
   Bowl visitor returning, a new NPC)? And does she stay unnamed?
4. **Reward:** is Antivenom Shoyu ("Poison never stacks past one dose")
   still the right reward, and is granting it on two of the three options
   (Happy and Ambiguous, not Sad) the right shape, or should only one
   option grant it?
5. **Cooking step:** should the Medicinal Bowl gain a cooked bowl (section
   8.1, modal-chain pattern, Solid 60 or better on a gentle bowl), or stay
   dialogue-only? If it gains one, what are the gentle-bowl success
   criteria (texture, temperature, tare, no chili heat)?
6. **Fiction guard:** is the canon rule (fictional, not advice) plus the
   Solo Bowl restraint rules enough, or should the quest result text carry
   an explicit fiction-only line (proposed wording in section 6)?
7. **Catalog status:** should the catalog row for quest 10 move from
   Planned to Done (host-verified) once Boss confirms the authored shape,
   or does Done require a device playthrough on the Pixel first?
8. **Priority:** is this quest for the current milestone arc at all, or
   backlog after the visual re-haul? No implementation starts until Boss
   names the milestone. If the cooking step is approved, it is a separate
   design pass first, then implementation as its own milestone.

## 10. Risks

- **Health-claim risk.** Any medical ramen line can be misread as advice,
  in game or out of it. Mitigation is the canon rule (fictional, not
  advice), the Solo Bowl restraint rules, and a text review pass before
  any dialogue ships. Residual risk: a player still reads a fictional
  comfort bowl as a recommendation. State it once here; do not repeat it
  in the quest text.
- **Tone risk.** Solo Bowl works because it withholds explanation. A
  Medicinal Bowl revision that explains too much, names an illness, or
  resolves a stranger's suffering with a bowl would break the register
  and trivialize the subject. Any revision must be reviewed against the
  section 5 checklist line by line.
- **Prior-decision risk.** The medical exclusion was a deliberate decision
  recorded in four places (see section 1.5). The authored quest 9 data
  already sits in tension with it. This proposal does not resolve that
  tension; it asks Boss to resolve it. Until he does, the quest data
  should be treated as provisional, not canon.
- **Stale-catalog risk.** The catalog says Planned while the code authors
  and wires the quest. If the catalog is not updated after Boss answers,
  a later worker will repeat b05's mistake and redesign a quest that
  already exists. The fix is the section 8.3 doc edit, after Boss
  answers question 1.
- **Scope creep risk.** A cooking step plus a new ingredient plus a named
  NPC plus a hospital location would turn a small dialogue quest into a
  multi-system feature. The guardrail is one decision at a time, starting
  with question 1, and no code until Boss names the milestone.
- **Save-compat risk.** No new save record is needed for the quest as
  authored (RTQUEST 2 already carries choices, marks, and chosenAt). If a
  cooking step or a new ingredient is approved, the new state must append
  (bitmask) or version (new record in the established pattern); any
  reordering or reuse of an index corrupts old saves.

## 11. Suggested next steps (prep only, after Boss answers)

1. Boss answers the open questions in section 9, especially 1, 5, and 8.
2. If the medical scope stands as a narrow exception, update the catalog
   row (section 8.3) and record the exception in `docs/narrative_canon.md`
   only if Boss says to; do not edit canon on this proposal's authority.
3. If the cooking step is approved, draft the modal-chain beats (request,
   cook, judge, branch) in the Solo Bowl register, for review before any
   code.
4. If the medical scope does not stand, revise or remove the quest 9 data
   entry as Boss directs, and leave the registry row Planned.
5. Only then: implementation as a separate milestone, with host tests and
   the narrative validation suite extended to cover any new quest state.

## 12. Sources

- b05: `~/workspace/ramen-time-workers/b05/docs/design/engineering-medical-ramen.md`
  (read-only; section 2 corrects its section 1.2).
- Registry: `gameplay/quests.h:27` (quest 10), `:47-48` (quest sauces).
- Story data and engine: `gameplay/story_quests.h` (quest 9 entry;
  header rules; `storySync`, `storyStep`, `storyChoose`, `storyBranchClock`).
- Reward: `gameplay/soy.h:26` (Antivenom Shoyu).
- Precedent: `gameplay/hospital.h` (Solo Bowl, RTSOLO 1).
- Canon: `docs/narrative_canon.md:12, 32, 42, 61, 64`.
- Catalog: `docs/narrative/quest_catalog.md:27, 75`.
- Wiring: `gameplay/session.h:1112, 1902` (`storySync`, `storyStep`).
- Validation: `tests/narrative_validation_tests.cpp:112`.
