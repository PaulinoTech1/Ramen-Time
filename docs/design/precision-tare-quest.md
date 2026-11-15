# The Calibrated Tare Quest: Design Proposal

**Status: PROPOSAL. NOT APPROVED. NOT DECIDED. NOT IMPLEMENTED.**

This document is prep only, written 2026-11-10 for milestone 15 (schedule
backlog 4, worker g03). Nothing in it is a decision. Every design idea below
is marked PROPOSAL or OPEN QUESTION. Boss's word is required before any of
it is built, and before any of it is treated as canon. No code was changed
to produce this document, and no gameplay was implemented.

It builds on b05's `docs/design/engineering-medical-ramen.md` (read-only,
worker b05 copy) and d04's `docs/design/medicinal-bowl-quest.md` (read-only,
worker d04 copy). It details the second engineering quest: the
Calibrated/Precision Tare system as a full quest. The first engineering
quest that feeds the culinary loop is Perfect Pressure (Phase 4); this is
the follow-up that puts the Technocopia tares to work in the cooking modal.

Base: main HEAD 10db7c0f. All line references below are to this repo copy
(`~/workspace/ramen-time-workers/g03`), verified by reading the files.

## 1. What already exists (verified in this repo copy)

### 1.1 The two tares

- **Calibrated Tare** (`gameplay/ingredients.h:41`): ingredient index 20,
  category Tare, combat text "+5% egg speed", source "Technocopia pH
  analysis". Granted when the pH mini-game is completed
  (`gameplay/technocopia.h`: `calibratedTareDue()` is true when
  `ph.complete` and the grant flag is unset).
- **Precision Tare Blueprint** (`gameplay/ingredients.h:42`): ingredient
  index 21, category Tare, combat text "+5% charge speed", source
  "Technocopia pH of Happiness". Granted when the Ph of Happiness quest
  reaches a done stage (2, 3, or 4) (`precisionTareDue()`).
- Both are earned by research quests, not by leveling. Both are already
  selectable as tare choices in the cooking modal once owned: the modal
  snapshots its selection lists from the present party's owned ingredients
  (`gameplay/cooking.h`, Cooking struct). No cooking quest currently asks
  the player to cook with either of them. That gap is what this quest
  fills.

### 1.2 The Technocopia quests that grant them

- **pH mini-game** (`gameplay/technocopia.h`): three samples, one in the
  target range [6.0, 6.5], measurements carry a +/-0.1 uncertainty,
  deterministic per seed from three preset configurations. The correct
  answer is never simply the lowest pH. The header rule is explicit:
  "pH is logarithmic, averaging two pH values does NOT give the mixture's
  pH, a high umami score does NOT mean good ramen, and measurements carry
  uncertainty."
- **Ph of Happiness**: stages 0 not started, 1 measured, 2 done (better
  research), 3 done (absurd), 4 done (ambiguous). The stage-2/3/4 grant of
  Precision Tare Blueprint is the precedent for a quest with multiple
  endings that still pays its ingredient reward.
- **Overfitted Broth**: the ratio/formulation mini-game (eight parameters,
  `ratioScore`, success threshold 70). Stages 0 not started, 1 talked,
  2 diagnosed, 3 done (scientific), 4 done (absurd). Completing it pays
  50 XP once (`gameplay/session.h:1174`, `overfittedXpDue()`).
- **Ramen.exe**: stages 0 not started, 1 observed, 2 diagnosed, 3 done
  (chef collaboration), 4 done (technically perfect), 5 done
  (components). Completing it pays 50 XP once and records a HelpedRepair
  memory fact for the Embedded Engineer
  (`gameplay/session.h:1175`, `ramenExeXpDue()`).
- **State**: all four quests live in one save record, RTTECHNO 1
  (`gameplay/technocopia.h`: `saveTechnocopia`, `loadTechnocopia`), with
  `mealHash` integrity and a `validTechnocopia` range check. Any new quest
  state must either fit the existing record or wait for a version-bump
  decision. See open question 9.

### 1.3 The Technocopia cast and place

- **Location** (`gameplay/technocopia.h:8-10`): a fictionalized
  alternate-universe makerspace at 44 Portland Street, sixth floor:
  ramen research. The in-game organization is fictional; the docs forbid
  implying the real Technocopia conducts these experiments.
