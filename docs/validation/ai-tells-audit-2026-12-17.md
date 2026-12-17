# AI tells audit, 2026-12-17

Base main 60a91ce7. Sources: Wikipedia WikiProject AI Cleanup,
"Signs of AI writing"; Juzek and Ward 2025, lexical
overrepresentation (delve, intricate, underscore); Kobak et al.
2025, excess vocabulary in PubMed abstracts; game-writing
coverage of synthetic-feeling dialogue (interchangeable NPC
voices, polite complete-sentence exposition, hedging, summary
lines, adjective-heavy risk-free flavor).

## What the scan found

Player-facing strings scanned: 18,884 across 493 files
(gameplay, app, config; tests and docs excluded).

Clean, no action needed:
- AI lexicon (delve, tapestry, vibrant, whimsical, testament,
  pivotal, intricate, meticulous, seamless, robust, realm,
  nestled, breathtaking, renowned, profound, myriad, holistic):
  22 hits, all false positives (landscape as screen
  orientation, romantic as a mural style). Zero real hits.
- Em dashes in player text: 2, both in a debug/diagnostic
  screen. Rest are in docs and provenance files.
- Negative parallelism ("not just X, it's Y"): 2 hits, one in
  casting help text, one in the Crowe monologue (verbatim,
  hash-pinned, do not edit).
