// One quest record, many views (R1 data model, step M1). This header
// holds the record table the journal, derivation, guidance, and the
// story engine read; the old story table is gone (deleted in R1 M5
// step 5) and kQuestRegistry (gameplay/quests.h) keeps only identity,
// categories, length, and registry rewards. The cross-check suite
// (tests/r1_record_crosscheck_tests.cpp) proves every field below
// against the registry and the captured story oracle.
//
// What moved verbatim: quest id, title, categories, length; story
// beats and branch options (text, ending, result, needsVictory);
// story npc keys (as legacy target keys); registry and option reward
// names (as typed catalog indices); the loadout grants from the
// Session quest-number switch (as typed catalog indices).
//
// What is newly authored here: description, objectiveTemplate, stage
// labels, hand-built stage summaries, and venue keys. New prose is
// C2 safe (it names no boss) and keeps the canon firewall (Kuru Kuru
// name only, no menu, price, or ticket data). nextQuest is -1 for
// all 24 records: no chain is invented. No quest ending is invented:
// hand-built summaries paraphrase existing scene text, and stage
// text for story quests is the old beat text verbatim.
//
// What is deliberately NOT here: derivation of fine stage state (a
// later step), the single grant function (a later step; the old
// grantStoryLoadoutRewards switch and storyChoose name resolution
// stay in place), the target resolver (a later step), and any
// campaign record (phase 2). The stage-gated dialogue override list
// ships with zero entries, so no dialogue line changes.
//
// Build decisions where the design left a gap, each flagged for the
// coordinator: QuestClock gains a Driver value, because the design
// says hand-built quests use their driver's own clock but the
// specified enum has no value for it (used by quests 2 and 3; quests
// 0 and 1 use CounterVisits, which is their driver's clock).
// QuestTarget gains a key field, because the design's Venue kind
// needs a venue key string and its legacy Npc kind needs a free
// string key, and the specified struct has no string field. Branch
// and result stages carry empty text: the branch menu and the result
// are the option texts, which live verbatim in kQuestOptions, and a
// single result string would wrongly pick one option's outcome.
// Hand-built stage counts follow rendered content (hospital stages,
// narrative nodes, fortune pages, winter moments), not the native
// value ranges: completion is the lifecycle stage, not a fine stage.
// Quest 7's record reward covers the switch grants only; the
// pressure_broth ingredient stays with the challenge grant path
// (H4, Boss gated). The legendary bowl stays a derived predicate
// over all 20 story quests, not a per-quest reward.
#pragma once
#include <array>
#include <string>
#include "boss_registry.h"
#include "bowls.h"
#include "ingredients.h"
#include "quests.h"
#include "soy.h"
#include "techniques.h"
#include "worcester_npcs.h"
#include "world.h"
namespace ramen {
// Quest kind: which family drives the quest. Campaign records arrive
// in phase 2; the 24 records here are Story and HandBuilt only.
enum class QuestKind { Story, HandBuilt, Campaign };
// Quest driver: the persisted record that advances the quest. One
// driver per quest; the driver is the single writer of transitions.
enum class QuestDriver { QuestLog, Hospital, Narrative, Fortune, Winter, BossProgress, Convergence, MissRamen, Progress };
// Quest trigger: where and when the quest can advance. Counter and
// Market preserve the existing StoryTrigger semantics.
enum class QuestTrigger { Counter, Market, World, Defeat, Victory, Always };
// Quest clock: which persisted counter is the quest's clock. Driver
// means the driver's own clock (see the header note above).
enum class QuestClock { CounterVisits, MarketVisits, WorldClock, None, Driver };
// Target kinds. A target role names what the objective points at
// without naming it in prose; display text resolves at display time.
enum class TargetKind { None, Npc, Venue, BossGate, Place, Circle };
// A target role. For Npc, table selects the NPC home: 0 roster
// (NpcId), 1 chat speaker (kChatNames index), 2 walk-up speaker
// (kWalkupSpots index), 3 Southbridge NPC (SouthbridgeNpcId), 4
// story character (legacy free string key, in key, ref -1). For
// Venue, ref is an AreaId and key is the venue key. For BossGate,
// ref is a BossId and side names the guarded gate (-1 west, +1 east,
// -2 south, +2 north, 0 no gate). For Place, ref is an AreaId. For
// Circle, ref selects the circle definition in its owning module.
struct QuestTarget { TargetKind kind; int table; int ref; int side; const char* key; };
inline constexpr QuestTarget kNoTarget{TargetKind::None,0,-1,0,nullptr};
// A typed reward: indices into the existing catalogs, never strings.
// -1 means no grant of that kind. No field can express a Domain
// unlock, by construction.
struct QuestReward { int soy; int achievement; int bowl; int technique; int ingredient; int seal; };
inline constexpr QuestReward kNoReward{-1,-1,-1,-1,-1,-1};
// Dialogue hooks: who fronts the quest, which stages carry the
// branch and the result (indices within the quest's stage range, or
// -1), and who the player returns to. Handover is None for quests
// that complete in place.
struct QuestDialogue { QuestTarget giver; int branchStage; int resultStage; QuestTarget handover; };
// How a stage advances: Visit (clock threshold), Choice (branch
// option picked), Event (driver event), Victory (boss defeat),
// Examine (interaction count). A Choice advanceParam is 0, except
// the chain quests (5, 8, 11, 13, 15, 17, 20, 22, 23): the branch stage carries the marks
// step mask and the result stage carries the marks flag bit (0 when
// the quest has no flag). R1 M5 step 4 moved the per-header marks
// encoding constants into these values; the chain accessors read
// them from the stage definitions.
enum class StageAdvance { Visit, Choice, Event, Victory, Examine };
// One fine stage. objectiveText empty means "use the record's
// objectiveTemplate"; target None means "use defaultTarget";
// completionText, when present, lives only on the terminal stage.
// Branch stages carry optionsOffset/optionCount into kQuestOptions;
// other stages carry 0/0, except the result stage, which shares its
// branch stage's option range (the result is per option).
struct QuestStageDef {
 const char* label; const char* text; const char* objectiveText; QuestTarget target;
 const char* completionText; StageAdvance advanceKind; int advanceParam; int optionsOffset; int optionCount;
};
// One branch option, moved from the old story table: text, ending, and
// result verbatim, reward as a typed QuestReward, needsVictory kept.
struct QuestOptionDef { const char* text; int ending; const char* result; QuestReward reward; bool needsVictory; };
// One authored quest record. Field order follows the design: stable
// identity, kind and driver, display prose, stage range, target,
// chain link, reward, dialogue hooks, trigger and clock, and the
// no-target reason (empty means a target is required).
struct QuestRecord {
 const char* id; QuestKind kind; QuestDriver driver; const char* title; const char* description;
 unsigned categories; QuestLength length; const char* objectiveTemplate;
 int stageOffset; int stageCount; QuestTarget defaultTarget; int nextQuest; QuestReward reward;
 QuestDialogue dialogueHooks; QuestTrigger trigger; QuestClock clockKind; const char* noTargetReason;
};
inline constexpr int kQuestStageCount=114;
inline constexpr int kQuestOptionCount=65;
// The shared stage table, in quest index order. Hand-built stages
// first (quests 0..3, offsets 0..24), then story stages (quests
// 4..23, offsets 25..113). Hand-built stage text summarizes the
// native scene; story stage text is the old beat text verbatim.
inline constexpr std::array<QuestStageDef,kQuestStageCount> kQuestStages{{
 // Quest 0 Solo Bowl: hospital stages (gameplay/hospital.h).
 {"Unseen","A young man orders two bowls to go. He says the hospital ramen is no good.","",kNoTarget,"",StageAdvance::Event,0,0,0},
 {"Routine","The same young man orders two bowls to go, like always.","",kNoTarget,"",StageAdvance::Event,1,0,0},
 {"Changed","The order changes to one bowl. No explanation follows.","",kNoTarget,"",StageAdvance::Event,2,0,0},
 {"Epilogue","The young man sits alone, eating one bowl quietly. His life continues.","",kNoTarget,"",StageAdvance::Event,3,0,0},
 // Quest 1 The Right Ramen: narrative nodes (gameplay/narrative.h).
 {"The right ramen","A customer compares portions at the specials board, looking for the right ramen. Cats, he says, are not for him.","",kNoTarget,"",StageAdvance::Event,0,0,0},
 {"An empty bowl?","The customer orders the smallest portion and tells the stray cat the bowl is all gone, while he keeps eating.","",kNoTarget,"",StageAdvance::Event,1,0,0},
 {"Room by the stool","The stray returns, and the customer moves his foot so it can sit on the warm tile beside the stool.","",kNoTarget,"",StageAdvance::Event,2,0,0},
 {"A separate bowl","The customer asks about the separate bowl for the cat, prepared for the cat and never from the human broth.","",kNoTarget,"",StageAdvance::Event,3,0,0},
 {"The last portion","The customer gives his last portion to the stray, leaving his own spoon dry.","",kNoTarget,"",StageAdvance::Event,4,0,0},
 {"A familiar place","The stray settles by his stool without being called, and the customer keeps the space open beside him.","",kNoTarget,"",StageAdvance::Event,5,0,0},
 // Quest 2 The Soft Soul: fortune pages (gameplay/fortune.h).
 {"Ramen divination","At the Market entrance, a woman throws ramen onto a washable floor panel and studies the arrangement of noodles.","",kNoTarget,"",StageAdvance::Event,0,0,0},
 {"FORTUNE TELLER","You will find a soft soul. One you should befriend.","",kNoTarget,"",StageAdvance::Event,1,0,0},
 {"A quiet departure","She gathers her bowl and walks away, without explaining the words.","",kNoTarget,"",StageAdvance::Event,2,0,0},
 // Quest 3 Two Bowls in Winter: first arc moments (gameplay/winter_romance.h).
 {"The spare stool","Two adults reach for the same spare stool on a cold winter visit, and conversation begins with fogged glasses.","",kNoTarget,"",StageAdvance::Event,0,0,0},
 {"The table they keep finding","Mira and Eli share the table and ordinary meals across winter visits, talking about small things.","",kNoTarget,"",StageAdvance::Event,1,0,0},
 {"An ordinary question","Mira asks whether the next bowl could be a date, and Eli says yes, without a speech.","",kNoTarget,"",StageAdvance::Event,2,0,0},
 {"Two keys, one shelf","Mira and Eli share a little home now, and a stray named Pip has begun visiting their courtyard.","",kNoTarget,"",StageAdvance::Event,3,0,0},
 {"A third place at home","Mira and Eli choose to adopt Pip together, with a separate portion prepared for the cat.","",kNoTarget,"",StageAdvance::Event,4,0,0},
 {"Next winter's bowls","Mira and Eli are still together the following winter, with Pip asleep between their books.","",kNoTarget,"",StageAdvance::Event,5,0,0},
 // Quest 3 continued: Year Two moments.
 {"A second summer","Mira and Eli share iced ramen at their Canal table while Pip naps in the shade.","",kNoTarget,"",StageAdvance::Event,0,0,0},
 {"The shelf, again","A year later, Mira and Eli still disagree amiably about the shelf, and let it wait over ramen.","",kNoTarget,"",StageAdvance::Event,1,0,0},
 {"A quiet anniversary","Mira and Eli mark a year together simply, with a bowl of ramen and no fuss.","",kNoTarget,"",StageAdvance::Event,2,0,0},
 {"Spring, again","The home is more settled, the plant has survived the winter, and Pip has a favorite sunny spot.","",kNoTarget,"",StageAdvance::Event,3,0,0},
 {"Pip's second home","Pip has fully settled into the household, with a small bed by the books.","",kNoTarget,"",StageAdvance::Event,4,0,0},
 {"Another winter's bowls","Another winter, still together, still disagreeing about the shelf, with Pip asleep between their books.","",kNoTarget,"",StageAdvance::Event,5,0,0},
// Quest 4 The Topology of Rain: stages 25..28, options 0..2; branch advanceParam 3 is the gutter survey step mask (rain_survey.h)
{"Beat 1", "A mathematician is at the counter with a notebook full of curves. He predicts it will rain. He has predicted rain every day this week.", "", kNoTarget, "", StageAdvance::Visit, 4, 0, 0},
{"Beat 2", "His model is sophisticated. His methodology, he admits when pressed, is not. 'The base rate,' he says, 'is a detail.'", "", kNoTarget, "", StageAdvance::Visit, 5, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 0, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 0, 3},
// Quest 5 The Last Noodle: stages 29..33, options 3..5
{"Beat 1", "A student at the counter is classifying noodles. Her taxonomy has forty categories. Ramen is, she explains, a subset of a subset of a subset.", "", kNoTarget, "", StageAdvance::Visit, 7, 0, 0},
{"Beat 2", "She has added a category for noodles that are also pasta, and a category for pasta that is also ramen, and a footnote explaining why both categories are necessary.", "", kNoTarget, "", StageAdvance::Visit, 8, 0, 0},
{"Beat 3", "She looks at the taxonomy for a long time. 'The map is not the meal,' she says. 'But the map is very good.'", "", kNoTarget, "", StageAdvance::Visit, 9, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 3, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 3, 3},
// Quest 6 The Great Ramen Debate: stages 34..38, options 6..8; branch advanceParam 3 is the floor step mask (debate_floor.h)
{"Beat 1", "Three teams from the university are arguing at the next table. The topic: the rule against four ajitama on one bowl. One team defends it. One attacks it. The third is trying to prove the chickens are the problem.", "", kNoTarget, "", StageAdvance::Visit, 4, 0, 0},
{"Beat 2", "The defending team says the restriction is reasonable because almost nobody needs four ajitama. The attacking team asks what harm one person eating four eggs has ever caused. Nobody has an answer.", "", kNoTarget, "", StageAdvance::Visit, 5, 0, 0},
{"Beat 3", "The third team presents a diagram of a chicken. It is labeled EXHIBIT A. A chicken walks past the window carrying an egg. Nobody says anything.", "", kNoTarget, "", StageAdvance::Visit, 6, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 6, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 6, 3},
// Quest 7 The Perfect Pressure: stages 39..43, options 9..11
{"Beat 1", "Two engineers from the university are at the counter with a pressure cooker and a clipboard. They have a spreadsheet titled OPTIMAL RAMEN. The ramen in front of them has never been tasted.", "", kNoTarget, "", StageAdvance::Visit, 1, 0, 0},
{"Beat 2", "They explain the model: energy, time, cost, all minimized. The bowl is the output. One of them says, 'Taste is a variable we have not yet parameterized.'", "", kNoTarget, "", StageAdvance::Visit, 2, 0, 0},
{"Beat 3", "You taste it. It is hot, it is technically ramen, and it tastes like a spreadsheet. The engineers watch you eat and take notes on your face.", "", kNoTarget, "", StageAdvance::Visit, 3, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 9, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 9, 3},
// Quest 8 The Stolen Broth: stages 44..48, options 12..15
{"Beat 1", "A restaurant owner is at the counter, not eating. Someone leaked his broth recipe. A rival is selling it.", "", kNoTarget, "", StageAdvance::Visit, 10, 0, 0},
{"Beat 2", "The trail is thin: a former employee, a shared supplier, a recipe that looks similar but is not identical. He does not know whether it is theft or coincidence.", "", kNoTarget, "", StageAdvance::Visit, 11, 0, 0},
{"Beat 3", "He has heard the employee kept notes. He has not gone looking. 'If they took the words,' he says, 'they did not take the hands.'", "", kNoTarget, "", StageAdvance::Visit, 12, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 12, 4},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 12, 4},
// Quest 9 The Medicinal Bowl: stages 49..52, options 16..18
{"Beat 1", "A researcher from the medical school is at the counter with a stack of papers. She is studying whether ramen ingredients have measurable effects. She is careful about every word.", "", kNoTarget, "", StageAdvance::Visit, 10, 0, 0},
{"Beat 2", "Her results are modest: a warm meal, a calm hour, a measurable drop in stress. A colleague has published larger claims. The colleague's data is, she says carefully, 'optimistic.'", "", kNoTarget, "", StageAdvance::Visit, 11, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 16, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 16, 3},
// Quest 10 The Listening Bowl: stages 53..56, options 19..21
{"Beat 1", "A practitioner of active listening is at the counter. She does not order. She listens to the room.", "", kNoTarget, "", StageAdvance::Visit, 13, 0, 0},
{"Beat 2", "A regular tells her about his week. She asks one question. He talks for twenty minutes and leaves lighter.", "", kNoTarget, "", StageAdvance::Visit, 14, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 19, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 19, 3},
// Quest 11 Fourth Egg Syndrome: stages 57..60, options 22..24
{"Beat 1", "A group of activists is organizing at the counter. They want to liberate a restaurant by defeating its chicken. Their plan has a flowchart. The flowchart has a chicken on it.", "", kNoTarget, "", StageAdvance::Visit, 13, 0, 0},
{"Beat 2", "They have tried everything except the obvious. Posters, petitions, a strongly worded letter. The chicken has not responded.", "", kNoTarget, "", StageAdvance::Visit, 14, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 22, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 12, 22, 3},
// Quest 12 The Alleyway Chairman: stages 61..64, options 25..27; branch advanceParam 3 is the approach step mask, result advanceParam 12 is the earned-option mask (alley_chairman.h)
{"Beat 1", "A cat is sitting in the alley behind the market, watching the door. The regulars call it the Chairman. It does not move for anyone.", "", kNoTarget, "", StageAdvance::Visit, 1, 0, 0},
{"Beat 2", "The Chairman has accepted a tribute of broth. It has not acknowledged the tribute. The regulars consider this a good sign.", "", kNoTarget, "", StageAdvance::Visit, 2, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 25, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 12, 25, 3},
// Quest 13 The Restaurant at 2:13 AM: stages 65..68, options 28..30; branch advanceParam 3 is the chain step mask, result advanceParam 0 carries no flag bit
{"Beat 1", "A customer swears there is a ramen shop that opens at 2:13 AM and is gone by morning. Nobody else has seen it. The customer has a receipt.", "", kNoTarget, "", StageAdvance::Visit, 2, 0, 0},
{"Beat 2", "You go at 2:13 AM. The street is empty. Then, for a moment, there is a light in a doorway that was dark a second ago. Then it is dark again.", "", kNoTarget, "", StageAdvance::Visit, 3, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 28, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 28, 3},
// Quest 14 The Unfinished Table: stages 69..73, options 31..33
{"Beat 1", "An older customer comes to the counter every week and orders the same bowl. Today he orders it and does not eat it. He leaves it on the table.", "", kNoTarget, "", StageAdvance::Visit, 16, 0, 0},
{"Beat 2", "The bowl is for someone who is not coming. He does not say who. He sits with it for an hour, then leaves.", "", kNoTarget, "", StageAdvance::Visit, 17, 0, 0},
{"Beat 3", "He comes back. The bowl is the same. He eats half of it this time, slowly, and says, 'It was her favorite. It still is.'", "", kNoTarget, "", StageAdvance::Visit, 18, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 31, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 31, 3},
// Quest 15 The Ramen That Saved the Restaurant: stages 74..78, options 34..37; branch advanceParam 3 is the chain step mask, result advanceParam 4 is the solid flag bit
{"Beat 1", "A restaurant across town is struggling. The owner is at the counter, doing the math on a napkin. The math is not kind.", "", kNoTarget, "", StageAdvance::Visit, 16, 0, 0},
{"Beat 2", "You taste the food. It is good. The problem is not the ramen. The problem is that nobody knows it is there.", "", kNoTarget, "", StageAdvance::Visit, 17, 0, 0},
{"Beat 3", "The owner enters a local competition. The prize is a feature in the paper. The competition is, the regulars warn you, 'not exactly fair.'", "", kNoTarget, "", StageAdvance::Visit, 18, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 34, 4},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 4, 34, 4},
// Quest 16 The Impossible Ramen Order: stages 79..82, options 38..40
{"Beat 1", "A customer has been trying to order the perfect bowl for two hours. The perfect bowl, he explains, does not exist yet, but it could.", "", kNoTarget, "", StageAdvance::Visit, 20, 0, 0},
{"Beat 2", "He has a list of requirements. The list contradicts itself in three places. He is aware of this. 'That is the point,' he says.", "", kNoTarget, "", StageAdvance::Visit, 21, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 38, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 38, 3},
// Quest 17 Noodles in the Storm: stages 83..86, options 41..43
{"Beat 1", "A storm has flooded the streets. The delivery riders are still out. One of them is at the counter, soaked, eating with both hands.", "", kNoTarget, "", StageAdvance::Visit, 20, 0, 0},
{"Beat 2", "The riders have a system: one holds the umbrella, one carries the bowls, one knows the high ground. The city is underwater and the ramen is still hot.", "", kNoTarget, "", StageAdvance::Visit, 21, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 41, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 12, 41, 3},
// Quest 18 The Broth Orchestra: stages 87..90, options 44..46
{"Beat 1", "A music student is at the counter with a score. She is composing a piece for a broth orchestra. The instruments are pots.", "", kNoTarget, "", StageAdvance::Visit, 23, 0, 0},
{"Beat 2", "The first rehearsal is a disaster. The pots are out of tune, the timing is off, and the audience is confused. She is delighted.", "", kNoTarget, "", StageAdvance::Visit, 24, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 0, 44, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 44, 3},
// Quest 19 The Fourth Chair: stages 91..95, options 47..50
{"Beat 1", "Four friends have been meeting at the counter for years. Today there are three. The fourth chair is empty.", "", kNoTarget, "", StageAdvance::Visit, 23, 0, 0},
{"Beat 2", "They do not talk about it. They order four bowls anyway. The fourth bowl sits on the table, steaming, untouched.", "", kNoTarget, "", StageAdvance::Visit, 24, 0, 0},
{"Beat 3", "One of them says, 'She would have liked this one.' Another says, 'She did. She told me.' They eat in silence for a while, and then they laugh about something she said.", "", kNoTarget, "", StageAdvance::Visit, 25, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 47, 4},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 47, 4},
// Quest 20 The Recipe of Someone Who Is Gone: stages 96..99, options 51..53
{"Beat 1", "A chef has lost a recipe. Not misplaced it: lost it. The notebook is gone, and the dish exists only in her memory, which is good but not perfect.", "", kNoTarget, "", StageAdvance::Visit, 27, 0, 0},
{"Beat 2", "She reconstructs it from taste, from habit, from the way her hands remember the work. The new version is close. It is not the same.", "", kNoTarget, "", StageAdvance::Visit, 28, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 51, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 51, 3},
// Quest 21 The Great Chicken Sit-In: stages 100..103, options 54..56; branch advanceParam 3 is the sit-in step mask, result advanceParam 12 is the earned-option mask (chicken_sitin.h)
{"Beat 1", "A group is sitting outside a restaurant, peacefully, in protest of the chicken. They have signs. The signs say, in several languages, that four ajitama is a human right.", "", kNoTarget, "", StageAdvance::Visit, 4, 0, 0},
{"Beat 2", "The chicken has arrived. It is sitting outside the restaurant too, peacefully, in protest of the protesters. It has an egg. Nobody knows whose side the egg is on.", "", kNoTarget, "", StageAdvance::Visit, 5, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 54, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 12, 54, 3},
// Quest 22 The Ramen That Never Arrived: stages 104..107, options 57..59
{"Beat 1", "An employee of a ramen shop has taken an order from a customer who never arrived. The bowl is on the counter, getting cold.", "", kNoTarget, "", StageAdvance::Visit, 27, 0, 0},
{"Beat 2", "The employee does not throw it away. She waits. The bowl is for someone, and someone is, somewhere, on their way.", "", kNoTarget, "", StageAdvance::Visit, 28, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 57, 3},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 0, 57, 3},
// Quest 23 The Last Bowl of Worcester: stages 108..113, options 60..64; branch advanceParam 3 is the chain step mask, result advanceParam 4 is the praise flag bit
{"Beat 1", "An elderly chef has announced a competition: the last bowl of Worcester. The judges are everyone who has ever cooked ramen in this city.", "", kNoTarget, "", StageAdvance::Visit, 30, 0, 0},
{"Beat 2", "The competitors arrive: the engineers with their pressure cooker, the mathematician with his rain, the philosopher with his taxonomy, the doctor with her careful data.", "", kNoTarget, "", StageAdvance::Visit, 31, 0, 0},
{"Beat 3", "The chef tastes every bowl. She says nothing. She writes one word on a card for each. The cards are sealed.", "", kNoTarget, "", StageAdvance::Visit, 32, 0, 0},
{"Beat 4", "On the last day, she opens the cards. Most of them say the same word: 'close.' One of them says a different word. She does not say whose.", "", kNoTarget, "", StageAdvance::Visit, 33, 0, 0},
{"The branch", "", "", kNoTarget, "", StageAdvance::Choice, 3, 60, 5},
{"Result", "", "", kNoTarget, "", StageAdvance::Choice, 4, 60, 5},
}};
// The shared branch-option table, in quest index order. Every entry
// is one story option moved verbatim (reward converted to typed indices).
inline constexpr std::array<QuestOptionDef,kQuestOptionCount> kQuestOptions{{
// Quest 4
{"Show him the log", 3, "You show him the log: the water went where the puddles said it would, and his calls hit about one drop in six. He stares at it. 'The rain is not the hard part,' he says quietly. 'Knowing when I am right is.'", QuestReward{-1,2,-1,-1,-1,-1}, false},
{"Encourage him", 4, "He founds the noodle meteorology department. It has one member, one umbrella, and a grant. It rains.", kNoReward, false},
{"Wait for the specific prediction", 3, "He makes one extraordinarily specific prediction. It appears to come true. You cannot tell whether it was skill, luck, or the rain being everywhere. Neither can he.", kNoReward, false},
// Quest 5
{"Boundaries are ambiguous; that is fine", 1, "She accepts that the boundary is ambiguous, and that the ambiguity is the interesting part. She eats a bowl without classifying it. It is, she reports, good.", QuestReward{-1,3,-1,-1,-1,-1}, false},
{"The taxonomy was a shelter", 2, "She withdraws the paper. You find her notes in the recycling, the categories crossed out one by one, until only one line remains: 'I wanted it to make sense.'", QuestReward{-1,3,-1,-1,-1,-1}, false},
{"It becomes the official standard", 4, "Her framework becomes the official standard. Every restaurant in Worcester must now classify its noodles. She is dissatisfied. 'They missed the footnote,' she says.", QuestReward{-1,3,-1,-1,-1,-1}, false},
// Quest 6
{"The restriction is unjustified: no harm was established", 1, "You lay out the argument cleanly: no harm, no basis, and the enforcement is the problem, not the eggs. The sponsor leaves you the Clear Table Shoyu that was already on the table. It is thin and very salty.", QuestReward{7,-1,-1,-1,-1,-1}, false},
{"The restriction is reasonable: almost nobody needs four", 3, "The room agrees, reluctantly, that the rule is probably fine. The chicken outside finishes its egg. Nothing changes.", kNoReward, false},
{"The chickens are the problem", 4, "The third team wins on a technicality when a chicken wanders onto the stage carrying an egg. The organizers debate whether it has standing. The debate continues.", kNoReward, false},
// Quest 7
{"Add tasting data to the objective", 1, "They add a column for taste. The next bowl is worse on paper and better in every way that matters. They send you home with a jar of the Boiler Tare the pressure house already reduces.", QuestReward{8,-1,-1,-1,-1,-1}, false},
{"Tell them the model is the achievement", 4, "They declare the terrible ramen an achievement in efficient cooking and frame the spreadsheet. The university gives them a grant. They send you home with a jar of Boiler Tare anyway. The pressure house was already reducing it.", QuestReward{8,-1,-1,-1,-1,-1}, false},
{"Ask a chef to taste it", 1, "The chef tastes it, says nothing for a long moment, then shows them the difference between a number and a bowl. They send you home with a jar of the Boiler Tare the pressure house already reduces.", QuestReward{8,-1,-1,-1,-1,-1}, false},
// Quest 8
{"Reconciliation and licensing", 1, "The rival admits it, apologizes, and licenses the recipe properly. The two restaurants start sharing a supplier. He gives you a bottle of Supplier's Shoyu from the drum both kitchens were already buying.", QuestReward{9,-1,-1,-1,-1,-1}, false},
{"It was betrayal", 2, "The employee does not apologize. The owner stops cooking the dish entirely. The recipe is retired, and the dining room is quieter for it.", kNoReward, false},
{"Insufficient evidence", 3, "The evidence never quite proves it. He keeps cooking. Some nights he wonders. The rival keeps selling. Nobody knows.", kNoReward, false},
{"The recipe becomes universal", 4, "He publishes the recipe himself. Within a week, every restaurant in Worcester is selling it, and none of them can agree on whose it is. He gives you a bottle of Supplier's Shoyu from that same drum. 'It was never mine,' he says. 'The supplier was pouring it for both of us.'", QuestReward{9,-1,-1,-1,-1,-1}, false},
// Quest 9
{"Responsible science", 1, "She publishes the modest results, with all the caveats attached. A small lab cites them. She gives you the Vinegar Tare she has been measuring. The label has the date and what she is not claiming.", QuestReward{10,-1,-1,-1,-1,-1}, false},
{"The fraud is exposed", 2, "The colleague's data does not hold. The lab loses its funding, and the researcher loses her collaborator. She keeps the careful work. It is not enough, and it is everything.", kNoReward, false},
{"Inconclusive", 3, "The results stay inconclusive. She keeps studying. The bottle she gives you is the same Vinegar Tare, labeled with a question mark and a date. She is still measuring it.", QuestReward{10,-1,-1,-1,-1,-1}, false},
// Quest 10
{"Comfort", 1, "She stays. The regular comes back. The room is a little warmer, and nobody can say exactly why.", kNoReward, false},
{"Skepticism", 3, "A customer says listening is not a skill, it is just not talking. She nods, and listens to him say it for ten minutes. He leaves confused.", kNoReward, false},
{"Unclear", 3, "Nobody is sure what happened. The regular is calmer. The practitioner orders a bowl, finally, and eats it quietly.", kNoReward, false},
// Quest 11
{"Liberation", 1, "The chicken is defeated, and the restaurant serves four ajitama to anyone who asks. The restaurant serves the four-egg bowl with the Four-Egg Tare it already kept for a heavy order. The activists did not brew it.", QuestReward{11,-1,-1,-1,-1,-1}, true},
{"Philosophical victory", 1, "The restaurant starts questioning the restriction in public. The rule bends, then breaks, without a fight. The rule bends. The restaurant sends you the Four-Egg Tare it was already keeping for that bowl.", QuestReward{11,-1,-1,-1,-1,-1}, false},
{"Everyone orders three", 4, "Everyone orders three ajitama at once. Nothing happens. The organizers declare it a victory. The chicken, somewhere, is unimpressed.", kNoReward, false},
// Quest 12
{"The Chairman accepts", 1, "The Chairman allows you to sit nearby. It is the highest honor the alley offers. You are, for the first time, a regular.", QuestReward{-1,4,-1,-1,-1,-1}, false},
{"The Chairman declines", 3, "The Chairman leaves without a sound. You are not sure whether you were judged or simply ignored. The regulars shrug. 'It happens,' one says.", QuestReward{-1,4,-1,-1,-1,-1}, false},
{"The Chairman is just a cat", 4, "You say it out loud. The regulars stare. The Chairman blinks, slowly, and the alley goes quiet. You have said the unsayable, and the cat has heard you.", QuestReward{-1,4,-1,-1,-1,-1}, false},
// Quest 13
{"It was a pop-up", 1, "It was a pop-up, run by a chef who only cooks when she cannot sleep. She serves you a bowl at 2:13 AM. The After-Close Shoyu on her station is the tare she mixes for herself. She gives you a bottle because you were there.", QuestReward{12,-1,-1,-1,-1,-1}, false},
{"It is empty by day", 3, "The shop is there and it is not there. You find a bowl, still warm, on a table that was empty. You eat it. The receipt says 2:13 AM.", QuestReward{12,-1,-1,-1,-1,-1}, false},
{"An underground competition", 4, "It is an underground ramen competition, judged in secret, at 2:13 AM, by people who take ramen very seriously and sleep very little. You are invited to judge. The bowl you taste is extraordinary.", QuestReward{12,-1,-1,-1,-1,-1}, false},
// Quest 14
{"Quiet remembrance", 2, "He keeps coming. The bowl stays half-eaten, some weeks. The counter keeps a place for him. Nobody rushes him.", kNoReward, false},
{"A new friendship", 1, "Another regular starts sitting with him. They do not talk much. Some weeks, the bowl is finished.", kNoReward, false},
{"He stops appearing", 3, "One week he does not come. The counter keeps his place for a month, then lets it go. Nobody knows whether he moved, or healed, or simply stopped.", kNoReward, false},
// Quest 15
{"Recovery", 1, "The restaurant wins the competition on the strength of the broth alone. The paper runs the feature. The dining room fills. The owner gives you The Regular's Shoyu, the heavy tare those regulars were already drinking. The paper did not invent it.", QuestReward{13,-1,-1,-1,-1,-1}, false},
{"A cooperative", 1, "Three struggling restaurants merge their kitchens and share a dining room. None of them closes. The owner gives you The Regular's Shoyu. All three kitchens were already pouring it.", QuestReward{13,-1,-1,-1,-1,-1}, false},
{"Closure", 2, "The restaurant closes. The owner keeps the recipes in a box and says she will cook them again someday, for someone. The regulars find a new place. It is not the same.", kNoReward, false},
{"An accidental fame", 4, "A critic comes by mistake, eats the wrong thing, and loves it. The restaurant is famous by Friday. The owner gives you The Regular's Shoyu the regulars already know, and does not ask how the critic found the door.", QuestReward{13,-1,-1,-1,-1,-1}, false},
// Quest 16
{"A practical compromise", 1, "The cook makes him a bowl that meets most of the requirements. He eats it, considers, and says, 'It is technically ramen.' It is the highest praise he has ever given.", QuestReward{-1,5,-1,-1,-1,-1}, false},
{"Absurd perfection", 4, "The cook attempts the impossible order. The bowl that results is not ramen, exactly, but it is extraordinary, and the customer weeps. 'Technically,' he says, 'it is ramen.'", QuestReward{-1,5,-1,-1,-1,-1}, false},
{"A philosophical disaster", 3, "The philosopher at the next table hears about the order and spends an hour explaining why it cannot exist. The customer orders a second bowl. The philosopher orders one too.", QuestReward{-1,5,-1,-1,-1,-1}, false},
// Quest 17
{"A successful delivery", 1, "Every bowl arrives hot. The riders dry off at the counter and the cook gives them the good seats. One of them gives you the Rider's Tare they already pack so a shove does not empty the bag.", QuestReward{14,-1,-1,-1,-1,-1}, false},
{"A partial success", 3, "Most of the bowls arrive. One does not. The customer who lost theirs gets a free bowl and a story. The riders give you the Rider's Tare from the bag anyway.", QuestReward{14,-1,-1,-1,-1,-1}, false},
{"A community response", 1, "The neighborhood organizes: umbrellas, boats, a chain of hands passing bowls over the flood. The ramen arrives. The storm does not matter. The riders give you the Rider's Tare they were already packing.", QuestReward{14,-1,-1,-1,-1,-1}, false},
// Quest 18
{"Artistic success", 1, "The performance works. The pots ring, the broth steams, and the audience, to their surprise, is moved. The Pot-Room Shoyu was already on the pot shelf. She gives you that bottle for staying through the rehearsal.", QuestReward{15,-1,-1,-1,-1,-1}, false},
{"An enormous performance", 4, "The performance expands: fifty pots, a choir, a fog machine. It is absurd and it is magnificent. She gives you the Pot-Room Shoyu that was on the shelf before the choir showed up.", QuestReward{15,-1,-1,-1,-1,-1}, false},
{"A quiet failure", 2, "The performance does not sell. She keeps composing anyway, in a smaller room, for fewer people. The music is still good. It is not enough, and it is everything.", kNoReward, false},
// Quest 19
{"Reconciliation", 1, "The fourth friend comes back. The chair is not empty anymore. Nobody makes a speech. The cook brings an extra bowl, just in case.", QuestReward{-1,7,-1,-1,-1,-1}, false},
{"A separation", 2, "They stop coming together. The chairs stay, but the table is different. The counter remembers them anyway.", QuestReward{-1,7,-1,-1,-1,-1}, false},
{"A romantic revelation", 5, "Two of them have been in love for years and never said it. They say it now, over the fourth bowl, and the table erupts. The empty chair is, finally, not the point.", QuestReward{-1,7,-1,-1,-1,-1}, false},
{"Ambiguous", 3, "The fourth chair stays empty. Some weeks it feels like a loss. Some weeks it feels like a promise. The friends keep coming, and the bowl keeps steaming.", QuestReward{-1,7,-1,-1,-1,-1}, false},
// Quest 20
{"An approximation", 3, "The dish is close enough that the regulars cannot tell, and different enough that she can. She keeps both versions on the menu: the original, and the one she remembers.", kNoReward, false},
{"A new recipe", 1, "The reconstruction becomes its own dish, better in some ways, and she stops mourning the original. 'It was never the recipe,' she says. 'It was the hands.'", kNoReward, false},
{"The original is gone", 2, "She cannot reconstruct it. The dish is retired. The notebook is never found. She cooks something else, and it is good, and it is not the dish.", kNoReward, false},
// Quest 21
{"An ordinary explanation", 3, "Someone explains the rule calmly, and everyone goes home. The chicken stays. The egg stays. Nothing is resolved, and nothing needs to be.", kNoReward, false},
{"An absurd escalation", 4, "More chickens arrive. Then more protesters. The street is full of sitting beings, and nobody is moving, and the restaurant serves three ajitama to everyone, just in case.", kNoReward, false},
{"Order four ajitama", 4, "You walk in and order four ajitama on one bowl. The chicken stands up. The sit-in is over. The fight is on.", QuestReward{16,-1,-1,-1,-1,-1}, false},
// Quest 22
{"A mundane explanation", 3, "The customer comes in, an hour late, apologizing. The bowl is remade. The cold one is eaten by the staff. It is fine.", kNoReward, false},
{"A sad ending", 2, "The customer never comes. The employee eats the bowl herself, standing up, in the back. It is the best bowl of her shift.", kNoReward, false},
{"Unclear", 3, "Nobody ever finds out. The bowl is gone by closing. The employee keeps the ticket, just in case.", kNoReward, false},
// Quest 23
{"The human answer", 1, "The winning bowl is the one that tastes like someone made it for a person, not a prize. The chef hands you The Old Chef's Shoyu from her station. She has poured it for years. 'For the hands,' she says.", QuestReward{17,-1,-1,-1,-1,-1}, false},
{"Academic absurdity", 4, "The mathematician wins with a bowl that is, technically, a proof. The chef eats it and says, 'It is correct.' She hands you The Old Chef's Shoyu from her station. She was pouring it before the contest.", QuestReward{17,-1,-1,-1,-1,-1}, false},
{"A romantic revelation", 5, "Two competitors, rivals for years, discover they have been cooking for each other all along. The chef hands you The Old Chef's Shoyu from her station. 'For the table,' she says.", QuestReward{17,-1,-1,-1,-1,-1}, false},
{"Bittersweet retirement", 2, "The chef announces this is her last competition. The room is quiet. She hands you The Old Chef's Shoyu from her station. 'For the next one,' she says.", QuestReward{17,-1,-1,-1,-1,-1}, false},
{"Your bowl earns the highest praise", 1, "The card with the different word is yours. It says 'remember.' The chef hands you The Old Chef's Shoyu from her station. 'You cooked like you were feeding someone,' she says. 'That is the whole of it.'", QuestReward{17,-1,-1,-1,-1,-1}, false},
}};
// The quest record table, in registry index order (0..23). Indices
// never move: RTQUEST persists arrays indexed by quest position.
// Venue targets use the authored venue keys below; story targets use
// the legacy Npc key carrying the old npc string verbatim, flagged
// for replacement by a real NPC reference when that character gains
// a record. Giver equals defaultTarget for every record here.
inline constexpr std::array<QuestRecord,kQuestCount> kQuestRecords{{
 {"solo_bowl",QuestKind::HandBuilt,QuestDriver::Hospital,"Solo Bowl","A young man orders two bowls to go at the counter, visit after visit. The routine, and what happens to it, is the whole story.",kQuestSad|kQuestAmbiguous,QuestLength::Long,"{target} is where he orders. Square plays his scene through at the counter.",0,4,{TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"kuru_kuru_counter"},-1,QuestReward{-1,0,-1,-1,-1,-1},{{TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"kuru_kuru_counter"},-1,-1,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"right_ramen",QuestKind::HandBuilt,QuestDriver::Narrative,"The Right Ramen","A customer at the counter keeps comparing portions, looking for the right ramen. A stray cat keeps finding the warm tile beside his stool.",kQuestHappy|kQuestAmbiguous,QuestLength::Long,"{target} is where he compares portions. Square plays the scene through at the counter.",4,6,{TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"kuru_kuru_counter"},-1,kNoReward,{{TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"kuru_kuru_counter"},-1,-1,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"soft_soul",QuestKind::HandBuilt,QuestDriver::Fortune,"The Soft Soul","A woman at the Market entrance reads ramen thrown on a floor panel. She offers one prediction and no explanation.",kQuestAmbiguous|kQuestHappy,QuestLength::Medium,"{target} is where the reading happens. Hear the prediction and let it stand unexplained.",10,3,{TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"market_entrance"},-1,QuestReward{-1,6,-1,-1,-1,-1},{{TargetKind::Venue,0,static_cast<int>(AreaId::Market),0,"market_entrance"},-1,-1,kNoTarget},QuestTrigger::Market,QuestClock::Driver,""},
 {"two_bowls_winter",QuestKind::HandBuilt,QuestDriver::Winter,"Two Bowls in Winter","Mira and Eli keep finding the same Canal table across the seasons. Their story runs on visits, not on anything the player decides for them.",kQuestRomantic|kQuestHappy,QuestLength::Long,"{target} is where the story unfolds across the seasons. Keep returning and follow the moments as they come.",13,12,{TargetKind::Venue,0,static_cast<int>(AreaId::Canal),0,"copper_spoon_canal_table"},-1,QuestReward{-1,1,-1,-1,-1,-1},{{TargetKind::Venue,0,static_cast<int>(AreaId::Canal),0,"copper_spoon_canal_table"},-1,-1,kNoTarget},QuestTrigger::World,QuestClock::Driver,""},
 {"topology_rain",QuestKind::Story,QuestDriver::QuestLog,"The Topology of Rain","A mathematician at the counter predicts rain every day from a model that skips the base rate. Watch the predictions against the weather, then decide what to tell him.",kQuestCrazy|kQuestAmbiguous,QuestLength::Medium,"{target} predicts rain. Hear the model, check the log, and decide what to say.",25,4,{TargetKind::Npc,4,-1,0,"The mathematician"},-1,QuestReward{-1,2,-1,-1,-1,-1},{{TargetKind::Npc,4,-1,0,"The mathematician"},2,3,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"last_noodle",QuestKind::Story,QuestDriver::QuestLog,"The Last Noodle","A student at the counter is sorting noodles into forty categories. The taxonomy grows; the meal waits.",kQuestSad|kQuestAmbiguous,QuestLength::Long,"{target} is sorting noodles. Bring her samples from the city's noodle makers.",29,5,{TargetKind::Npc,4,-1,0,"The student"},-1,QuestReward{-1,3,-1,-1,-1,-1},{{TargetKind::Npc,4,-1,0,"The student"},3,4,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"great_debate",QuestKind::Story,QuestDriver::QuestLog,"The Great Ramen Debate","University teams argue the four-ajitama rule at the next table. Pick a position, support it with evidence, then hold the floor in the courtyard while the other teams throw objections.",kQuestCrazy|kQuestHappy,QuestLength::Medium,"{target} are arguing the four-ajitama rule. Take a position, support it with evidence, then hold the floor.",34,5,{TargetKind::Npc,4,-1,0,"The debate teams"},-1,QuestReward{static_cast<int>(Soy::Dialectic),-1,-1,-1,-1,-1},{{TargetKind::Npc,4,-1,0,"The debate teams"},3,4,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"perfect_pressure",QuestKind::Story,QuestDriver::QuestLog,"The Perfect Pressure","Two engineers model the optimal ramen and never taste it. Taste the result, then decide what belongs in the objective.",kQuestCrazy|kQuestHappy,QuestLength::Medium,"{target} have modeled the optimal ramen. Taste it and decide what the model is missing.",39,5,{TargetKind::Npc,4,-1,0,"The engineers"},-1,QuestReward{static_cast<int>(Soy::Convection),-1,3,4,-1,-1},{{TargetKind::Npc,4,-1,0,"The engineers"},3,4,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"stolen_broth",QuestKind::Story,QuestDriver::QuestLog,"The Stolen Broth","A restaurant owner believes his broth recipe was leaked to a rival. Follow the thin trail, then decide what the evidence supports.",kQuestAmbiguous|kQuestHappy,QuestLength::Medium,"{target} believes a recipe was leaked. Gather evidence in the city for the lab bench.",44,5,{TargetKind::Npc,4,-1,0,"The restaurant owner"},-1,QuestReward{static_cast<int>(Soy::OpenBroth),-1,2,-1,3,-1},{{TargetKind::Npc,4,-1,0,"The restaurant owner"},3,4,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"medicinal_bowl",QuestKind::Story,QuestDriver::QuestLog,"The Medicinal Bowl","A medical-school researcher studies ramen ingredients with careful words and modest results. A colleague publishes larger claims from more optimistic data.",kQuestSad|kQuestHappy,QuestLength::Long,"{target} studies ramen ingredients. Hear the careful results and decide what to make of the larger claims.",49,4,{TargetKind::Npc,4,-1,0,"The lab researcher"},-1,QuestReward{static_cast<int>(Soy::Antivenom),-1,-1,-1,14,-1},{{TargetKind::Npc,4,-1,0,"The lab researcher"},2,3,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"listening_bowl",QuestKind::Story,QuestDriver::QuestLog,"The Listening Bowl","A practitioner sits at the counter and listens instead of ordering. The room talks; she asks one question at a time.",kQuestAmbiguous|kQuestHappy,QuestLength::Short,"{target} listens instead of ordering. Sit with the room and see what listening does.",53,4,{TargetKind::Npc,4,-1,0,"The practitioner"},-1,kNoReward,{{TargetKind::Npc,4,-1,0,"The practitioner"},2,3,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"fourth_egg",QuestKind::Story,QuestDriver::QuestLog,"Fourth Egg Syndrome","Activists with a flowchart want to liberate a restaurant from the four-ajitama rule. Posters and petitions have not moved the chicken.",kQuestCrazy,QuestLength::Medium,"{target} want the restaurant liberated. Lead their march to a beaten chicken, then face it or give the speech.",57,4,{TargetKind::Npc,4,-1,0,"The activists"},-1,QuestReward{static_cast<int>(Soy::Static),-1,-1,-1,4,-1},{{TargetKind::Npc,4,-1,0,"The activists"},2,3,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"alleyway_chairman",QuestKind::Story,QuestDriver::QuestLog,"The Alleyway Chairman","A cat sits in the alley behind the Market, watching the door. The regulars call it the Chairman, and it does not move for anyone.",kQuestCrazy|kQuestHappy,QuestLength::Medium,"{target} watches the Market's side door. Take a saucer from the regulars' crate and get it there without the cat seeing you move.",61,4,{TargetKind::Npc,4,-1,0,"The cat"},-1,QuestReward{-1,4,-1,-1,-1,-1},{{TargetKind::Npc,4,-1,0,"The cat"},2,3,kNoTarget},QuestTrigger::Market,QuestClock::MarketVisits,""},
 {"restaurant_213",QuestKind::Story,QuestDriver::QuestLog,"The Restaurant at 2:13 AM","A customer swears a ramen shop opens at 2:13 AM and is gone by morning. Go at 2:13 AM and see what the street shows you.",kQuestCrazy|kQuestAmbiguous,QuestLength::Medium,"{target} may or may not exist. Go at 2:13 AM and see what the street shows.",65,4,{TargetKind::Npc,4,-1,0,"The shop at 2:13 AM"},-1,QuestReward{static_cast<int>(Soy::Midnight),-1,-1,-1,-1,-1},{{TargetKind::Npc,4,-1,0,"The shop at 2:13 AM"},2,3,kNoTarget},QuestTrigger::Market,QuestClock::MarketVisits,""},
 {"unfinished_table",QuestKind::Story,QuestDriver::QuestLog,"The Unfinished Table","An older customer orders the same bowl every week and does not eat it. The bowl is for someone who is not coming.",kQuestSad|kQuestRomantic,QuestLength::Long,"{target} orders the same bowl every week. Sit with the routine and let the story come.",69,5,{TargetKind::Npc,4,-1,0,"The older customer"},-1,kNoReward,{{TargetKind::Npc,4,-1,0,"The older customer"},3,4,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"saved_restaurant",QuestKind::Story,QuestDriver::QuestLog,"The Ramen That Saved the Restaurant","A struggling restaurant owner does the math on a napkin, and the math is not kind. Taste the food, help with the competition, and see whether the room fills.",kQuestHappy|kQuestSad,QuestLength::Long,"{target} is doing the math on a napkin. Taste the food, help with the competition, and see how it ends.",74,5,{TargetKind::Npc,4,-1,0,"The struggling restaurant"},-1,QuestReward{static_cast<int>(Soy::Hearth),-1,-1,-1,8,-1},{{TargetKind::Npc,4,-1,0,"The struggling restaurant"},3,4,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"impossible_order",QuestKind::Story,QuestDriver::QuestLog,"The Impossible Ramen Order","A customer has spent two hours ordering a bowl that does not exist yet. His list of requirements contradicts itself, on purpose.",kQuestCrazy,QuestLength::Short,"{target} has chased the perfect bowl for two hours. Hear the requirements and decide what is possible.",79,4,{TargetKind::Npc,4,-1,0,"The customer"},-1,QuestReward{-1,5,-1,-1,-1,-1},{{TargetKind::Npc,4,-1,0,"The customer"},2,3,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"noodles_storm",QuestKind::Story,QuestDriver::QuestLog,"Noodles in the Storm","A storm has flooded the streets and the delivery riders are still out. Their system keeps the ramen hot; the flood keeps coming.",kQuestHappy,QuestLength::Medium,"{target} are still out in the storm. Hear how the system works and follow the night to its end.",83,4,{TargetKind::Npc,4,-1,0,"The delivery riders"},-1,QuestReward{static_cast<int>(Soy::Storm),-1,-1,-1,2,-1},{{TargetKind::Npc,4,-1,0,"The delivery riders"},2,3,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"broth_orchestra",QuestKind::Story,QuestDriver::QuestLog,"The Broth Orchestra","A music student is composing for an orchestra of pots. The first rehearsal is a disaster, and she is delighted.",kQuestCrazy|kQuestHappy,QuestLength::Medium,"{target} is composing for pots. Hear the rehearsal and decide what the performance becomes.",87,4,{TargetKind::Npc,4,-1,0,"The music student"},-1,QuestReward{static_cast<int>(Soy::Resonant),-1,-1,-1,-1,-1},{{TargetKind::Npc,4,-1,0,"The music student"},2,3,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"fourth_chair",QuestKind::Story,QuestDriver::QuestLog,"The Fourth Chair","Four friends meet at the counter; today there are three, and the fourth chair is empty. They order four bowls anyway.",kQuestRomantic|kQuestSad|kQuestAmbiguous,QuestLength::Long,"{target} have met for years. Sit with the empty chair and follow the story through.",91,5,{TargetKind::Npc,4,-1,0,"The four friends"},-1,QuestReward{-1,7,-1,-1,-1,-1},{{TargetKind::Npc,4,-1,0,"The four friends"},3,4,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"recipe_gone",QuestKind::Story,QuestDriver::QuestLog,"The Recipe of Someone Who Is Gone","A chef has lost a recipe, not misplaced it. She rebuilds it from taste and habit, and the new version is close but not the same.",kQuestSad|kQuestHappy,QuestLength::Medium,"{target} has lost a recipe. Find what the dish left in the city; what you bring back decides what survives.",96,4,{TargetKind::Npc,4,-1,0,"The chef"},-1,kNoReward,{{TargetKind::Npc,4,-1,0,"The chef"},2,3,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"chicken_sitin",QuestKind::Story,QuestDriver::QuestLog,"The Great Chicken Sit-In","Protesters sit outside a restaurant for the right to four ajitama on one bowl. Then a chicken arrives and sits down too.",kQuestCrazy,QuestLength::Medium,"{target} sit in front of the Market's counter. Sit with them and save the chicken's eggs before they crack against the counter.",100,4,{TargetKind::Npc,4,-1,0,"The protesters"},-1,QuestReward{static_cast<int>(Soy::Shellguard),-1,-1,-1,-1,-1},{{TargetKind::Npc,4,-1,0,"The protesters"},2,3,kNoTarget},QuestTrigger::Market,QuestClock::MarketVisits,""},
 {"ramen_never_arrived",QuestKind::Story,QuestDriver::QuestLog,"The Ramen That Never Arrived","An employee holds a bowl for a customer who never arrived. She waits, because the bowl is for someone.",kQuestAmbiguous|kQuestSad,QuestLength::Medium,"{target} holds a bowl for ticket 31. Follow the customer's evening through the city.",104,4,{TargetKind::Npc,4,-1,0,"The employee"},-1,kNoReward,{{TargetKind::Npc,4,-1,0,"The employee"},2,3,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
 {"last_bowl",QuestKind::Story,QuestDriver::QuestLog,"The Last Bowl of Worcester","An elderly chef announces a competition for the last bowl of Worcester. The judges are everyone who has ever cooked ramen in this city.",kQuestHappy|kQuestCrazy,QuestLength::Long,"{target} has announced the last bowl of Worcester. Register, cook an entry, and see the judging.",108,6,{TargetKind::Npc,4,-1,0,"The elderly chef"},-1,QuestReward{static_cast<int>(Soy::Harmony),-1,5,-1,-1,-1},{{TargetKind::Npc,4,-1,0,"The elderly chef"},4,5,kNoTarget},QuestTrigger::Counter,QuestClock::CounterVisits,""},
}};
// Structural validity of one target role. Npc tables 0..3 check the
// reference is present (ref >= 0); their upper bounds live in tables
// this header does not include, and the cross-check suite asserts no
// M1 target uses them. Full range validation for those tables lands
// with the resolver, when real NPC targets appear.
inline bool questTargetValid(const QuestTarget& t) {
 switch(t.kind) {
  case TargetKind::None: return t.table==0 && t.ref==-1 && t.side==0 && t.key==nullptr;
  case TargetKind::Npc:
   if(t.table<0 || t.table>4 || t.side!=0) return false;
   if(t.table==4) return t.ref==-1 && t.key!=nullptr && *t.key!=0;
   return t.ref>=0 && t.key==nullptr;
  case TargetKind::Venue: return t.table==0 && t.ref>=0 && t.ref<kWorldAreas && t.side==0 && t.key!=nullptr && *t.key!=0;
  case TargetKind::BossGate: return t.table==0 && t.ref>=0 && t.ref<kBossCount && (t.side>=-2 && t.side<=2) && t.key==nullptr;
  case TargetKind::Place: return t.table==0 && t.ref>=0 && t.ref<kWorldAreas && t.side==0 && t.key==nullptr;
  case TargetKind::Circle: return t.table==0 && t.ref>=0 && t.side==0 && t.key==nullptr;
 }
 return false;
}
inline bool validQuestReward(const QuestReward& r) {
 if(r.soy!=-1 && (r.soy<1 || r.soy>=static_cast<int>(kSoy.size()))) return false; // 0 is Soy::None, never a grant
 if(r.achievement!=-1 && (r.achievement<0 || r.achievement>=kAchievementCount)) return false;
 if(r.bowl!=-1 && (r.bowl<0 || r.bowl>=static_cast<int>(kBowls.size()))) return false;
 if(r.technique!=-1 && (r.technique<0 || r.technique>=static_cast<int>(kTechniques.size()))) return false;
 if(r.ingredient!=-1 && (r.ingredient<0 || r.ingredient>=static_cast<int>(kIngredients.size()))) return false;
 if(r.seal!=-1 && (r.seal<0 || r.seal>=kBossCount)) return false;
 return true;
}
// C2 check: no authored or moved prose in these tables may name a
// boss, by display name or by short name (the Golden Chicken rematch
// and Susano names included, via the registry itself).
inline bool questTextNamesBoss(const char* text) {
 if(text==nullptr || *text==0) return false;
 const std::string s(text);
 for(const auto& def:kBossDefs) {
  if(def.displayName!=nullptr && s.find(def.displayName)!=std::string::npos) return true;
  const char* shortName=bossShortNameCStr(def.id);
  if(shortName!=nullptr && *shortName!=0 && s.find(shortName)!=std::string::npos) return true;
 }
 return false;
}
inline bool validQuestRecords() {
 if(!validQuestDefs()) return false;
 std::array<bool,static_cast<std::size_t>(kQuestStageCount)> stageUsed{};
 std::array<bool,static_cast<std::size_t>(kQuestOptionCount)> optionUsed{};
 for(int i=0;i<kQuestCount;i++) {
  const auto& rec=kQuestRecords[static_cast<std::size_t>(i)];
  if(rec.id==nullptr || *rec.id==0 || rec.title==nullptr || *rec.title==0) return false;
  if(rec.description==nullptr || *rec.description==0 || rec.objectiveTemplate==nullptr || *rec.objectiveTemplate==0) return false;
  if(rec.categories==0 || rec.categories>31u) return false;
  if(static_cast<int>(rec.kind)<0 || static_cast<int>(rec.kind)>2) return false;
  if(static_cast<int>(rec.driver)<0 || static_cast<int>(rec.driver)>8) return false;
  if(static_cast<int>(rec.trigger)<0 || static_cast<int>(rec.trigger)>5) return false;
  if(static_cast<int>(rec.clockKind)<0 || static_cast<int>(rec.clockKind)>4) return false;
  for(int j=i+1;j<kQuestCount;j++) if(std::string(rec.id)==kQuestRecords[static_cast<std::size_t>(j)].id) return false;
  if(rec.kind==QuestKind::Story && rec.driver!=QuestDriver::QuestLog) return false;
  if(rec.kind==QuestKind::HandBuilt && rec.driver!=QuestDriver::Hospital && rec.driver!=QuestDriver::Narrative && rec.driver!=QuestDriver::Fortune && rec.driver!=QuestDriver::Winter) return false;
  if(rec.kind==QuestKind::Campaign && rec.driver!=QuestDriver::BossProgress && rec.driver!=QuestDriver::Convergence && rec.driver!=QuestDriver::MissRamen && rec.driver!=QuestDriver::Progress) return false;
  if(rec.kind==QuestKind::Story) {
   const bool counterPair=rec.trigger==QuestTrigger::Counter && rec.clockKind==QuestClock::CounterVisits;
   const bool marketPair=rec.trigger==QuestTrigger::Market && rec.clockKind==QuestClock::MarketVisits;
   if(!counterPair && !marketPair) return false;
  }
  if(rec.stageOffset<0 || rec.stageCount<=0 || rec.stageOffset+rec.stageCount>kQuestStageCount) return false;
  if(rec.nextQuest!=-1 && (rec.nextQuest<0 || rec.nextQuest>=kQuestCount || rec.nextQuest==i)) return false;
  if(!questTargetValid(rec.defaultTarget) || !validQuestReward(rec.reward)) return false;
  if(rec.noTargetReason==nullptr) return false;
  if(questTextNamesBoss(rec.description) || questTextNamesBoss(rec.objectiveTemplate)) return false;
  const auto& hooks=rec.dialogueHooks;
  if(!questTargetValid(hooks.giver) || !questTargetValid(hooks.handover)) return false;
  if(hooks.branchStage!=-1 && (hooks.branchStage<0 || hooks.branchStage>=rec.stageCount)) return false;
  if(hooks.resultStage!=-1 && (hooks.resultStage<0 || hooks.resultStage>=rec.stageCount)) return false;
  if((hooks.branchStage<0)!=(hooks.resultStage<0)) return false;
  if(hooks.branchStage>=0 && (hooks.resultStage!=hooks.branchStage+1 || hooks.resultStage!=rec.stageCount-1)) return false;
  bool anyTarget=rec.defaultTarget.kind!=TargetKind::None;
  int lastVisit=-1;
  for(int s=0;s<rec.stageCount;s++) {
   const auto& stage=kQuestStages[static_cast<std::size_t>(rec.stageOffset+s)];
   if(stageUsed[static_cast<std::size_t>(rec.stageOffset+s)]) return false; // ranges partition the table
   stageUsed[static_cast<std::size_t>(rec.stageOffset+s)]=true;
   if(stage.label==nullptr || *stage.label==0 || stage.text==nullptr || stage.objectiveText==nullptr || stage.completionText==nullptr) return false;
   if(!questTargetValid(stage.target)) return false;
   if(stage.target.kind!=TargetKind::None) anyTarget=true;
   if(questTextNamesBoss(stage.label) || questTextNamesBoss(stage.text) || questTextNamesBoss(stage.completionText)) return false;
   if(stage.advanceKind==StageAdvance::Visit || stage.advanceKind==StageAdvance::Event) {
    if(stage.text[0]==0) return false;
   }
   if(stage.advanceKind==StageAdvance::Choice) {
    if(stage.text[0]!=0) return false; // branch content lives in the options
    if(s!=hooks.branchStage && s!=hooks.resultStage) return false;
   }
   if(stage.advanceKind==StageAdvance::Visit) {
    if(stage.advanceParam<=lastVisit) return false; // Visit thresholds strictly increase
    lastVisit=stage.advanceParam;
   }
   if(stage.advanceKind==StageAdvance::Choice) {
    // R1 M5 step 4: the chain quests carry their marks encoding in
    // the Choice advanceParams (branch 3, result 0 or 4); every other
    // Choice stage carries 0. The validator pins the values exactly.
    // Quests 11 (the march, fourth_egg_march.h), 12 (the Chairman,
    // alley_chairman.h), 17 (the storm ride, storm_delivery.h) and 21
    // (the sit-in, chicken_sitin.h) carry the
    // step mask 3 on their branch and the earned-option mask 12 on
    // their result.
    const bool chainBranch=(i==4 || i==5 || i==6 || i==8 || i==9 || i==10 || i==11 || i==12 || i==13 || i==14 || i==15 || i==16 || i==19 || i==7 || i==17 || i==20 || i==21 || i==22 || i==23) && s==hooks.branchStage;
    const bool chainResult=(i==15 || i==23) && s==hooks.resultStage;
    const bool earnedResult=(i==11 || i==12 || i==17 || i==21) && s==hooks.resultStage;
    if(chainBranch) { if(stage.advanceParam!=3) return false; }
    else if(chainResult) { if(stage.advanceParam!=4) return false; }
    else if(earnedResult) { if(stage.advanceParam!=12) return false; }
    else if(stage.advanceParam!=0) return false;
   }
   if(stage.advanceKind==StageAdvance::Event && stage.advanceParam<0) return false;
   if(stage.completionText[0]!=0 && s!=rec.stageCount-1) return false; // completion text only on the terminal stage
   const bool isBranchOrResult=s==hooks.branchStage || s==hooks.resultStage;
   if(!isBranchOrResult && stage.optionCount!=0) return false;
   if(isBranchOrResult) {
    if(stage.optionCount<2) return false; // every branch stage has at least 2 options
    if(stage.optionsOffset<0 || stage.optionsOffset+stage.optionCount>kQuestOptionCount) return false;
   }
  }
  if(hooks.branchStage>=0) {
   const auto& branch=kQuestStages[static_cast<std::size_t>(rec.stageOffset+hooks.branchStage)];
   const auto& result=kQuestStages[static_cast<std::size_t>(rec.stageOffset+hooks.resultStage)];
   if(branch.optionsOffset!=result.optionsOffset || branch.optionCount!=result.optionCount) return false;
   for(int o=0;o<branch.optionCount;o++) {
    if(optionUsed[static_cast<std::size_t>(branch.optionsOffset+o)]) return false; // branch ranges partition the table
    optionUsed[static_cast<std::size_t>(branch.optionsOffset+o)]=true;
   }
  }
  if(!anyTarget && rec.noTargetReason[0]==0) return false; // a targetless quest records its reason
 }
 for(bool used:stageUsed) if(!used) return false;
 for(bool used:optionUsed) if(!used) return false;
 for(const auto& opt:kQuestOptions) {
  if(opt.text==nullptr || *opt.text==0 || opt.result==nullptr || *opt.result==0) return false;
  if(opt.ending<1 || opt.ending>5) return false;
  if(!validQuestReward(opt.reward)) return false;
  if(questTextNamesBoss(opt.text) || questTextNamesBoss(opt.result)) return false;
 }
 return true;
}
// Bounds-checked readers. No production caller yet; the cross-check
// suite and later view steps use these instead of raw indexing.
inline const QuestRecord* questRecord(int quest) {
 if(quest<0 || quest>=kQuestCount) return nullptr;
 return &kQuestRecords[static_cast<std::size_t>(quest)];
}
inline const QuestStageDef* questStage(const QuestRecord& rec,int fine) {
 if(fine<0 || fine>=rec.stageCount) return nullptr;
 return &kQuestStages[static_cast<std::size_t>(rec.stageOffset+fine)];
}
// Stage-gated roster dialogue overrides (pattern P15): a list of
// (roster NPC, quest, fine stage range, line override) entries,
// consulted by roster talk before the rotating lines. Quest depth 3
// fills the first entries: one reaction per themed roster NPC, at
// the quest's branch stage only, so the line shows while the choice
// is waiting and stops once the quest completes. Lines name no
// reward and no undiscovered content (the lookup already requires
// the quest discovered).
struct QuestDialogueOverride { NpcId npc; int quest; int stageFirst; int stageLast; const char* line; };
inline constexpr std::array<QuestDialogueOverride,6> kQuestDialogueOverrides{{
 {NpcId::RecipeBroker,8,3,3,"\"A leaked recipe? Recipes leak the way broth spills. Someone always carries the stain.\""},
 {NpcId::KindEmployee,6,3,3,"\"The debate table is on its third hour. Nobody has ordered. Everybody is winning.\""},
 {NpcId::ConditionalFriend,9,2,2,"\"Careful claims, loud claims. I know which kind gets funded. It is not the careful kind.\""},
 {NpcId::StubbornRegular,12,2,2,"\"The cat in the alley has judged better men than you. Sit down anyway.\""},
 {NpcId::TiredEmployee,13,2,2,"\"A shop at 2:13 AM? I have worked that hour. Everything is a rumor at 2:13 AM.\""},
 {NpcId::Geno,23,4,4,"\"The last bowl. Cook like someone is waiting for it. Someone always is.\""},
}};
inline const char* questDialogueOverride(NpcId npc,int quest,int fineStage) {
 for(const auto& entry:kQuestDialogueOverrides) {
  if(entry.npc==npc && entry.quest==quest && fineStage>=entry.stageFirst && fineStage<=entry.stageLast) return entry.line;
 }
 return nullptr;
}
} // namespace ramen