- **NPCs** (`gameplay/technocopia.h:23-46`): six recurring researchers.
  The Broth Optimizer (programmer, obsessed with efficiency, weak at
  defining what makes ramen good), the Chemist (careful experimental
  researcher, values repeatability and uncertainty, corrects unsupported
  claims), the Embedded Engineer (builds sensors and control systems),
  the CFD Engineer (reduced-order models and offline CFD, answers
  extremely narrow questions), the Ramen Chef (experienced cook
  collaborating with the engineers, understands flavor, texture, and
  customers), and the Research Coordinator (organizes projects, asks
  "What is the actual question?", "If it does not help a cook, it does
  not ship.").
- **Tone precedent**: neither the scientists nor the chef is always
  right. The chef's standing line is "Taste it." The Broth Optimizer's
  model "keeps recommending water." The quest must keep that register:
  the instruments are useful and the engineers are sincere, and the
  cook still decides by taste.

### 1.4 Perfect Pressure, the first engineering cooking quest

- **Phase 4** (`docs/gameplay_systems.md:79`): the engineers' pressure
  challenge (pressure 1-3 atm, duration 5-20 min, power 1-5, broth 2-6
  cups; quality 0-100, success at 70+) feeds the culinary loop. On
  success the player gains the Pressure Extraction technique, the Forged
  Iron Bowl, and Pressure Broth (ingredient index 27).
- **Pressure Broth**: a broth foundation with a wider heat band (75-97
  instead of 80-95) and no combat build effect. It pays the 25 XP
  first-bowl milestone like the other broth foundations (RTCOOK mask is
  now 6 bits, 0-63; bounded first-bowl total 150, still provisional
  pending the content-budget doc).
- **Design note**: "the engineers' model optimized energy, time, and
  cost and never asked whether anyone wanted to eat the result; the
  player cooks with it and the evaluation judges the taste." This quest
  repeats that shape for the tares: the engineers calibrate a tare, the
  player cooks with it, and the evaluation judges the taste.

### 1.5 The cooking system this quest must fit (verified)

- **Stages** (`gameplay/cooking.h`): the cooking modal runs Broth,
  Noodles, Heat, Tare, Assembly, Done. Heat is the one live mechanic
  between Noodles and Tare (hold Confirm to heat, release to cool;
  doneness rises only in the band 80-95, scorch above 95, doneness 100
  advances). This quest reuses these stages and adds no new modal.
- **Evaluation** (`gameplay/cooking.h:110-122`, `evaluateBowl`): five
  axes, each 0-100, overall the mean. Grades: Exceptional 90+, Good bowl
  75+, Solid bowl 60+, Edible 40+, Needs work below 40. The formulas:
  - TEXTURE: 50 plus a noodle match (30 exact, 15 adjacent to the
    noodle ideal) plus 10 for a clean cook (peak scorch under 30).
  - BALANCE: 60 plus 25 for a harmonious broth and tare pairing, 10
    otherwise. A non-harmonious pairing still cooks a good bowl.
  - TEMPERATURE: 100 minus peak scorch, the worst scorch of the cook,
    not the final reading.
  - COMPOSITION: 60 plus 15 for a topping, 10 for an aroma oil, 15
    more when both are present.
  - TECHNIQUE: in-band heat ticks as a percentage of all heat ticks
    (control quality, not level); 0 when there were no heat ticks.
  - Overall: the mean of the five axes.
- **Hard constraint** (`gameplay/cooking.h:38-39`): "Taste is not
  presented as science: the numbers are the cook's judgment of technique
  and balance, not a measurement of flavor." Precision instruments can
  inform the cook; they cannot replace the cook's judgment. This quest
  must not present a pH reading or a temperature log as a score.
- **Competition stance** (`gameplay/competition.h:6, 33`,
  `docs/gameplay_systems.md:83`): in the Phase 8 Last Bowl competition,
  the engineer score is Technique, and it is deliberately NOT objectively
  superior (weights 10/30/10, average below 17). A technique-maximizing
  bowl scores 55/65/55 and does not earn the highest praise. Engineering
  precision is one valid lens on a bowl, not the best one. This quest
  must not overturn that stance by making a precision bowl the best bowl.
- **Progression** (`gameplay/levels.h:29`, `docs/progression.md:18-19`,
  `gameplay/session.h:1181-1184`): max level 50, cumulative XP 122,500.
  First bowl with each broth foundation pays 25 XP once via the RTCOOK
  mask. Cooking consumes no loadout ingredients and no tickets; the
  counter pantry supplies the pot. Rewards are one-time milestones, never
  repeatable farms.
- **Save records**: RTCOOK 1, RTQUEST 1, RTSOLO 1, RTPROGRESS 3, RTTECHNO
  1, all with `mealHash` integrity and transactional rejection of corrupt
  records. No save-format change without a migration decision from Boss.

### 1.6 The medical-stories exclusion stays open (not assumed lifted)

- b05 section 1.3 and d04 section 1.5 record the same binding decision:
  medical stories were deliberately not implemented in the opening pass
  (`docs/narrative_canon.md:32, 42, 61`; `docs/agent_handoff.md:57, 137`;
  `docs/development_status.md:33, 45`), and
  medical/pharmaceutical/holistic ramen are fictional, not advice
  (`docs/narrative_canon.md:12, 64`).
- b05 open question 1 and d04 open question 1 both ask Boss whether that
  exclusion is revisited for the Medicinal Bowl alone. That question is
  still open and is not answered here.
- **This quest does not depend on the answer.** It is engineering only:
  calibration, measurement, and tare technique. It contains no illness,
  no patient, no hospital, no health claim, and no medical language, so
  it stands whether Boss lifts the exclusion for the Medicinal Bowl or
  leaves it in place. If any later revision of this quest adds a
  comfort, wellness, or medicinal framing, that revision needs its own
  decision under the same exclusion rule. See open question 13.

## 2. Quest design (all PROPOSAL)

### 2.1 Concept (PROPOSAL)

The engineers have calibrated two tares and never cooked with them under
a chef's judgment. The Chemist has a specification; the Ramen Chef has a
palate. The quest is the argument between the two, settled by cooking:
the player calibrates the tare, cooks bowls that use it, and the chef
judges the result on the existing five axes. The instruments tell the
player what the pot is doing. The chef tells the player whether it is
good ramen. Those are different jobs, and the quest keeps them separate.

Working title (PROPOSAL, not decided): "The Calibrated Tare". Alternative
titles are open question 12 material; the title is not load-bearing.

### 2.2 Quest giver and location (PROPOSAL)

- **Quest giver (PROPOSAL): the Chemist.** She owns the pH work that
  produced Calibrated Tare, and her character rule (values repeatability
  and uncertainty, corrects unsupported claims) is the quest's spine. The
  Broth Optimizer is the counter-voice: he wants the calibration
  automated and the cook removed from the loop, which is the argument the
  chef settles.
- **Judge (PROPOSAL): the Ramen Chef.** She is the only NPC in the cast
  whose lines are all about tasting, and she already collaborates with
  the engineers. Every cooked bowl in this quest is judged by her, in
  dialogue, using the existing evaluation grades.
- **Coordinator gate (PROPOSAL): the Research Coordinator** signs off
  the quest start with her standing test, "If it does not help a cook,
  it does not ship." Her approval is the in-fiction reason the quest
  exists at all: the calibration has to prove itself at the counter.
- **Location (PROPOSAL): Technocopia research floor for the briefing and
  the calibration step; the Kuru Kuru counter for the cooking.**
  The cooking modal is the counter modal, unchanged. The player travels
  between the two the way the existing Technocopia quests already do:
  talk at Technocopia, cook at the counter, return to Technocopia for
  the verdict. No new area is needed. Whether the cook steps happen at
  the counter or at a Technocopia test kitchen is open question 2.
- **Prerequisite (PROPOSAL): both tares owned.** The quest only opens
  once the player has Calibrated Tare (pH mini-game complete) and
  Precision Tare Blueprint (Ph of Happiness done). That makes this a
  genuine second quest in the engineering line, not a parallel first
  quest, and it reuses the existing grant flags as the gate. Whether the
  gate is both tares or one tare is open question 3.

### 2.3 Steps (PROPOSAL)

The step shape follows the existing Technocopia quest pattern (talk,
diagnose, cook, done) and the Phase 6 restaurant chain pattern (a modal
flagged as the quest entry, result recorded on completion, branch only
after the cook). Stages are PROPOSAL; numbering is illustrative, not a
save schema.

1. **Briefing (Technocopia).** The Chemist explains the calibration:
   Calibrated Tare was measured, not tasted. Precision Tare Blueprint
   was designed, not cooked. She asks the player to cook with both and
   report what the pot actually does. The Broth Optimizer interrupts
   with the claim that the calibrated tare makes the cook unnecessary.
   The Chef answers with her standing line: "Taste it." The Research
   Coordinator approves the test on her rule.
2. **Calibration check (Technocopia).** PROPOSAL: the player re-runs
   the pH mini-game once, as the calibration step, using the existing
   three-sample mechanic (target [6.0, 6.5], +/-0.1 uncertainty). The
   point is not a new puzzle; it is showing the player the instrument
   before the cook. Whether this step reuses the mini-game or is skipped
   for players who already completed it is open question 7.
3. **First cook: Calibrated Tare (counter).** The player cooks a bowl
   using Calibrated Tare as the tare. The cooking modal opens flagged as
   the quest entry, in the Phase 6 pattern. The Chemist's specification
   is given in dialogue before the cook (see section 3 for the proposed
   targets). The bowl is judged on the existing five axes when the modal
   closes.
4. **Second cook: Precision Tare Blueprint (counter).** The same shape
   with the second tare. PROPOSAL: the two cooks use different broth
   foundations, so the player demonstrates the tare across pairings
   rather than repeating one bowl. Which broths is open question 4.
5. **Verdict (Technocopia).** The Chef delivers the verdict in dialogue,
   quoting the evaluation grades of the two cooked bowls. The Chemist
   records the results with their uncertainty attached, which is her
   character rule, not a score change. The Broth Optimizer's claim is
   answered by the bowls themselves: if the technique was perfect and
   the bowl was only Solid, the model was not the cook.
6. **Branch (PROPOSAL).** Following the Ph of Happiness precedent
   (better research / absurd / ambiguous), the quest ends in one of
   three endings, decided by the cooked results and one player choice.
   The exact branching rule is open question 10. PROPOSAL sketch only:
   a scientific ending when both bowls are Solid or better and the
   player credits the cook, not the instrument; an absurd ending when
   the player credits the instrument and the Optimizer automates the
   recipe (and the Chef refuses to serve it); an ambiguous ending when
   the bowls are mixed and the Chemist keeps measuring. None of this is
   decided; the sketch exists so Boss can reject or replace it.

### 2.4 What the player actually does

- Talk to four NPCs at Technocopia (Chemist, Optimizer, Chef,
  Coordinator). No combat, no boss gate, no travel beyond the existing
  Technocopia and counter locations.
- Optionally re-run one pH measurement (step 2, if approved).
- Cook two bowls in the existing cooking modal, each with a specified
  tare. Each cook is a normal cook: the player picks the broth, the
  noodle texture target, the heat, the tare, the oil, and the topping.
  The quest specifies the tare and the targets; the player makes the
  rest of the decisions.
- Return to Technocopia for the verdict and the ending choice.

## 3. Evaluation criteria (PROPOSAL)

All criteria reuse the existing `evaluateBowl` axes. No new axis, no new
score, no instrument-adjusted score. The quest adds targets and
thresholds on top of the existing evaluation; it does not change the
evaluation.

### 3.1 The targets (PROPOSAL)

For each cook, the Chemist's specification names three targets in
dialogue before the modal opens:

- **Texture target (PROPOSAL): Standard.** The noodle ideal for the
  chosen noodle decides the TEXTURE match (30 exact, 15 adjacent), so
  the player must pick the texture target that matches the noodle they
  chose, not the target the Chemist wrote down. That tension is
  deliberate: the specification is a starting point, the noodle is the
  fact. Whether the target is Standard or set per broth is open
  question 4.
- **Balance target (PROPOSAL): a harmonious broth and tare pairing.**
  The tare is fixed by the quest step (Calibrated Tare, then Precision
  Tare Blueprint). The player picks the broth, and BALANCE pays 25 for
  a harmonious pairing, 10 otherwise. The player must know or discover
  which broths pair harmoniously with each tare. Which pairings are
  harmonious is open question 4; the pairing table lives in
  `cookingHarmonious`, and any new pairing it needs is a data decision,
  not a formula change.
- **Temperature target (PROPOSAL): a clean cook.** TEMPERATURE is 100
  minus peak scorch, and TEXTURE pays its 10-point clean bonus when peak
  scorch is under 30. The quest asks for discipline in the Heat stage:
  hold in the band, release before scorch. The Precision Tare cook adds
  the tighter ask: see section 3.2.

### 3.2 The quest's distinctive criterion (PROPOSAL)

The two cooks differ in what they test, so the quest is not the same
cook twice:

- **Calibrated Tare cook (PROPOSAL): overall Solid (60) or better.**
  This is the Phase 3 customer-quest precedent (match plus Solid 60 or
  better) and the Phase 6 restaurant-chain precedent (Recovery available
  only when the entry bowl was Solid or better). A Solid bowl means the
  tare works in a real bowl. Below Solid, the cook can be retried: the
  modal reopens, as in the Phase 6 weak-entry rule, and no choice is
  recorded until a Solid bowl is cooked. Whether a failed cook can be
  retried without penalty is open question 5.
- **Precision Tare Blueprint cook (PROPOSAL): overall Solid (60) or
  better AND TECHNIQUE 70 or better.** TECHNIQUE is the in-band heat
  tick percentage, which is the control-quality axis, and it is the
  axis the competition already assigns to the engineer score. A 70
  floor on TECHNIQUE tests heat control specifically, which is what
  "precision" means in this quest: not a better bowl, a more controlled
  cook. The floor is PROPOSAL; 70 matches the Perfect Pressure success
  threshold (quality 70+) and the ratio mini-game success threshold
  (70), so it reuses an existing bar rather than inventing one. Whether
  the floor is 70, 80, or none is open question 5.
- **What the quest does NOT require (PROPOSAL boundary):** no
  Exceptional (90+) requirement, no Good bowl (75+) requirement, and no
  requirement that the precision bowl outscore the calibrated bowl. A
  technique-maximizing bowl scores 55/65/55 in the competition and does
  not earn the highest praise; this quest must not contradict that by
  treating the highest TECHNIQUE as the best bowl. The Chef's verdict
  text must say so explicitly if Boss approves this shape.

### 3.3 How each axis is used (summary)

| Axis | How the quest uses it | Quest-specific rule |
|---|---|---|
| TEXTURE | Noodle target match plus clean-cook bonus, unchanged | Target Standard (PROPOSAL); match is the player's job |
| BALANCE | Harmonious pairing bonus, unchanged | Tare fixed by step; broth is the player's choice |
| TEMPERATURE | 100 minus peak scorch, unchanged | Clean cook asked for, not a new band |
| COMPOSITION | Topping plus oil bonuses, unchanged | Player's choice; no required topping or oil |
| TECHNIQUE | In-band heat tick percentage, unchanged | 70+ floor on the second cook only (PROPOSAL) |
| OVERALL | Mean of the five, unchanged | Solid 60+ required on both cooks (PROPOSAL) |

### 3.4 Failure and retry (PROPOSAL)

- A bowl below the threshold is not a failed quest. It is a weak entry,
  in the Phase 6 pattern: the modal can be re-cooked before the verdict,
  and the branch does not open until both cooks meet their thresholds.
  The Chemist's dialogue on a weak bowl reports the axes plainly (for
  example, which axis was lowest) and the Chef says what to change.
  That is the existing evaluation text reused as feedback, not a new
  feedback system.
