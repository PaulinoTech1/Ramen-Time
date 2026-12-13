# Ramen Society: the world theme

Status: canon direction from the project owner, 2026-12-13. Quest and
city work should root each event in one of the strands below. If this
note disagrees with code, the code is what ships and this note is the
intent.

## The owner's direction (verbatim)

> keep building out the quests with the central theme that ramen is the
> focal point of society however, not everyone interacts with ramen the
> same, some people are poor and only can afford cheap ramen, there is
> pharmaceutical ramen, theoretical ramen, Philosophical  ramen,
> Quantitative analysis of ramen, romantic dates around ramen, Conspiracy
> theories based on ramen, Like how some statistician stated no 2 snow
> flakes are the same no 2 bowls of ramen share the same folds of
> noodles. In this world people compute fluid dynamic simulations on
> boiling water to optimize the cooking process of ramen. Chemistry is
> also the pursuit of improving ramen through pH evaluation of broth and
> the molecular structure of noodles. There is a clash in terms of
> approaches to ramen whether a mathematical and lab engineered ramen can
> beat home cooked ramen. There are also crazy people who believe the
> folds of ramen noodles encode the secrets of the universe. There are
> mathematicians that look at the topologic structure of ramen noodles
> just as fun pursuit of math. The economy is measure in the distribution
> of ramen. Every store is a ramen shop, ramen is considered magic to
> some people they believe the right ramen bowl brings good luck.

Standing rules that go with it:

- Quests are engaging events the player plays, never question-answering.
- Exploration needs a reason of its own, not an XP directive.
- Bosses stay hard; the player is built up instead.

## How to tell it

- Each strand is something the player does: finds, cooks, measures,
  follows, chooses. Reading is the garnish, not the meal.
- Town history comes through places and objects: a stamped ladle, a
  ticket stub, what a street used to be, an old rivalry between two
  carts. Leave gaps. One line that implies a story beats a paragraph
  that explains it.
- Nobody in Worcester is wrong to care about ramen the way they do. The
  game can laugh with the theorist and the believer, never at the person
  who can only afford the cheap bowl.

## Strands, what already exists, what carries them next

"Exists" was found by reading or searching the code on 2026-12-13; an
entry marked (search) was found by a keyword search only and is worth a
second look before building on it.

| Strand | Already in the game | Quest that carries it next |
|---|---|---|
| Cheap ramen, being poor | Sister Jo's lunch table and Abe's late extruder (city pantry) | Q0 Solo Bowl |
| Every store is a ramen shop | District ramen shops grant regional ingredients on first taste (`complete_game_cohesion.h`) | Q1 The Right Ramen (existing) |
| Luck, ramen as magic | `fortune.h`, ajitama lore | Q2 Soft Soul (existing), Q12 Alleyway Chairman |
| Romantic dates | `winter_romance.h` | Q3 Two Bowls in Winter (existing), Q14 Unfinished Table |
| Quantitative analysis, statistics | Q4 beats (rain prediction, base rates); `technocopia.h` (search) | Q4 The Topology of Rain |
| No two bowls share the same folds; noodle topology for fun | Q4 and Q5 beats mention topology and taxonomy | Q5 The Last Noodle |
| Lab-engineered vs home-cooked | `debate.h`; Q6 four-ajitama debate beats; Q7 OPTIMAL RAMEN spreadsheet | Q6 The Great Ramen Debate |
| Fluid dynamics on boiling water | `pressure_challenge.h`, Convection Shoyu | Q7 The Perfect Pressure (partly playable) |
| Chemistry: broth pH, noodle molecules | `technocopia.h` pH analysis and research quests | Q8 The Stolen Broth (prove a copy by its broth) |
| Pharmaceutical ramen | `docs/design/engineering-medical-ramen.md`, `medicinal-bowl-quest.md` | Q9 The Medicinal Bowl |
| Philosophical ramen | Q10 listening beats | Q10 The Listening Bowl |
| Theoretical ramen | Q16 "the perfect bowl does not exist yet, but it could" | Q16 The Impossible Ramen Order |
| Folds encode the universe | Nothing yet | Q19 The Fourth Chair (what she believed about the folds) |
| Home cooking, a recipe passed down | Nothing yet | Q20 The Recipe of Someone Who Is Gone |
| Conspiracy theories | Nothing yet | Q21 The Great Chicken Sit-In |
| Economy measured in ramen distribution | Noodle Tickets currency | Q22 The Ramen That Never Arrived |
| Ramen tied to place, hour, weather | City pantry: eight vendors, each with hours, one rain-only, each rumor pointing to the next | Exploration, not a quest |

Quests already playable as events: Q13 Restaurant at 2:13 AM, Q15 The
Ramen That Saved the Restaurant, Q17 Noodles in the Storm, Q18 The Broth
Orchestra, Q23 The Last Bowl of Worcester. Q11 Fourth Egg Syndrome is in
review.

The quest column is a plan, not a commitment. Swap freely when a quest
plays better with another strand; keep each strand carried by at least
one thing the player does.
