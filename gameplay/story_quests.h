#pragma once
// Data-driven story quests (Living Worcester Phases C-G). The 20 narrative
// quests that are not hand-built state machines (Solo Bowl, Right Ramen,
// Winter Romance, Soft Soul) are authored here as data: visit-gated beats
// and a branch choice, driven by one engine.
//
// Clock: the story clock is the Narrative's counter-visit count for Counter
// quests and the Market visit count for Market quests. Each beat shows on
// exactly the visit its minVisits names; the branch opens on the visit
// after the last beat and stays open until the player chooses; the result
// shows on the next visit after the choice (chosenAt). The text is a pure
// function of (log, clock); only the choice mutates state. Rewards are
// per-option: a soy sauce name grants the sauce, an achievement name
// unlocks the achievement, "" grants nothing. A reward is never combat
// power for witnessing suffering; the sauce rewards here are for a
// distinct gameplay or culinary achievement (the experiment, the debate
// victory, the delivery, the performance).
#include <array>
#include <string>
#include "arena.h"
#include "competition.h"
#include "debate.h"
#include "late_night.h"
#include "progression.h"
#include "quests.h"
#include "restaurant_quest.h"
#include "soy.h"
namespace ramen {
enum class StoryTrigger { Counter, Market };
struct StoryBeat { const char* text; int minVisits; };
struct StoryOption { const char* text; int ending; const char* result; const char* reward; bool needsVictory{false}; };
struct StoryQuestDef { int quest; StoryTrigger trigger; const char* npc; std::array<StoryBeat,5> beats; std::array<StoryOption,5> options; };
// Ending codes: 1 Happy, 2 Sad, 3 Ambiguous, 4 Crazy, 5 Romantic.
inline constexpr std::array<StoryQuestDef,20> kStoryQuests{{
 // Phase C: the first full branching quest (Convection Shoyu).
 {7,StoryTrigger::Counter,"The engineers",{{
  {"Two engineers from the university are at the counter with a pressure cooker and a clipboard. They have a spreadsheet titled OPTIMAL RAMEN. The ramen in front of them has never been tasted.",1},
  {"They explain the model: energy, time, cost, all minimized. The bowl is the output. One of them says, 'Taste is a variable we have not yet parameterized.'",2},
  {"You taste it. It is hot, it is technically ramen, and it tastes like a spreadsheet. The engineers watch you eat and take notes on your face.",3},
  {"",0},{"",0}}},{{
  {"Add tasting data to the objective",1,"They add a column for taste. The next bowl is worse on paper and better in every way that matters. They give you their experimental sauce.","Convection Shoyu"},
  {"Tell them the model is the achievement",4,"They declare the terrible ramen an achievement in efficient cooking and frame the spreadsheet. The university gives them a grant. They give you their experimental sauce anyway, for the data.","Convection Shoyu"},
  {"Ask a chef to taste it",1,"The chef tastes it, says nothing for a long moment, then shows them the difference between a number and a bowl. They give you their experimental sauce.","Convection Shoyu"},
  {"",0,"",""},{"",0,"",""}}}},
 // Phase E: the academic trio.
 {6,StoryTrigger::Counter,"The debate teams",{{
  {"Three teams from the university are arguing at the next table. The topic: the rule against four ajitama on one bowl. One team defends it. One attacks it. The third is trying to prove the chickens are the problem.",4},
  {"The defending team says the restriction is reasonable because almost nobody needs four ajitama. The attacking team asks what harm one person eating four eggs has ever caused. Nobody has an answer.",5},
  {"The third team presents a diagram of a chicken. It is labeled EXHIBIT A. A chicken walks past the window carrying an egg. Nobody says anything.",6},
  {"",0},{"",0}}},{{
  {"The restriction is unjustified: no harm was established",1,"You lay out the argument cleanly: no harm, no basis, and the enforcement is the problem, not the eggs. The sponsor hands you a bottle of Dialectic Shoyu. 'For the best reasoning,' she says.","Dialectic Shoyu"},
  {"The restriction is reasonable: almost nobody needs four",3,"The room agrees, reluctantly, that the rule is probably fine. The chicken outside finishes its egg. Nothing changes.",""},
  {"The chickens are the problem",4,"The third team wins on a technicality when a chicken wanders onto the stage carrying an egg. The organizers debate whether it has standing. The debate continues.",""},
  {"",0,"",""},{"",0,"",""}}}},
 {4,StoryTrigger::Counter,"The mathematician",{{
  {"A mathematician is at the counter with a notebook full of curves. He predicts it will rain. He has predicted rain every day this week.",4},
  {"His model is sophisticated. His methodology, he admits when pressed, is not. 'The base rate,' he says, 'is a detail.'",5},
  {"",0},{"",0},{"",0}}},{{
  {"Show him the log",3,"You show him the record: he predicted rain, and it rained, exactly as often as rain happens. He stares at it. 'The rain is not the hard part,' he says quietly. 'Knowing when I am right is.'","Base Rate"},
  {"Encourage him",4,"He founds the noodle meteorology department. It has one member, one umbrella, and a grant. It rains.",""},
  {"Wait for the specific prediction",3,"He makes one extraordinarily specific prediction. It appears to come true. You cannot tell whether it was skill, luck, or the rain being everywhere. Neither can he.",""},
  {"",0,"",""},{"",0,"",""}}}},
 {5,StoryTrigger::Counter,"The student",{{
  {"A student at the counter is classifying noodles. Her taxonomy has forty categories. Ramen is, she explains, a subset of a subset of a subset.",7},
  {"She has added a category for noodles that are also pasta, and a category for pasta that is also ramen, and a footnote explaining why both categories are necessary.",8},
  {"She looks at the taxonomy for a long time. 'The map is not the meal,' she says. 'But the map is very good.'",9},
  {"",0},{"",0}}},{{
  {"Boundaries are ambiguous; that is fine",1,"She accepts that the boundary is ambiguous, and that the ambiguity is the interesting part. She eats a bowl without classifying it. It is, she reports, good.","The Last Noodle"},
  {"The taxonomy was a shelter",2,"She withdraws the paper. You find her notes in the recycling, the categories crossed out one by one, until only one line remains: 'I wanted it to make sense.'","The Last Noodle"},
  {"It becomes the official standard",4,"Her framework becomes the official standard. Every restaurant in Worcester must now classify its noodles. She is dissatisfied. 'They missed the footnote,' she says.","The Last Noodle"},
  {"",0,"",""},{"",0,"",""}}}},
 // Phase F: the culinary trio.
 {8,StoryTrigger::Counter,"The restaurant owner",{{
  {"A restaurant owner is at the counter, not eating. Someone leaked his broth recipe. A rival is selling it.",10},
  {"The trail is thin: a former employee, a shared supplier, a recipe that looks similar but is not identical. He does not know whether it is theft or coincidence.",11},
  {"He finds the employee's notes. The recipe is his, copied in a hurry, with one step missing. 'They took the words,' he says. 'They did not take the hands.'",12},
  {"",0},{"",0}}},{{
  {"Reconciliation and licensing",1,"The rival admits it, apologizes, and licenses the recipe properly. The two restaurants start sharing a supplier. He gives you a bottle of Open Broth Shoyu, developed from the shared work.","Open Broth Shoyu"},
  {"It was betrayal",2,"The employee does not apologize. The owner stops cooking the dish entirely. The recipe is retired, and the dining room is quieter for it.",""},
  {"Insufficient evidence",3,"The evidence never quite proves it. He keeps cooking. Some nights he wonders. The rival keeps selling. Nobody knows.",""},
  {"The recipe becomes universal",4,"He publishes the recipe himself. Within a week, every restaurant in Worcester is selling it, and none of them can agree on whose it is. He gives you a bottle of Open Broth Shoyu. 'It was never mine,' he says. 'It was the city's.'","Open Broth Shoyu"},
  {"",0,"",""}}}},
 {9,StoryTrigger::Counter,"The lab researcher",{{
  {"A researcher from the medical school is at the counter with a stack of papers. She is studying whether ramen ingredients have measurable effects. She is careful about every word.",10},
  {"Her results are modest: a warm meal, a calm hour, a measurable drop in stress. A colleague has published larger claims. The colleague's data is, she says carefully, 'optimistic.'",11},
  {"",0},{"",0},{"",0}}},{{
  {"Responsible science",1,"She publishes the modest results, with all the caveats attached. A small lab cites them. She gives you a bottle of Antivenom Shoyu, developed from the careful work, with the warning printed on the label.","Antivenom Shoyu"},
  {"The fraud is exposed",2,"The colleague's data does not hold. The lab loses its funding, and the researcher loses her collaborator. She keeps the careful work. It is not enough, and it is everything.",""},
  {"Inconclusive",3,"The results stay inconclusive. She keeps studying. The bottle she gives you is labeled with a question mark and a date. 'For the work,' she says. 'Not the answer.'","Antivenom Shoyu"},
  {"",0,"",""},{"",0,"",""}}}},
 {15,StoryTrigger::Counter,"The struggling restaurant",{{
  {"A restaurant across town is struggling. The owner is at the counter, doing the math on a napkin. The math is not kind.",16},
  {"You taste the food. It is good. The problem is not the ramen. The problem is that nobody knows it is there.",17},
  {"The owner enters a local competition. The prize is a feature in the paper. The competition is, the regulars warn you, 'not exactly fair.'",18},
  {"",0},{"",0}}},{{
  {"Recovery",1,"The restaurant wins the competition on the strength of the broth alone. The paper runs the feature. The dining room fills. The owner gives you a bottle of Hearth Shoyu, from the kitchen that almost closed.","Hearth Shoyu"},
  {"A cooperative",1,"Three struggling restaurants merge their kitchens and share a dining room. None of them closes. The owner gives you a bottle of Hearth Shoyu. 'For the idea,' she says.","Hearth Shoyu"},
  {"Closure",2,"The restaurant closes. The owner keeps the recipes in a box and says she will cook them again someday, for someone. The regulars find a new place. It is not the same.",""},
  {"An accidental fame",4,"A critic comes by mistake, eats the wrong thing, and loves it. The restaurant is famous by Friday. The owner gives you a bottle of Hearth Shoyu and does not ask how it happened.","Hearth Shoyu"},
  {"",0,"",""}}}},
 // Phase G: the remaining quests.
 {10,StoryTrigger::Counter,"The practitioner",{{
  {"A practitioner of active listening is at the counter. She does not order. She listens to the room.",13},
  {"A regular tells her about his week. She asks one question. He talks for twenty minutes and leaves lighter.",14},
  {"",0},{"",0},{"",0}}},{{
  {"Comfort",1,"She stays. The regular comes back. The room is a little warmer, and nobody can say exactly why.",""},
  {"Skepticism",3,"A customer says listening is not a skill, it is just not talking. She nods, and listens to him say it for ten minutes. He leaves confused.",""},
  {"Unclear",3,"Nobody is sure what happened. The regular is calmer. The practitioner orders a bowl, finally, and eats it quietly.",""},
  {"",0,"",""},{"",0,"",""}}}},
 {11,StoryTrigger::Counter,"The activists",{{
  {"A group of activists is organizing at the counter. They want to liberate a restaurant by defeating its chicken. Their plan has a flowchart. The flowchart has a chicken on it.",13},
  {"They have tried everything except the obvious. Posters, petitions, a strongly worded letter. The chicken has not responded.",14},
  {"",0},{"",0},{"",0}}},{{
  {"Liberation",1,"The chicken is defeated, and the restaurant serves four ajitama to anyone who asks. The activists give you a bottle of Static Shoyu. 'For the fight,' they say.","Static Shoyu",true},
  {"Philosophical victory",1,"The restaurant starts questioning the restriction in public. The rule bends, then breaks, without a fight. The activists give you a bottle of Static Shoyu. 'For the argument,' they say.","Static Shoyu"},
  {"Everyone orders three",4,"Everyone orders three ajitama at once. Nothing happens. The organizers declare it a victory. The chicken, somewhere, is unimpressed.",""},
  {"",0,"",""},{"",0,"",""}}}},
 {12,StoryTrigger::Market,"The cat",{{
  {"A cat is sitting in the alley behind the market, watching the door. The regulars call it the Chairman. It does not move for anyone.",1},
  {"The Chairman has accepted a tribute of broth. It has not acknowledged the tribute. The regulars consider this a good sign.",2},
  {"",0},{"",0},{"",0}}},{{
  {"The Chairman accepts",1,"The Chairman allows you to sit nearby. It is the highest honor the alley offers. You are, for the first time, a regular.","Chairman of the Alley"},
  {"The Chairman declines",3,"The Chairman leaves without a sound. You are not sure whether you were judged or simply ignored. The regulars shrug. 'It happens,' one says.","Chairman of the Alley"},
  {"The Chairman is just a cat",4,"You say it out loud. The regulars stare. The Chairman blinks, slowly, and the alley goes quiet. You have said the unsayable, and the cat has heard you.","Chairman of the Alley"},
  {"",0,"",""},{"",0,"",""}}}},
 {13,StoryTrigger::Market,"The shop at 2:13 AM",{{
  {"A customer swears there is a ramen shop that opens at 2:13 AM and is gone by morning. Nobody else has seen it. The customer has a receipt.",2},
  {"You go at 2:13 AM. The street is empty. Then, for a moment, there is a light in a doorway that was dark a second ago. Then it is dark again.",3},
  {"",0},{"",0},{"",0}}},{{
  {"It was a pop-up",1,"It was a pop-up, run by a chef who only cooks when she cannot sleep. She serves you a bowl at 2:13 AM and gives you a bottle of Midnight Shoyu. 'For staying up,' she says.","Midnight Shoyu"},
  {"It is empty by day",3,"The shop is there and it is not there. You find a bowl, still warm, on a table that was empty. You eat it. The receipt says 2:13 AM.","Midnight Shoyu"},
  {"An underground competition",4,"It is an underground ramen competition, judged in secret, at 2:13 AM, by people who take ramen very seriously and sleep very little. You are invited to judge. The bowl you taste is extraordinary.","Midnight Shoyu"},
  {"",0,"",""},{"",0,"",""}}}},
 {14,StoryTrigger::Counter,"The older customer",{{
  {"An older customer comes to the counter every week and orders the same bowl. Today he orders it and does not eat it. He leaves it on the table.",16},
  {"The bowl is for someone who is not coming. He does not say who. He sits with it for an hour, then leaves.",17},
  {"He comes back. The bowl is the same. He eats half of it this time, slowly, and says, 'It was her favorite. It still is.'",18},
  {"",0},{"",0}}},{{
  {"Quiet remembrance",2,"He keeps coming. The bowl stays half-eaten, some weeks. The counter keeps a place for him. Nobody rushes him.",""},
  {"A new friendship",1,"Another regular starts sitting with him. They do not talk much. Some weeks, the bowl is finished.",""},
  {"He stops appearing",3,"One week he does not come. The counter keeps his place for a month, then lets it go. Nobody knows whether he moved, or healed, or simply stopped.",""},
  {"",0,"",""},{"",0,"",""}}}},
 {16,StoryTrigger::Counter,"The customer",{{
  {"A customer has been trying to order the perfect bowl for two hours. The perfect bowl, he explains, does not exist yet, but it could.",20},
  {"He has a list of requirements. The list contradicts itself in three places. He is aware of this. 'That is the point,' he says.",21},
  {"",0},{"",0},{"",0}}},{{
  {"A practical compromise",1,"The cook makes him a bowl that meets most of the requirements. He eats it, considers, and says, 'It is technically ramen.' It is the highest praise he has ever given.","Technically Ramen"},
  {"Absurd perfection",4,"The cook attempts the impossible order. The bowl that results is not ramen, exactly, but it is extraordinary, and the customer weeps. 'Technically,' he says, 'it is ramen.'","Technically Ramen"},
  {"A philosophical disaster",3,"The philosopher at the next table hears about the order and spends an hour explaining why it cannot exist. The customer orders a second bowl. The philosopher orders one too.","Technically Ramen"},
  {"",0,"",""},{"",0,"",""}}}},
 {17,StoryTrigger::Counter,"The delivery riders",{{
  {"A storm has flooded the streets. The delivery riders are still out. One of them is at the counter, soaked, eating with both hands.",20},
  {"The riders have a system: one holds the umbrella, one carries the bowls, one knows the high ground. The city is underwater and the ramen is still hot.",21},
  {"",0},{"",0},{"",0}}},{{
  {"A successful delivery",1,"Every bowl arrives hot. The riders dry off at the counter and the cook gives them the good seats. One of them gives you a bottle of Storm Shoyu. 'For the rain,' she says.","Storm Shoyu"},
  {"A partial success",3,"Most of the bowls arrive. One does not. The customer who lost theirs gets a free bowl and a story. The riders give you a bottle of Storm Shoyu anyway.","Storm Shoyu"},
  {"A community response",1,"The neighborhood organizes: umbrellas, boats, a chain of hands passing bowls over the flood. The ramen arrives. The storm does not matter. The riders give you a bottle of Storm Shoyu.","Storm Shoyu"},
  {"",0,"",""},{"",0,"",""}}}},
 {18,StoryTrigger::Counter,"The music student",{{
  {"A music student is at the counter with a score. She is composing a piece for a broth orchestra. The instruments are pots.",23},
  {"The first rehearsal is a disaster. The pots are out of tune, the timing is off, and the audience is confused. She is delighted.",24},
  {"",0},{"",0},{"",0}}},{{
  {"Artistic success",1,"The performance works. The pots ring, the broth steams, and the audience, to their surprise, is moved. She gives you a bottle of Resonant Shoyu. 'For listening,' she says.","Resonant Shoyu"},
  {"An enormous performance",4,"The performance expands: fifty pots, a choir, a fog machine. It is absurd and it is magnificent. She gives you a bottle of Resonant Shoyu.","Resonant Shoyu"},
  {"A quiet failure",2,"The performance does not sell. She keeps composing anyway, in a smaller room, for fewer people. The music is still good. It is not enough, and it is everything.",""},
  {"",0,"",""},{"",0,"",""}}}},
 {19,StoryTrigger::Counter,"The four friends",{{
  {"Four friends have been meeting at the counter for years. Today there are three. The fourth chair is empty.",23},
  {"They do not talk about it. They order four bowls anyway. The fourth bowl sits on the table, steaming, untouched.",24},
  {"One of them says, 'She would have liked this one.' Another says, 'She did. She told me.' They eat in silence for a while, and then they laugh about something she said.",25},
  {"",0},{"",0}}},{{
  {"Reconciliation",1,"The fourth friend comes back. The chair is not empty anymore. Nobody makes a speech. The cook brings an extra bowl, just in case.","The Fourth Chair"},
  {"A separation",2,"They stop coming together. The chairs stay, but the table is different. The counter remembers them anyway.","The Fourth Chair"},
  {"A romantic revelation",5,"Two of them have been in love for years and never said it. They say it now, over the fourth bowl, and the table erupts. The empty chair is, finally, not the point.","The Fourth Chair"},
  {"Ambiguous",3,"The fourth chair stays empty. Some weeks it feels like a loss. Some weeks it feels like a promise. The friends keep coming, and the bowl keeps steaming.","The Fourth Chair"},
  {"",0,"",""}}}},
 {20,StoryTrigger::Counter,"The chef",{{
  {"A chef has lost a recipe. Not misplaced it: lost it. The notebook is gone, and the dish exists only in her memory, which is good but not perfect.",27},
  {"She reconstructs it from taste, from habit, from the way her hands remember the work. The new version is close. It is not the same.",28},
  {"",0},{"",0},{"",0}}},{{
  {"An approximation",3,"The dish is close enough that the regulars cannot tell, and different enough that she can. She keeps both versions on the menu: the original, and the one she remembers.",""},
  {"A new recipe",1,"The reconstruction becomes its own dish, better in some ways, and she stops mourning the original. 'It was never the recipe,' she says. 'It was the hands.'",""},
  {"The original is gone",2,"She cannot reconstruct it. The dish is retired. The notebook is never found. She cooks something else, and it is good, and it is not the dish.",""},
  {"",0,"",""},{"",0,"",""}}}},
 {21,StoryTrigger::Market,"The protesters",{{
  {"A group is sitting outside a restaurant, peacefully, in protest of the chicken. They have signs. The signs say, in several languages, that four ajitama is a human right.",4},
  {"The chicken has arrived. It is sitting outside the restaurant too, peacefully, in protest of the protesters. It has an egg. Nobody knows whose side the egg is on.",5},
  {"",0},{"",0},{"",0}}},{{
  {"An ordinary explanation",3,"Someone explains the rule calmly, and everyone goes home. The chicken stays. The egg stays. Nothing is resolved, and nothing needs to be.",""},
  {"An absurd escalation",4,"More chickens arrive. Then more protesters. The street is full of sitting beings, and nobody is moving, and the restaurant serves three ajitama to everyone, just in case.",""},
  {"Order four ajitama",4,"You walk in and order four ajitama on one bowl. The chicken stands up. The sit-in is over. The fight is on.","Shellguard Shoyu"},
  {"",0,"",""},{"",0,"",""}}}},
 {22,StoryTrigger::Counter,"The employee",{{
  {"An employee of a ramen shop has taken an order from a customer who never arrived. The bowl is on the counter, getting cold.",27},
  {"The employee does not throw it away. She waits. The bowl is for someone, and someone is, somewhere, on their way.",28},
  {"",0},{"",0},{"",0}}},{{
  {"A mundane explanation",3,"The customer comes in, an hour late, apologizing. The bowl is remade. The cold one is eaten by the staff. It is fine.",""},
  {"A sad ending",2,"The customer never comes. The employee eats the bowl herself, standing up, in the back. It is the best bowl of her shift.",""},
  {"Unclear",3,"Nobody ever finds out. The bowl is gone by closing. The employee keeps the ticket, just in case.",""},
  {"",0,"",""},{"",0,"",""}}}},
 {23,StoryTrigger::Counter,"The elderly chef",{{
  {"An elderly chef has announced a competition: the last bowl of Worcester. The judges are everyone who has ever cooked ramen in this city.",30},
  {"The competitors arrive: the engineers with their pressure cooker, the mathematician with his rain, the philosopher with his taxonomy, the doctor with her careful data.",31},
  {"The chef tastes every bowl. She says nothing. She writes one word on a card for each. The cards are sealed.",32},
  {"On the last day, she opens the cards. Most of them say the same word: 'close.' One of them says a different word. She does not say whose.",33},
  {"",0}}},{{
  {"The human answer",1,"The winning bowl is the one that tastes like someone made it for a person, not a prize. The chef hands you a bottle of Harmony Shoyu. 'For the hands,' she says.","Harmony Shoyu"},
  {"Academic absurdity",4,"The mathematician wins with a bowl that is, technically, a proof. The chef eats it and says, 'It is correct.' She hands you a bottle of Harmony Shoyu.","Harmony Shoyu"},
  {"A romantic revelation",5,"Two competitors, rivals for years, discover they have been cooking for each other all along. The chef hands you a bottle of Harmony Shoyu. 'For the table,' she says.","Harmony Shoyu"},
  {"Bittersweet retirement",2,"The chef announces this is her last competition. The room is quiet. She hands you a bottle of Harmony Shoyu. 'For the next one,' she says.","Harmony Shoyu"},
  {"Your bowl earns the highest praise",1,"The card with the different word is yours. It says 'remember.' The chef hands you a bottle of Harmony Shoyu. 'You cooked like you were feeding someone,' she says. 'That is the whole of it.'","Harmony Shoyu"}}}},
}};
inline const StoryQuestDef* storyDef(int quest) { for(const auto& d:kStoryQuests) if(d.quest==quest) return &d; return nullptr; }
inline int storyBranchClock(const StoryQuestDef& def) { int last=0; for(const auto& b:def.beats) if(b.text[0]!=0) last=b.minVisits; return last+1; }
inline int storyOptionCount(const StoryQuestDef& def) { int n=0; for(const auto& o:def.options) if(o.text[0]!=0) n++; return n; }
inline bool storyAtBranch(const StoryQuestDef& def,int clock,const QuestLog& log) {
 // Quest 15 (the struggling restaurant) is event-gated, not visit-gated:
 // its chain is pending whenever it is active and unchosen, however many
 // visits have passed. Every other quest is visit-gated on its branch clock.
 if(def.quest==15) return log.stages[15]==2 && log.choices[15]==0;
 // Quest 23 (the Last Bowl competition) is event-gated the same way: its
 // chain is pending whenever it is active and unchosen.
 if(def.quest==23) return log.stages[23]==2 && log.choices[23]==0;
 // Quest 13 (the shop at 2:13 AM) is event-gated the same way: its chain
 // is pending whenever it is active and unchosen. The clock gate (2:13 AM)
 // lives inside the modal, not here.
 if(def.quest==13) return log.stages[13]==2 && log.choices[13]==0;
 return log.stages[static_cast<std::size_t>(def.quest)]==2 && log.choices[static_cast<std::size_t>(def.quest)]==0 && clock>=storyBranchClock(def);
}
inline const StoryQuestDef* storyPending(const QuestLog& log,int clock,StoryTrigger trigger) {
 for(const auto& def:kStoryQuests) if(def.trigger==trigger && storyAtBranch(def,clock,log)) return &def;
 return nullptr;
}
inline void storySync(QuestLog& log,int clock,StoryTrigger trigger) {
 for(const auto& def:kStoryQuests) {
  if(def.trigger!=trigger || def.beats[0].minVisits>clock) continue;
  log.discover(def.quest); log.activate(def.quest);
 }
}
// Topology of Rain: the mathematician predicts rain at every counter visit
// while the quest is active; marks[4] counts the predictions that were
// right. The total predictions is clock-3 (visits 4, 5, 6, ...).
inline void storyObserveRain(QuestLog& log,int clock,bool raining) {
 const auto q=static_cast<std::size_t>(4);
 if(log.stages[q]!=2 || clock<4) return;
 if(raining && log.marks[q]<255) log.marks[q]++;
}
inline bool storyChoose(QuestLog& log,CampaignProgress& progress,const StoryQuestDef& def,int option,int clock,bool canLiberate) {
 if(option<0 || option>=storyOptionCount(def)) return false;
 const auto& opt=def.options[static_cast<std::size_t>(option)];
 if(opt.needsVictory && !canLiberate) return false;
 const auto q=static_cast<std::size_t>(def.quest);
 if(log.choices[q]!=0 || log.stages[q]!=2) return false;
 log.choices[q]=static_cast<std::uint8_t>(option+1);
 log.chosenAt[q]=static_cast<std::uint8_t>(std::min(clock,255));
 if(!log.complete(def.quest,opt.ending)) return false;
 if(opt.reward[0]!=0) {
  const Soy s=soyByName(opt.reward);
  if(s!=Soy::None) progress.grantSoy(s);
  else for(int i=0;i<kAchievementCount;i++) if(std::string(opt.reward)==kAchievementNames[static_cast<std::size_t>(i)]) { log.unlockAchievement(i); break; }
 }
 return true;
}
inline std::string storyText(const QuestLog& log,int clock,StoryTrigger trigger,bool /*raining*/,int selection,const Debate* debate=nullptr,const RestaurantModal* restaurant=nullptr,const CompetitionModal* competition=nullptr,const LateNightModal* lateNight=nullptr,int minuteOfDay=480) {
 std::string text;
 for(const auto& def:kStoryQuests) {
  if(def.trigger!=trigger) continue;
  const auto q=static_cast<std::size_t>(def.quest);
  const auto& reg=kQuestRegistry[static_cast<std::size_t>(def.quest)];
  if(log.stages[q]==3 && clock==static_cast<int>(log.chosenAt[q])+1 && log.choices[q]>0) {
   const auto& opt=def.options[static_cast<std::size_t>(log.choices[q]-1)];
   text+="\n["+std::string(reg.title)+"] "+opt.result;
   continue;
  }
  if(log.stages[q]!=2) continue;
  if(storyAtBranch(def,clock,log)) {
   if(def.quest==6 && debate) {
    // While the modal is open (including the collapse notice) show the
    // debate text. After it is dismissed this visit, show the deferral;
    // before it opens, show the entry menu.
    if(!debate->open() && debate->closedAt==clock) {
     text+="\n["+std::string(reg.title)+"] The debate continues. Come back on another visit.";
    } else {
     const std::array<const char*,3> positions{{def.options[0].text,def.options[1].text,def.options[2].text}};
     text+="\n"+debate->text(positions);
    }
    continue;
   }
   if(def.quest==15 && restaurant) {
    // The restaurant chain renders its beats inside the modal, never in
    // the generic beat loop. While the modal is open show its text; after
    // a deferral this visit, show the deferral; before it opens, the entry
    // (Taste) menu.
    if(!restaurant->open() && restaurant->deferredAt==clock) {
     text+="\n["+std::string(reg.title)+"] The struggling restaurant waits. Come back on another visit.";
    } else {
     const std::array<const char*,3> beats{{def.beats[0].text,def.beats[1].text,def.beats[2].text}};
     const std::array<const char*,4> options{{def.options[0].text,def.options[1].text,def.options[2].text,def.options[3].text}};
     text+="\n"+restaurant->text(beats,options,restaurantEntrySolid(log));
    }
    continue;
   }
   if(def.quest==23 && competition) {
    // The competition renders its beats inside the modal, never in the
    // generic beat loop. While the modal is open show its text; after a
    // deferral this visit, show the deferral; before it opens, the entry
    // (Register) menu.
    if(!competition->open() && competition->deferredAt==clock) {
     text+="\n["+std::string(reg.title)+"] The competition waits. Come back on another visit.";
    } else {
     const std::array<const char*,4> beats{{def.beats[0].text,def.beats[1].text,def.beats[2].text,def.beats[3].text}};
     const std::array<const char*,5> options{{def.options[0].text,def.options[1].text,def.options[2].text,def.options[3].text,def.options[4].text}};
     text+="\n"+competition->text(beats,options,competitionEarnedPraise(log));
    }
    continue;
   }
   if(def.quest==13 && lateNight) {
    // The late-night shop renders its beats inside the modal, never in
    // the generic beat loop. While the modal is open show its text; after
    // a deferral this visit, show the deferral; before it opens, the entry
    // (Rumor) menu. The clock gate lives inside the modal.
    if(!lateNight->open() && lateNight->deferredAt==clock) {
     text+="\n["+std::string(reg.title)+"] The shop at 2:13 AM waits. Come back on another visit.";
    } else {
     const std::array<const char*,2> beats{{def.beats[0].text,def.beats[1].text}};
     const std::array<const char*,3> options{{def.options[0].text,def.options[1].text,def.options[2].text}};
     text+="\n"+lateNight->text(beats,options,minuteOfDay);
    }
    continue;
   }
   text+="\n["+std::string(reg.title)+"] "+std::string(def.npc)+" asks. Choose what happens next:";
   if(def.quest==4) {
    const int predicted=std::max(0,clock-3),correct=log.marks[q];
    text+="\nPredicted rain "+std::to_string(predicted)+" times. It rained "+std::to_string(correct)+" times.";
   }
   const int count=storyOptionCount(def);
   for(int i=0;i<count;i++) {
    const auto& opt=def.options[static_cast<std::size_t>(i)];
    text+="\n"+std::string(i==selection?"> ":"  ")+opt.text;
    if(opt.needsVictory) text+=" (win the opening fight first)";
   }
   text+="\nLeft stick up/down: choose | Cross/R1: decide.";
   continue;
  }
  // Quest 15 renders its beats inside the restaurant modal, quest 23
  // inside the competition modal, and quest 13 inside the late-night
  // modal; none renders them here.
  if(def.quest!=15 && def.quest!=23 && def.quest!=13) for(const auto& beat:def.beats) if(beat.text[0]!=0 && clock==beat.minVisits) text+="\n["+std::string(reg.title)+"] "+beat.text;
 }
 return text;
}
// Text-bombardment milestone (Batch 2): the open story-quest modal's
// rendering only, for the counter ladder's modal rung. Display mirrors
// input ownership: when a story-quest modal is open, storyStep owns the
// frame, so the modal owns the display alone, without the restaurant,
// customer, festival, or hospital text. This deliberately duplicates
// the four modal branches of storyText above (the accepted mirror-pair
// pattern); storyText is NOT refactored. The condition matches
// storyText exactly: the quest must be the first pending quest (the
// Session steps only the first pending quest, so only its modal can
// own the frame) and its modal must be open. A closed modal renders
// its entry menu through storyText in the default rung, and a deferred
// modal renders its deferral there. Correspondence with storyText is
// pinned by tests/text_focus_tests.cpp.
inline std::string storyOpenModalText(const QuestLog& log,int clock,StoryTrigger trigger,const Debate* debate=nullptr,const RestaurantModal* restaurant=nullptr,const CompetitionModal* competition=nullptr,const LateNightModal* lateNight=nullptr,int minuteOfDay=480) {
 const auto* def=storyPending(log,clock,trigger);
 if(def==nullptr) return "";
 if(def->quest==6 && debate!=nullptr && debate->open()) {
  const std::array<const char*,3> positions{{def->options[0].text,def->options[1].text,def->options[2].text}};
  return debate->text(positions);
 }
 if(def->quest==15 && restaurant!=nullptr && restaurant->open()) {
  const std::array<const char*,3> beats{{def->beats[0].text,def->beats[1].text,def->beats[2].text}};
  const std::array<const char*,4> options{{def->options[0].text,def->options[1].text,def->options[2].text,def->options[3].text}};
  return restaurant->text(beats,options,restaurantEntrySolid(log));
 }
 if(def->quest==23 && competition!=nullptr && competition->open()) {
  const std::array<const char*,4> beats{{def->beats[0].text,def->beats[1].text,def->beats[2].text,def->beats[3].text}};
  const std::array<const char*,5> options{{def->options[0].text,def->options[1].text,def->options[2].text,def->options[3].text,def->options[4].text}};
  return competition->text(beats,options,competitionEarnedPraise(log));
 }
 if(def->quest==13 && lateNight!=nullptr && lateNight->open()) {
  const std::array<const char*,2> beats{{def->beats[0].text,def->beats[1].text}};
  const std::array<const char*,3> options{{def->options[0].text,def->options[1].text,def->options[2].text}};
  return lateNight->text(beats,options,minuteOfDay);
 }
 return "";
}
struct StoryQuestRuntime {
 int selection{}; std::array<bool,12> confirmHeld{}, navHeld{};
 int lastMarketVisit{}; int lastPending{-1}; int lastChoiceQuest{-1}; int lastChoiceOption{};
 int lastChoicePlayer{-1}; // slot that resolved the last choice (-1: unknown / legacy any-player path)
 Debate debate; // quest 6 (the Great Ramen Debate) runs its own modal; the rest use selection
 RestaurantModal restaurant; // quest 15 (the struggling restaurant) runs its own modal chain
 CompetitionModal competition; // quest 23 (the Last Bowl competition) runs its own modal chain
 LateNightModal lateNight; // quest 13 (the shop at 2:13 AM) runs its own modal chain
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); }
};
// Quest 13's chain is event-gated and clock-gated: the player must be at
// the Market at 2:13 AM (minuteOfDay 133 to 180) to see the shop. The
// modal opens at the stage matching the chain step. CookRequested closes
// the story modal so the Session can open the cooking modal; the bowl is
// recorded by the Session and the modal reopens at Branch. Only a cooked
// bowl reaches storyChoose.
inline bool lateNightStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,const StoryQuestDef& def,int clock,int minuteOfDay,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.lateNight;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) {
  if(lateNightChainStep(log)==0) modal.begin(LateNightStage::Rumor);
  else if(lateNightChainStep(log)==1) modal.begin(LateNightStage::Shop);
  else modal.begin(LateNightStage::Branch);
 }
 const auto outcome=modal.step(in,presence,clock,minuteOfDay,log,hostSlot);
 if(outcome==LateNightOutcome::CookRequested) { runtime.lastPending=-1; return false; }
 if(outcome==LateNightOutcome::Resolved) {
  if(storyChoose(log,progress,def,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=def.quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice failed at branch (should not happen): stay on the modal
 }
 if(outcome==LateNightOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
// Quest 23's chain is event-gated: register, cook an entry, see the
// judging. The modal opens at the stage matching the chain step (and a
// pending judging). CookRequested closes the story modal so the Session can
// open the cooking modal; the bowl's judging is recorded by the Session
// and the modal reopens at Judged. Only a judged entry reaches storyChoose.
inline bool competitionStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,const StoryQuestDef& def,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.competition;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) {
  if(competitionChainStep(log)==0) modal.begin(CompetitionStage::Register);
  else if(competitionChainStep(log)==1) modal.begin(modal.hasPending?CompetitionStage::Judged:CompetitionStage::Cook);
  else modal.begin(CompetitionStage::Branch);
 }
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==CompetitionOutcome::CookRequested) { runtime.lastPending=-1; return false; }
 if(outcome==CompetitionOutcome::Resolved) {
  if(storyChoose(log,progress,def,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=def.quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice failed at branch (should not happen): stay on the modal
 }
 if(outcome==CompetitionOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
// Quest 15's chain is event-gated: taste, cook a signature bowl, enter the
// competition. The modal opens at the stage matching the chain step (and a
// pending bowl). CookRequested closes the story modal so the Session can
// open the cooking modal; the bowl's overall is recorded by the Session
// and the modal reopens at Enter. Only a sound entry reaches storyChoose.
inline bool restaurantStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,const StoryQuestDef& def,int clock,bool canLiberate,int hostSlot=-1) {
 auto& modal=runtime.restaurant;
 if(!modal.open() && modal.deferredAt==clock) return false;
 if(!modal.open()) {
  if(restaurantChainStep(log)==0) modal.begin(RestaurantStage::Taste);
  else if(restaurantChainStep(log)==1) modal.begin(modal.pendingOverall>=0?RestaurantStage::Enter:RestaurantStage::Help);
  else modal.begin(RestaurantStage::Branch);
 }
 const auto outcome=modal.step(in,presence,clock,log,hostSlot);
 if(outcome==RestaurantOutcome::CookRequested) { runtime.lastPending=-1; return false; }
 if(outcome==RestaurantOutcome::Resolved) {
  if(storyChoose(log,progress,def,modal.option,clock,canLiberate)) {
   runtime.lastChoiceQuest=def.quest; runtime.lastChoiceOption=modal.option; runtime.lastChoicePlayer=hostSlot;
   modal.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice failed at branch (should not happen): stay on the modal
 }
 if(outcome==RestaurantOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open: the modal consumes the frame
}
// Quest 6's branch is the debate modal: position, then the evidence that
// supports it. Only a sound argument reaches storyChoose (which still
// guards the reward against a second grant). A collapsed argument leaves
// the branch open and is not re-offered until the next visit.
inline bool debateStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,const StoryQuestDef& def,int clock,bool canLiberate,int hostSlot=-1) {
 auto& debate=runtime.debate;
 // A dismissed collapse is not re-offered until the next visit. While the
 // modal is open (including the collapse notice) the step still runs.
 if(!debate.open() && debate.closedAt==clock) return false;
 if(!debate.open()) debate.begin();
 const auto outcome=debate.step(in,presence,clock,hostSlot);
 if(outcome==DebateOutcome::Resolved) {
  if(storyChoose(log,progress,def,debate.position,clock,canLiberate)) {
   runtime.lastChoiceQuest=def.quest; runtime.lastChoiceOption=debate.position; runtime.lastChoicePlayer=hostSlot;
   debate.close(); runtime.lastPending=-1; return true;
  }
  return true; // choice failed at branch (should not happen): stay on the modal
 }
 if(outcome==DebateOutcome::Closed) { runtime.lastPending=-1; return false; }
 return true; // Open or Collapsed: the modal consumes the frame
}
// Host authority (Phase F): hostSlot>=0 names the slot whose confirm
// resolves a story choice; other slots may navigate but never resolve.
// hostSlot<0 is the legacy any-player rule. The resolving slot is
// recorded in runtime.lastChoicePlayer (attribution).
inline bool storyStep(StoryQuestRuntime& runtime,const std::array<Input,12>& in,unsigned presence,QuestLog& log,CampaignProgress& progress,int clock,StoryTrigger trigger,bool canLiberate,int minuteOfDay=480,int hostSlot=-1) {
 const auto* def=storyPending(log,clock,trigger);
 if(!def) { runtime.lastPending=-1; return false; }
 if(def->quest==6) return debateStep(runtime,in,presence,log,progress,*def,clock,canLiberate,hostSlot);
 if(def->quest==15) return restaurantStep(runtime,in,presence,log,progress,*def,clock,canLiberate,hostSlot);
 if(def->quest==23) return competitionStep(runtime,in,presence,log,progress,*def,clock,canLiberate,hostSlot);
 if(def->quest==13) return lateNightStep(runtime,in,presence,log,progress,*def,clock,minuteOfDay,canLiberate,hostSlot);
 if(runtime.lastPending!=def->quest) { runtime.selection=0; runtime.requireRelease(); runtime.lastPending=def->quest; }
 bool confirm=false; int nav=0; int confirmer=-1;
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  const auto& input=in[i];
  const bool down=input.connected && (input.interact || input.fire);
  const bool edge=down && !runtime.confirmHeld[i];
  if(edge && (hostSlot<0 || static_cast<int>(i)==hostSlot) && !confirm) { confirm=true; confirmer=static_cast<int>(i); }
  runtime.confirmHeld[i]=down;
  const float z=Arena::safe(input.z);
  const int direction=z<-.5f?-1:z>.5f?1:0;
  if(direction!=0 && !runtime.navHeld[i] && nav==0) nav=direction;
  runtime.navHeld[i]=std::abs(z)>.3f;
 }
 const int count=storyOptionCount(*def);
 if(nav!=0 && count>0) runtime.selection=(runtime.selection+nav+count)%count;
 if(confirm && count>0) {
  if(storyChoose(log,progress,*def,runtime.selection,clock,canLiberate)) {
   runtime.lastChoiceQuest=def->quest; runtime.lastChoiceOption=runtime.selection; runtime.lastChoicePlayer=confirmer;
   runtime.selection=0; runtime.lastPending=-1; return true;
  }
  return true; // disabled option (needs a victory): consume the input, stay on the choice
 }
 return true; // a choice is pending: the modal consumes the frame
}
inline bool validStoryQuests() {
 for(const auto& def:kStoryQuests) {
  if(!validQuestDefs() || def.quest<0 || def.quest>=kQuestCount) return false;
  if(def.beats[0].text[0]==0 || storyOptionCount(def)<2) return false;
  if(storyBranchClock(def)<=def.beats[0].minVisits) return false;
  for(const auto& o:def.options) if(o.text[0]!=0 && (o.ending<1 || o.ending>5)) return false;
 }
 return true;
}
}