- No penalty for retrying. Cooking consumes no ingredients and no
  tickets, so a retry costs only the player's time. Whether retries are
  unlimited or capped is open question 5.

## 4. Rewards (PROPOSAL)

All rewards are one-time milestones, never repeatable farms, following
the progression rules. Nothing here is decided; each option needs
Boss's word. See open question 6.

- **Option A (PROPOSAL, default): 50 XP once.** This is the exact
  precedent of Overfitted Broth and Ramen.exe (`gameplay/session.h:1174
  -1175`, `awardXp(presence, 50, false)` with a once-only grant flag).
  It needs no new ingredient, no new technique, and no new save field
  beyond a grant flag in the existing pattern. It is the smallest
  reward that still marks the quest done.
- **Option B (PROPOSAL): a new culinary-only ingredient appended at
  index 29.** Candidate, following b05 section 3.1: a tolerance tare
  that forgives a slightly off pairing, or a calibrated broth foundation
  with a differently shaped heat band in the Pressure Broth pattern
  (75-97). Name undecided. Any new broth foundation that pays a
  first-bowl milestone adds 25 XP to the bounded total (currently 150
  provisional), so the content-budget doc needs its number updated, not
  silently extended. A new tare does not add a first-bowl milestone.
  Any combat build effect would need its own decision; the default is
  culinary-only, in line with Pressure Broth and Emperor Chashu.
