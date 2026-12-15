# Living Worcester Phase E: human playability (lane 2)

Date: 2026-12-14. Boss sprint approval 2026-12-14 10:04. Base main
af5d3abc (Phase B merged 2802b279, then PR #314). Checksum 2749
acknowledged, same method, held through E1-E3. No save/index/JNI/
snapshot change; offline; 12 players; canon/C2/Golden opening kept;
never color alone. Host evidence only: no human claim is made here.
Device proof owed on Boss's Pixel (shot list at the end).

## E1 Guidance on demand + collapsed guide (PR #316)

Teaching phase choice: guidance always-on until seal 1 falls
(opening + Recovery errand + first seal hunt are the teaching
route; arrival fade rejected). After seal 1: Quest line and ground
arrow show for 20 s after area entry, objective change, or Explore
recall, then fade. Standing guide collapses to current step
(<=140) + nearest prompt (<=80) + clock chip, <=300 chars total
(was about 1,300-1,700 composed). Recall expands the full guide.
Ignored guidance: acknowledgement at about 3 min (place named),
second at about 6 min (street/gate direction named), then quiet
until recall/area/objective change. No verbatim repetition forever.
Six-step Recovery objective lives in the Quest Journal only; guide
head, pause place line, and arrival banner carry the current step.

## E2 Banner discipline (PR #317)

Page budget 170 chars including "Confirm: more (i/n)"; dwell
ceiling 6 s per page (Longer-prompts accessibility 9 s, documented
exception); player-paced lore pages and Geno lesson/domain beats
exempt (Confirm-advanced). Lore no longer pins 29-44 s; arrival
detail banners page instead of 49-61 chars/sec. Priority queue
single slot: Important (quest/victory) > Talk (speaker lines) >
Routine (arrival) > Low (churn/callouts); lower priority waits in
one pending slot. XP pop-ups defer under a live banner, no award
lost. TTS decoupled: page turns do not restart speech, banner
expiry does not stop speech mid-sentence (voice hold), new dialogue
still interrupts.

## E3 Quest physical activity audit (this PR)

Required route audit, click-through vs physical:

| Beat | Before | Now |
| --- | --- | --- |
| Opening order + fight | dialogue choices at counter, then fight | unchanged (teaching; choices are the order) |
| Recovery errand | 5 exterior examines + 5 interior beats at one spot (pre-Dec 13) | physical since Dec 13/PR4: travel west route, enter Miss Ramen door, walk to June's counter, cook the #812 in the cooking modal. Look-around inspection is optional menu content, no XP/progression |
| Seal loop x14 | travel, enter shop, walk to counter, order, fight | already physical; unchanged |
| Golden rematch / Domain charge | enter Market counter, order, fight, Confirm spend | already physical; unchanged |
| Convergence | 7 Confirm presses at one circle spot | FIXED here: each bowl offered standing at its own visible seat on the disc (7 recessed seats, material_kit), prompt names the seat by compass word; walk around the disc. Steps/save/XP/unlock unchanged |
| Susano gate choice | Confirm at circle | unchanged (single deliberate choice, not a tour) |

Optional content, reported not changed (progression change would be
needed): 20 story quests advance by counter/Market visits and
dialogue choices; their NPCs have no world bodies (human review
orphan finding, option 5). Moving them into the world changes
trigger clocks/pacing, so it is skipped here and stays a Boss
decision. Historical examines and Betty's tour are optional
inspections with no required progression. No deliveries or
investigations exist on the required route.

## Human-constrained scenarios (host approximation)

Vision-only bots remain Boss's Dec 1 direction; these host checks
approximate the four scenarios with screen-text derivations only
(quest line, guide, banner pages, prompts). They are not human
evidence and do not replace Boss playtesting.

- Wanderer: post-seal-1, ignore objective. Guidance fades,
  acknowledgement lines change wording twice, then quiet; collapsed
  guide stays <=300 chars. (E1 suite)
- Reader: fresh route text fits budgets: current step <=140 in
  collapsed guide, banner pages <=170, dwell <=6 s/page, six-step
  list only in journal. (E1+E2 suites)
- Shopper: enter shop, leave without fighting; counter prompt and
  exit line derive from position. (Existing shop-visit suites;
  E3 suite re-checks prompt derivation shape)
- Lost player: faded guidance recalled by one Explore press;
  Quest line, arrow, expanded guide return. (E1 suite)

## Text metrics before/after

- Standing guide: about 1,300-1,700 chars -> <=300 collapsed.
- Guide head worst case: 782-char paragraph -> current step only.
- Banner page: up to 510 chars pinned 29-44 s -> <=170/page, 6 s.
- Arrival banner: 341-424 chars at 49-61 chars/sec -> paged.
- Simultaneous surfaces: banner + XP card -> one at a time.

## Device shots owed (Boss's Pixel)

1. Collapsed guide post-seal-1 and Explore recall expansion.
2. Acknowledgement lines after wandering about 3/6 minutes.
3. Lore banner paging suffix and Confirm page turn.
4. Arrival banner paging in a new district.
5. XP card appearing after a banner clears (not stacked).
6. Convergence disc seats and seat prompt at gameplay camera.
7. Miss Ramen counter cook prompt (errand physical route).

## Remaining Phase F/G

F: full regression + Android build + multiplayer checks (1/2/4/12,
disconnect, touch, phone controllers) + Pixel frame/thermal +
save compatibility proof. G: visual evidence, revised registry
(Phase C/D lane), human playthrough checklist, honest outstanding
list. Human acceptance targets (Boss doc section 23) remain
proposed, not measured.