- Inflated significance ("stands as", "vital role", "indelible
  mark"), trailing participle gloss (", highlighting..."),
  hedging filler: zero or one hit each.
- Emoji in player text: 6, all in one conversations.h data
  table with color codes. Flagged for a taste call, not edited.

Real tells, structural:
- Uniform sentence rhythm. Companion callouts: 51 of 60 lines
  exactly two sentences, word-count sd 2.1. Walkup speakers:
  65 of 76 two sentences, 1 one-sentence line. Boss dialogue:
  214 lines, word-count sd 3.2, no one-sentence lines.
- Template beats. Every boss intro and outro carried two
  exclamation marks (134 total in boss_dialogue.h). Every
  post-victory walkup line used the same "today ... again ...
  finally" frame (31 lines with "today").
- Aphorism-per-line NPCs. Area dialogue lines pair a concrete
  detail with a quotable wisdom sentence, every time. Specific
  details are good; the metronome is the tell.

## Fixed in this change

- companions.h: all 60 callouts rewritten. Fragments, single
  sentences, contractions, mundane specifics. Two-sentence
  lines 51 to 5 (of lines over 25 chars), exclamations 7 to 1.
- walkup_speakers.h: 31 post-victory lines rewritten, "today"
  frame removed entirely. Two-sentence lines 65 to 40,
  one-sentence 1 to 28.
- boss_dialogue.h: 16 bosses' intro and outro rewritten.
  Exclamations 134 to 81, one-sentence lines 0 to 23,
  word-count sd 3.2 to 3.8.
- Whole-game exclamations in scanned strings: 390 to 331.

Canon preserved: Kuru Kuru first shop number one, Geno title,
Shell Shock plurality and reaction diversity, Worcester real
names, Crowe monologue untouched, no haikus added. Text only,
no save-format change, bench digests unchanged
(weather 3502, traversal 103271, arena 2393).

## Left for owner taste calls

- Remaining boss template: intro, outro, wipe, rematch,
  chef reaction in the same five slots for all 19 bosses, and
  81 exclamations still in the file (party-address variants).
- District ambient lines: five slots per district (morning,
  lunch, evening, night, rain), same cadence each.
- Area dialogue aphorism pairing (82 lines, 54 two-sentence).
- conversations.h emoji and color-code table.
- Guidance and banner text over-explaining mechanics in
  complete polite sentences.

## Follow-up: theme lines in area dialogue, 2026-12-17

Owner-approved craft and mastery aphorisms placed in area
dialogue, replacing the detail-plus-wisdom pairing. Theme-true,
continuity-free: no plot facts, names, or quest state in the
new lines. Four lines are the owner's verbatim. Placed by
category: craft 14, care 3, place 2, rivalry 3, excess 2,
one per speaker at most, cooks, servers, and regulars first.
Remaining area lines rewritten as plain observation, fragments,
and single sentences. Measured on area_dialogue.h plus
area_dialogue_more.h, 114 lines: two-plus-sentence lines
105 to 24, and 11 of the 24 are the intentional theme
aphorisms. Canon preserved, Crowe untouched, no haikus,
text only, no save-format change.

## Follow-up: place and belonging lines, 2026-12-17

Owner rule: a line states half, the player infers half.
Explicit self-explaining lines are the tell. Twelve approved
place and belonging lines swapped into area dialogue, two
owner verbatim, replacing the weaker explicit place lines
from the theme pass (steam, broth-chose) and plain filler.
Rejected lines verified absent: steam finds your face,
regulars before the sign, nobody paints the wall,
temperature counter line. The two Shell Shock and
before-times lines sit in area dialogue, outside the
counted 24-speaker ajitama lore distribution, so the
Shell Shock plurality (10/24) is unchanged. Text only,
no save-format change, canon and Crowe untouched.

## Follow-up: rivalry, humility, and chicken lore, 2026-12-17

Owner-approved rivalry and pride lines plus humility lore
placed in area dialogue. In-world proverb: the richest
boughs hang lowest. Humble cooks never brought on the
wrath of the chickens, and no line states what the
chickens did; the player infers it. Eighteen lines total
in the set, ten rivalry and eight humility, three already
placed by the theme pass (Marco, Ray, Hugo) and fifteen
new, one per speaker at most for this set. Text only, no
save-format change, canon and Crowe untouched, Shell
Shock distribution unchanged.

## Follow-up: eggs and excess lines, 2026-12-17

Owner canon rule: four ajitama is a world-altering event and
the protagonist is first. Nobody ordered four before, it was
never on a menu, never conceived. Eight approved excess
lines placed in area dialogue, three owner verbatim, one per
speaker (Molly, Cole, Nina, Selma, Clara, Henry, Kit, Leo),
replacing the two earlier excess lines and plain filler.
Rejected lines verified absent: richness has a limit, he
orders four every Friday, old menu line through the fourth
egg, excess had a name. The new lines are dread and
hypothetical only; none implies a prior four-egg order.
Prior-four audit of the theme, place, and rivalry sets: the
two before-times dread lines (four in a bowl thrown out or
crowned; old men counting one, two, three, then stopping)
are owner-kept as taboo. One borderline line flagged for
the owner, not changed: Ezra's grandfather having another
name for Shell Shock implies prior naming. Before-the-eggs
and boasted-about-his-eggs lines reference the ramen era and
eggs generally, not four. Text only, no save-format change,
canon and Crowe untouched, Shell Shock distribution
unchanged.

## Follow-up: hybrid boss dialogue, 2026-12-17

Owner chose the hybrid approach: boss intro and outro break
free per boss, wipe, rematch, and chef slots stay the
predictable template. All 19 solo and party intros and
outros rewritten with distinct length, rhythm, and temper:
terse one-liners (Kettle Warden, Blizzard Broody,
Bellringer), verbose bureaucratic, archival, imperial, and
refined voices (Census Hen, Archivist Chick, Chashu
Emperor, Truffle Tyrant), loud only where the boss is loud
(Broth Broker, Tonkotsu Titan). Inference rule applied:
lines state half, the player infers half. Four-ajitama
canon held: the protagonist is first, no line implies a
prior four-egg history.

Word-count spread, intro: solo 8-19 words (sd 2.91) to
6-32 (sd 8.57); party 16-27 (sd 2.29) to 8-34 (sd 7.0).
Outro: solo 7-21 (sd 3.26) to 6-21 (sd 3.87); party
15-22 (sd 1.96) to 7-19 (sd 3.31). Exclamations across
intro and outro, solo plus party: 69 to 8. Text only, no
save-format change, checksum 3062 unmoved, canon and
Crowe untouched.

## Follow-up: four-egg canon cut, 2026-12-17

Owner confirmed cut of the two lines breaking the
protagonist-first rule: Nadia's before-times thrown-out-or-
crowned line (implied prior four-egg orderers) and Ezra's
grandfather naming line (implied prior naming). Replaced
with taboo dread only: Nadia, "Four in a bowl. Say it
quieter."; Ezra, "Shell Shock. New word. Old fear." Tom's
counting line kept as taboo, no prior order stated.
Rejected lines verified absent from gameplay text. Text
only, no save-format change, Shell Shock distribution
unchanged.