- **Option C (PROPOSAL): a new technique.** Candidate name undecided,
  for example a calibrated-pour technique in the Pressure Extraction
  pattern. A technique is a named player ability, so it needs a design
  of its own: what it does in the cooking modal, if anything, and what
  it does nowhere else. This option is listed for completeness; it is
  the largest reward and the least specified.
- **Not a reward (PROPOSAL boundary):** no soy sauce, no Domain unlock,
  no new enforcement rule, no achievement, no combat power. The
  Technocopia quest rewards to date are ingredients and 50 XP; this
  quest stays in that family. A soy sauce would need a registry row and
  a quest-sauce ordinal, and nothing in this quest justifies one.

## 5. Which existing systems it reuses

| System | How it is reused | Change needed |
|---|---|---|
| Cooking modal (`gameplay/cooking.h`) | Both cooks run in it, flagged as the quest entry in the Phase 6 pattern | None to the modal; a flag and a result record only |
| Evaluation (`evaluateBowl`) | All five axes, unchanged formulas | None |
| Ingredients 20-21 | The two tares are the quest's subject and its gate | None; already granted by the pH quests |
| pH mini-game (`gameplay/technocopia.h`) | Optional calibration step (step 2) | None if reused as is |
| Technocopia NPCs and location | Giver, judge, counter-voice, gate; 44 Portland Street, sixth floor | Dialogue only |
| RTTECHNO 1 save record | Quest stages and grant flags, in the existing pattern | See open question 9: extend or new record |
| NPC memory (`docs/narrative/npc_memory.md`) | Chemist remembers the result, in the Ramen.exe precedent (Embedded Engineer remembers HelpedRepair) | A memory fact entry, if Boss approves it (open question 11) |
| XP milestones | 50 XP once, in the Overfitted / Ramen.exe precedent | A grant flag, in the existing pattern |
| Competition stance | Technique is one lens, not the best bowl | None; the quest must not contradict it |
| Quest catalog (`docs/narrative/quest_catalog.md`) | A row for the new quest, once Boss approves the shape | Doc edit after approval, not before |

## 6. What new content it needs

- **Dialogue.** Briefing, calibration, per-cook specifications, weak-bowl
  feedback, verdict, and three ending texts (if the branch is approved).
  All dialogue is new authored text; no existing line is reused verbatim
  except the cast's standing lines ("Taste it.", "If it does not help a
  cook, it does not ship.").
- **Quest stages and grant flags.** A stage field and a once-only reward
  flag, in the Technocopia struct pattern. Where they live is open
  question 9.
- **Cook-result recording.** The overall and the TECHNIQUE value of each
  quest cook, recorded when the flagged modal closes, in the Phase 6
  pattern (the restaurant chain records the entry bowl's overall on
  completion). The verdict reads these recorded values.
- **Optional: instrument readouts in the cooking modal.** b05 open
  question 8 asks whether the engineers' readings (pH, temperature log)
  appear as extra text during cooking or stay in dialogue only. For
  this quest, the PROPOSAL default is dialogue only: the specification
  is given before the cook, and the evaluation is reported after it.
  Showing a live pH or temperature readout inside the modal is a UI
  decision that needs Boss's word. Any readout text must be information,
  never a score: the evaluation stays the cook's judgment.
- **Optional: one new ingredient (Option B only).** Appended at index
  29 or later, append-only rule, existing indices never move. Name,
  effect text, and harmonious pairings all undecided.
- **Optional: NPC memory entry (open question 11).** A Chemist memory
  fact recording the quest result, in the Ramen.exe precedent.
- **Tests.** Host tests for the stage flow, the threshold checks, the
  once-only reward grant, and the narrative validation suite extended to
  cover the new quest row, following the existing test patterns. No test
  is written in this design pass.

## 7. What this quest is NOT (PROPOSAL boundary)

- Not a second cooking system. One modal, one evaluation, one ingredient
  catalog.
- Not full CFD in gameplay. Canon already forbids it without a
  demonstrated need (`docs/narrative_canon.md:64`).
- Not a claim that the optimized or calibrated bowl is the best bowl.
  The competition already decided this, and the Chef's verdict must say
  so.
- Not medical content. No illness, no patient, no hospital, no health
  claim, no medical language. This boundary holds regardless of how Boss
  answers the Medicinal Bowl exclusion question.
- Not a new enforcement, not a Domain unlock, not a new achievement, not
  a soy sauce.
- Not a hospital location, not a named real institution, not a recipe a
  player could copy as advice. The quest describes calibration and
  cooking judgments only.

## 8. Open questions for Boss

1. **Quest giver:** is the Chemist the right giver, with the Broth
   Optimizer as counter-voice, the Ramen Chef as judge, and the Research
   Coordinator as gate? Or should a different member of the cast lead
   (for example the Coordinator running it as a project, or the Chef
   asking for a calibrated tare herself)?
2. **Cook location:** do the two cooks happen at the Kuru Kuru counter
   counter in the existing modal, or at a Technocopia test kitchen? The
   counter reuses the existing modal with no new location; a test kitchen
   is a new location decision.
3. **Prerequisite gate:** does the quest open only once the player owns
   both tares (Calibrated Tare and Precision Tare Blueprint), or is one
   tare enough, or is there no gate and the quest itself grants the
   tares it needs? Both tares is the proposal; a no-gate shape would
   collide with the existing pH quest grants.
4. **Pairings and targets:** which broths pair harmoniously with
   Calibrated Tare and with Precision Tare Blueprint, and is the texture
   target Standard for both cooks or set per broth? The pairing table
   lives in `cookingHarmonious`; any new pairing is a data decision.
5. **Thresholds and retries:** is Solid (60) or better on both cooks,
   plus a TECHNIQUE 70 or better floor on the second cook, the right bar?
   Should the floor be 70, 80, or none? Are retries unlimited, and is a
   weak bowl retried with no penalty?
6. **Reward:** Option A (50 XP once), Option B (a new culinary-only
   ingredient appended at index 29), Option C (a new technique), or a
   combination? If Option B, what is the ingredient and what does it do?
   If Option C, what does the technique do?
7. **Calibration step:** does the quest re-run the pH mini-game as its
   calibration step, skip it for players who already completed it, or
   have no calibration step and go straight to the cooks?
8. **Instruments in the cooking modal:** should the engineers' readings
   (pH, temperature log) appear as extra text during the cook, or stay in
   dialogue only? Any modal text change is a UI decision.
9. **Save state:** does the new quest state extend the RTTECHNO 1
   record (version bump plus migration decision), use the RTQUEST 2
   scratch pattern in the Phase 6 style, or live in a new record in the
   established pattern? No save-format change happens without a
   migration decision from Boss.
10. **Endings:** one ending, or three endings in the Ph of Happiness
    pattern (better research / absurd / ambiguous)? If three, what
    decides the ending: the cooked results, a player choice, or both?
    And does the Sad-style ending grant the reward, in the Medicinal
    Bowl pattern where the Sad ending grants nothing, or does every
    ending grant it, in the Ph of Happiness pattern?
11. **NPC memory:** does the Chemist remember the quest result
    afterward, in the Ramen.exe precedent (Embedded Engineer remembers
    HelpedRepair)? If so, which fact is recorded, and does it change
    any later dialogue?
12. **Priority:** is this quest for the current milestone arc at all, or
    backlog after the visual re-haul? No implementation starts until
    Boss names the milestone. The title ("The Calibrated Tare" or
    another) is decided with this question, not before it.
13. **Medical boundary:** confirm that this engineering-only quest stays
    free of medical language and does not depend on the Medicinal Bowl
    exclusion question (b05 question 1, d04 question 1). If any later
    revision adds comfort, wellness, or medicinal framing, does it come
    back for its own decision under the exclusion rule?

Open-question count: 13.

## 9. Risks

- **Scope creep risk.** Engineering ramen can easily become a second
  cooking system (instruments, models, optimization scores). The
  guardrail is one modal, one evaluation, culinary-only ingredient
  effects, and no full CFD. This quest adds targets and thresholds on
  the existing evaluation; any proposal that adds a sixth axis or a
  second score breaks the guardrail.
- **Precision-equals-best risk.** A quest about precision can easily
  imply the calibrated bowl is the best bowl, contradicting the
  competition stance and the cooking.h rule that taste is not science.
  Mitigation is the Chef's verdict text, the Solid-only bar (not
  Exceptional), and the explicit statement that a perfect TECHNIQUE
  with a merely Solid bowl proves the model was not the cook.
- **Save-compat risk.** New quest state is safe only if appended
  (bitmask) and versioned (new record or RTQUEST scratch use). Any
  reordering or reuse of an index corrupts old saves. The append-only
  rule in `gameplay/ingredients.h` is the control, and open question 9
  is the decision that applies it.
- **XP budget risk.** Option A adds 50 XP once, in line with the two
  existing Technocopia quest rewards. Option B, if it is a broth
  foundation with a first-bowl milestone, adds 25 XP to the bounded
  total (currently 150 provisional). The content-budget doc is still
  pending; any new milestone needs its number updated, not silently
  extended.
- **Gate-collision risk.** If the prerequisite gate is wrong, the quest
  either opens before the player owns the tares it cooks with, or never
  opens for a player who finished the pH quests long ago. The gate must
  be checked against the existing grant flags, not assumed.
- **Medical-boundary risk.** The engineering line sits next to the
  medical line in b05's proposal, and a careless line of dialogue could
  drift this quest into health-claim language. Mitigation is the section
  7 boundary and open question 13; any comfort or wellness wording gets
  cut in review.

## 10. Suggested next steps (prep only, after Boss answers)

1. Boss answers the open questions in section 8, especially 3, 5, 6,
   9, and 12.
2. If the quest is approved, draft the dialogue beat by beat
   (briefing, calibration, specifications, weak-bowl feedback, verdict,
   endings) for review before any code.
3. If Option B is approved, name the ingredient, define its effect text
   and harmonious pairings, and update the content-budget XP total if it
   is a broth foundation.
4. If open question 9 is answered, record the save decision (RTTECHNO
   extension with migration, RTQUEST scratch, or new record) before any
   code touches a save struct.
5. Only then: implementation as a separate milestone, with host tests and
   the narrative validation suite extended to cover the new quest.

## 11. Sources

- b05: `~/workspace/ramen-time-workers/b05/docs/design/engineering-medical-ramen.md`
  (read-only; sections 1.1, 1.3, 3.1, and open questions 6 and 8).
- d04: `~/workspace/ramen-time-workers/d04/docs/design/medicinal-bowl-quest.md`
  (read-only; sections 2, 5, and 9, including the correction that the
  Medicinal Bowl is already authored as data, and the Solo Bowl restraint
  rules).
- Tares and Technocopia system: `gameplay/ingredients.h:39-42`,
  `gameplay/technocopia.h` (NPCs, pH mini-game, ratio mini-game, quest
  stages, RTTECHNO 1 record).
- Cooking and evaluation: `gameplay/cooking.h:38-39, 106-122`
  (`evaluateBowl`, grades, stage list).
- Perfect Pressure: `docs/gameplay_systems.md:79`,
  `docs/progression.md:159`.
- Competition engineer score: `gameplay/competition.h:6, 33`,
  `docs/gameplay_systems.md:83`.
- Progression and XP: `gameplay/levels.h:29`, `docs/progression.md:18-19`,
  `gameplay/session.h:1174-1175, 1181-1184` (50 XP Technocopia rewards,
  first-bowl milestones).
- Canon: `docs/narrative_canon.md:12, 32, 42, 61, 64`.
- Precedents: Phase 3 customer quest (Solid 60), Phase 6 restaurant
  chain (flagged modal, recorded overall, weak-entry re-cook).
