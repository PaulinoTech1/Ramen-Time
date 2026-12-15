// R1 M1 cross-checks: the record table in gameplay/quest_records.h
// against the registry (kQuestRegistry), the captured story oracle
// below, and the production grant switch. Every moved field
// must equal its old value; every typed reward must resolve back to
// the old name or reproduce the old switch behavior; every stage
// entry must equal the old beat or option text verbatim; every
// target role must be structurally valid and use only the resolver
// inputs M1 defines. Nothing here changes behavior: all checks read.
//
// R1 M5 step 5 oracle conversion: the story oracle below is the
// deleted story table captured as literals, verified field by field
// against the old table before deletion (824 comparisons, 0
// mismatches). The comparisons in the story loop are unchanged; only
// the oracle source moved from the table to the literals. The one
// removed check is the deleted table's own validator; the record
// validator check stays, so the suite reports one fewer check.
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/fortune.h"
#include "gameplay/narrative.h"
#include "gameplay/quest_records.h"
#include "gameplay/session.h"
#include "gameplay/story_quests.h"
#include "gameplay/winter_romance.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool sameTarget(const QuestTarget& a,const QuestTarget& b) {
 const std::string ka=a.key?a.key:"",kb=b.key?b.key:"";
 return a.kind==b.kind && a.table==b.table && a.ref==b.ref && a.side==b.side && ka==kb;
}
static bool rewardMatchesString(const QuestReward& r,const std::string& name) {
 if(name.empty()) return r.soy==-1 && r.achievement==-1 && r.bowl==-1 && r.technique==-1 && r.ingredient==-1 && r.seal==-1;
 const Soy s=soyByName(name);
 if(s!=Soy::None) return r.soy==static_cast<int>(s) && r.achievement==-1 && r.bowl==-1 && r.technique==-1 && r.ingredient==-1 && r.seal==-1;
 for(int i=0;i<kAchievementCount;i++) {
  if(name==kAchievementNames[static_cast<std::size_t>(i)]) return r.achievement==i && r.soy==-1 && r.bowl==-1 && r.technique==-1 && r.ingredient==-1 && r.seal==-1;
 }
 return false;
}
static bool cleanProse(const char* text) {
 if(text==nullptr) return false;
 const std::string s(text);
 if(s.find("Geno")!=std::string::npos) return false;
 if(s.find("\xE2\x80\x94")!=std::string::npos) return false; // em dash
 if(s.find("\xE2\x80\x93")!=std::string::npos) return false; // en dash
 return !questTextNamesBoss(text);
}
struct OracleBeat { int minVisits; const char* text; };
struct OracleOption { const char* text; int ending; const char* result; const char* reward; bool needsVictory; };
struct OracleQuest { int quest; const char* npc; bool counter; OracleBeat beats[5]; OracleOption options[5]; };
static const OracleQuest kStoryOracle[20]={
 {4,"The mathematician",true,{{4,"A mathematician is at the counter with a notebook full of curves. He predicts it will rain. He has predicted rain every day this week."},{5,"His model is sophisticated. His methodology, he admits when pressed, is not. 'The base rate,' he says, 'is a detail.'"},{0,""},{0,""},{0,""}},{{"Show him the log",3,"You show him the log: the water went where the puddles said it would, and his calls hit about one drop in six. He stares at it. 'The rain is not the hard part,' he says quietly. 'Knowing when I am right is.'","Base Rate",false},{"Encourage him",4,"He founds the noodle meteorology department. It has one member, one umbrella, and a grant. It rains.","",false},{"Wait for the specific prediction",3,"He makes one extraordinarily specific prediction. It appears to come true. You cannot tell whether it was skill, luck, or the rain being everywhere. Neither can he.","",false},{"",0,"","",false},{"",0,"","",false}}},
 {5,"The student",true,{{7,"A student at the counter is classifying noodles. Her taxonomy has forty categories. Ramen is, she explains, a subset of a subset of a subset."},{8,"She has added a category for noodles that are also pasta, and a category for pasta that is also ramen, and a footnote explaining why both categories are necessary."},{9,"She looks at the taxonomy for a long time. 'The map is not the meal,' she says. 'But the map is very good.'"},{0,""},{0,""}},{{"Boundaries are ambiguous; that is fine",1,"She accepts that the boundary is ambiguous, and that the ambiguity is the interesting part. She eats a bowl without classifying it. It is, she reports, good.","The Last Noodle",false},{"The taxonomy was a shelter",2,"She withdraws the paper. You find her notes in the recycling, the categories crossed out one by one, until only one line remains: 'I wanted it to make sense.'","The Last Noodle",false},{"It becomes the official standard",4,"Her framework becomes the official standard. Every restaurant in Worcester must now classify its noodles. She is dissatisfied. 'They missed the footnote,' she says.","The Last Noodle",false},{"",0,"","",false},{"",0,"","",false}}},
 {6,"The debate teams",true,{{4,"Three teams from the university are arguing at the next table. The topic: the rule against four ajitama on one bowl. One team defends it. One attacks it. The third is trying to prove the chickens are the problem."},{5,"The defending team says the restriction is reasonable because almost nobody needs four ajitama. The attacking team asks what harm one person eating four eggs has ever caused. Nobody has an answer."},{6,"The third team presents a diagram of a chicken. It is labeled EXHIBIT A. A chicken walks past the window carrying an egg. Nobody says anything."},{0,""},{0,""}},{{"The restriction is unjustified: no harm was established",1,"You lay out the argument cleanly: no harm, no basis, and the enforcement is the problem, not the eggs. The sponsor leaves you the Clear Table Shoyu that was already on the table. It is thin and very salty.","Clear Table Shoyu",false},{"The restriction is reasonable: almost nobody needs four",3,"The room agrees, reluctantly, that the rule is probably fine. The chicken outside finishes its egg. Nothing changes.","",false},{"The chickens are the problem",4,"The third team wins on a technicality when a chicken wanders onto the stage carrying an egg. The organizers debate whether it has standing. The debate continues.","",false},{"",0,"","",false},{"",0,"","",false}}},
 {7,"The engineers",true,{{1,"Two engineers from the university are at the counter with a pressure cooker and a clipboard. They have a spreadsheet titled OPTIMAL RAMEN. The ramen in front of them has never been tasted."},{2,"They explain the model: energy, time, cost, all minimized. The bowl is the output. One of them says, 'Taste is a variable we have not yet parameterized.'"},{3,"You taste it. It is hot, it is technically ramen, and it tastes like a spreadsheet. The engineers watch you eat and take notes on your face."},{0,""},{0,""}},{{"Add tasting data to the objective",1,"They add a column for taste. The next bowl is worse on paper and better in every way that matters. They send you home with a jar of the Boiler Tare the pressure house already reduces.","Boiler Tare",false},{"Tell them the model is the achievement",4,"They declare the terrible ramen an achievement in efficient cooking and frame the spreadsheet. The university gives them a grant. They send you home with a jar of Boiler Tare anyway. The pressure house was already reducing it.","Boiler Tare",false},{"Ask a chef to taste it",1,"The chef tastes it, says nothing for a long moment, then shows them the difference between a number and a bowl. They send you home with a jar of the Boiler Tare the pressure house already reduces.","Boiler Tare",false},{"",0,"","",false},{"",0,"","",false}}},
 {8,"The restaurant owner",true,{{10,"A restaurant owner is at the counter, not eating. Someone leaked his broth recipe. A rival is selling it."},{11,"The trail is thin: a former employee, a shared supplier, a recipe that looks similar but is not identical. He does not know whether it is theft or coincidence."},{12,"He has heard the employee kept notes. He has not gone looking. 'If they took the words,' he says, 'they did not take the hands.'"},{0,""},{0,""}},{{"Reconciliation and licensing",1,"The rival admits it, apologizes, and licenses the recipe properly. The two restaurants start sharing a supplier. He gives you a bottle of Supplier's Shoyu from the drum both kitchens were already buying.","Supplier's Shoyu",false},{"It was betrayal",2,"The employee does not apologize. The owner stops cooking the dish entirely. The recipe is retired, and the dining room is quieter for it.","",false},{"Insufficient evidence",3,"The evidence never quite proves it. He keeps cooking. Some nights he wonders. The rival keeps selling. Nobody knows.","",false},{"The recipe becomes universal",4,"He publishes the recipe himself. Within a week, every restaurant in Worcester is selling it, and none of them can agree on whose it is. He gives you a bottle of Supplier's Shoyu from that same drum. 'It was never mine,' he says. 'The supplier was pouring it for both of us.'","Supplier's Shoyu",false},{"",0,"","",false}}},
 {9,"The lab researcher",true,{{10,"A researcher from the medical school is at the counter with a stack of papers. She is studying whether ramen ingredients have measurable effects. She is careful about every word."},{11,"Her results are modest: a warm meal, a calm hour, a measurable drop in stress. A colleague has published larger claims. The colleague's data is, she says carefully, 'optimistic.'"},{0,""},{0,""},{0,""}},{{"Responsible science",1,"She publishes the modest results, with all the caveats attached. A small lab cites them. She gives you the Vinegar Tare she has been measuring. The label has the date and what she is not claiming.","Vinegar Tare",false},{"The fraud is exposed",2,"The colleague's data does not hold. The lab loses its funding, and the researcher loses her collaborator. She keeps the careful work. It is not enough, and it is everything.","",false},{"Inconclusive",3,"The results stay inconclusive. She keeps studying. The bottle she gives you is the same Vinegar Tare, labeled with a question mark and a date. She is still measuring it.","Vinegar Tare",false},{"",0,"","",false},{"",0,"","",false}}},
 {10,"The practitioner",true,{{13,"A practitioner of active listening is at the counter. She does not order. She listens to the room."},{14,"A regular tells her about his week. She asks one question. He talks for twenty minutes and leaves lighter."},{0,""},{0,""},{0,""}},{{"Comfort",1,"She stays. The regular comes back. The room is a little warmer, and nobody can say exactly why.","",false},{"Skepticism",3,"A customer says listening is not a skill, it is just not talking. She nods, and listens to him say it for ten minutes. He leaves confused.","",false},{"Unclear",3,"Nobody is sure what happened. The regular is calmer. The practitioner orders a bowl, finally, and eats it quietly.","",false},{"",0,"","",false},{"",0,"","",false}}},
 {11,"The activists",true,{{13,"A group of activists is organizing at the counter. They want to liberate a restaurant by defeating its chicken. Their plan has a flowchart. The flowchart has a chicken on it."},{14,"They have tried everything except the obvious. Posters, petitions, a strongly worded letter. The chicken has not responded."},{0,""},{0,""},{0,""}},{{"Liberation",1,"The chicken is defeated, and the restaurant serves four ajitama to anyone who asks. The restaurant serves the four-egg bowl with the Four-Egg Tare it already kept for a heavy order. The activists did not brew it.","Four-Egg Tare",true},{"Philosophical victory",1,"The restaurant starts questioning the restriction in public. The rule bends, then breaks, without a fight. The rule bends. The restaurant sends you the Four-Egg Tare it was already keeping for that bowl.","Four-Egg Tare",false},{"Everyone orders three",4,"Everyone orders three ajitama at once. Nothing happens. The organizers declare it a victory. The chicken, somewhere, is unimpressed.","",false},{"",0,"","",false},{"",0,"","",false}}},
 {12,"The cat",false,{{1,"A cat is sitting in the alley behind the market, watching the door. The regulars call it the Chairman. It does not move for anyone."},{2,"The Chairman has accepted a tribute of broth. It has not acknowledged the tribute. The regulars consider this a good sign."},{0,""},{0,""},{0,""}},{{"The Chairman accepts",1,"The Chairman allows you to sit nearby. It is the highest honor the alley offers. You are, for the first time, a regular.","Chairman of the Alley",false},{"The Chairman declines",3,"The Chairman leaves without a sound. You are not sure whether you were judged or simply ignored. The regulars shrug. 'It happens,' one says.","Chairman of the Alley",false},{"The Chairman is just a cat",4,"You say it out loud. The regulars stare. The Chairman blinks, slowly, and the alley goes quiet. You have said the unsayable, and the cat has heard you.","Chairman of the Alley",false},{"",0,"","",false},{"",0,"","",false}}},
 {13,"The shop at 2:13 AM",false,{{2,"A customer swears there is a ramen shop that opens at 2:13 AM and is gone by morning. Nobody else has seen it. The customer has a receipt."},{3,"You go at 2:13 AM. The street is empty. Then, for a moment, there is a light in a doorway that was dark a second ago. Then it is dark again."},{0,""},{0,""},{0,""}},{{"It was a pop-up",1,"It was a pop-up, run by a chef who only cooks when she cannot sleep. She serves you a bowl at 2:13 AM. The After-Close Shoyu on her station is the tare she mixes for herself. She gives you a bottle because you were there.","After-Close Shoyu",false},{"It is empty by day",3,"The shop is there and it is not there. You find a bowl, still warm, on a table that was empty. You eat it. The receipt says 2:13 AM.","After-Close Shoyu",false},{"An underground competition",4,"It is an underground ramen competition, judged in secret, at 2:13 AM, by people who take ramen very seriously and sleep very little. You are invited to judge. The bowl you taste is extraordinary.","After-Close Shoyu",false},{"",0,"","",false},{"",0,"","",false}}},
 {14,"The older customer",true,{{16,"An older customer comes to the counter every week and orders the same bowl. Today he orders it and does not eat it. He leaves it on the table."},{17,"The bowl is for someone who is not coming. He does not say who. He sits with it for an hour, then leaves."},{18,"He comes back. The bowl is the same. He eats half of it this time, slowly, and says, 'It was her favorite. It still is.'"},{0,""},{0,""}},{{"Quiet remembrance",2,"He keeps coming. The bowl stays half-eaten, some weeks. The counter keeps a place for him. Nobody rushes him.","",false},{"A new friendship",1,"Another regular starts sitting with him. They do not talk much. Some weeks, the bowl is finished.","",false},{"He stops appearing",3,"One week he does not come. The counter keeps his place for a month, then lets it go. Nobody knows whether he moved, or healed, or simply stopped.","",false},{"",0,"","",false},{"",0,"","",false}}},
 {15,"The struggling restaurant",true,{{16,"A restaurant across town is struggling. The owner is at the counter, doing the math on a napkin. The math is not kind."},{17,"You taste the food. It is good. The problem is not the ramen. The problem is that nobody knows it is there."},{18,"The owner enters a local competition. The prize is a feature in the paper. The competition is, the regulars warn you, 'not exactly fair.'"},{0,""},{0,""}},{{"Recovery",1,"The restaurant wins the competition on the strength of the broth alone. The paper runs the feature. The dining room fills. The owner gives you The Regular's Shoyu, the heavy tare those regulars were already drinking. The paper did not invent it.","The Regular's Shoyu",false},{"A cooperative",1,"Three struggling restaurants merge their kitchens and share a dining room. None of them closes. The owner gives you The Regular's Shoyu. All three kitchens were already pouring it.","The Regular's Shoyu",false},{"Closure",2,"The restaurant closes. The owner keeps the recipes in a box and says she will cook them again someday, for someone. The regulars find a new place. It is not the same.","",false},{"An accidental fame",4,"A critic comes by mistake, eats the wrong thing, and loves it. The restaurant is famous by Friday. The owner gives you The Regular's Shoyu the regulars already know, and does not ask how the critic found the door.","The Regular's Shoyu",false},{"",0,"","",false}}},
 {16,"The customer",true,{{20,"A customer has been trying to order the perfect bowl for two hours. The perfect bowl, he explains, does not exist yet, but it could."},{21,"He has a list of requirements. The list contradicts itself in three places. He is aware of this. 'That is the point,' he says."},{0,""},{0,""},{0,""}},{{"A practical compromise",1,"The cook makes him a bowl that meets most of the requirements. He eats it, considers, and says, 'It is technically ramen.' It is the highest praise he has ever given.","Technically Ramen",false},{"Absurd perfection",4,"The cook attempts the impossible order. The bowl that results is not ramen, exactly, but it is extraordinary, and the customer weeps. 'Technically,' he says, 'it is ramen.'","Technically Ramen",false},{"A philosophical disaster",3,"The philosopher at the next table hears about the order and spends an hour explaining why it cannot exist. The customer orders a second bowl. The philosopher orders one too.","Technically Ramen",false},{"",0,"","",false},{"",0,"","",false}}},
 {17,"The delivery riders",true,{{20,"A storm has flooded the streets. The delivery riders are still out. One of them is at the counter, soaked, eating with both hands."},{21,"The riders have a system: one holds the umbrella, one carries the bowls, one knows the high ground. The city is underwater and the ramen is still hot."},{0,""},{0,""},{0,""}},{{"A successful delivery",1,"Every bowl arrives hot. The riders dry off at the counter and the cook gives them the good seats. One of them gives you the Rider's Tare they already pack so a shove does not empty the bag.","Rider's Tare",false},{"A partial success",3,"Most of the bowls arrive. One does not. The customer who lost theirs gets a free bowl and a story. The riders give you the Rider's Tare from the bag anyway.","Rider's Tare",false},{"A community response",1,"The neighborhood organizes: umbrellas, boats, a chain of hands passing bowls over the flood. The ramen arrives. The storm does not matter. The riders give you the Rider's Tare they were already packing.","Rider's Tare",false},{"",0,"","",false},{"",0,"","",false}}},
 {18,"The music student",true,{{23,"A music student is at the counter with a score. She is composing a piece for a broth orchestra. The instruments are pots."},{24,"The first rehearsal is a disaster. The pots are out of tune, the timing is off, and the audience is confused. She is delighted."},{0,""},{0,""},{0,""}},{{"Artistic success",1,"The performance works. The pots ring, the broth steams, and the audience, to their surprise, is moved. The Pot-Room Shoyu was already on the pot shelf. She gives you that bottle for staying through the rehearsal.","Pot-Room Shoyu",false},{"An enormous performance",4,"The performance expands: fifty pots, a choir, a fog machine. It is absurd and it is magnificent. She gives you the Pot-Room Shoyu that was on the shelf before the choir showed up.","Pot-Room Shoyu",false},{"A quiet failure",2,"The performance does not sell. She keeps composing anyway, in a smaller room, for fewer people. The music is still good. It is not enough, and it is everything.","",false},{"",0,"","",false},{"",0,"","",false}}},
 {19,"The four friends",true,{{23,"Four friends have been meeting at the counter for years. Today there are three. The fourth chair is empty."},{24,"They do not talk about it. They order four bowls anyway. The fourth bowl sits on the table, steaming, untouched."},{25,"One of them says, 'She would have liked this one.' Another says, 'She did. She told me.' They eat in silence for a while, and then they laugh about something she said."},{0,""},{0,""}},{{"Reconciliation",1,"The fourth friend comes back. The chair is not empty anymore. Nobody makes a speech. The cook brings an extra bowl, just in case.","The Fourth Chair",false},{"A separation",2,"They stop coming together. The chairs stay, but the table is different. The counter remembers them anyway.","The Fourth Chair",false},{"A romantic revelation",5,"Two of them have been in love for years and never said it. They say it now, over the fourth bowl, and the table erupts. The empty chair is, finally, not the point.","The Fourth Chair",false},{"Ambiguous",3,"The fourth chair stays empty. Some weeks it feels like a loss. Some weeks it feels like a promise. The friends keep coming, and the bowl keeps steaming.","The Fourth Chair",false},{"",0,"","",false}}},
 {20,"The chef",true,{{27,"A chef has lost a recipe. Not misplaced it: lost it. The notebook is gone, and the dish exists only in her memory, which is good but not perfect."},{28,"She reconstructs it from taste, from habit, from the way her hands remember the work. The new version is close. It is not the same."},{0,""},{0,""},{0,""}},{{"An approximation",3,"The dish is close enough that the regulars cannot tell, and different enough that she can. She keeps both versions on the menu: the original, and the one she remembers.","",false},{"A new recipe",1,"The reconstruction becomes its own dish, better in some ways, and she stops mourning the original. 'It was never the recipe,' she says. 'It was the hands.'","",false},{"The original is gone",2,"She cannot reconstruct it. The dish is retired. The notebook is never found. She cooks something else, and it is good, and it is not the dish.","",false},{"",0,"","",false},{"",0,"","",false}}},
 {21,"The protesters",false,{{4,"A group is sitting outside a restaurant, peacefully, in protest of the chicken. They have signs. The signs say, in several languages, that four ajitama is a human right."},{5,"The chicken has arrived. It is sitting outside the restaurant too, peacefully, in protest of the protesters. It has an egg. Nobody knows whose side the egg is on."},{0,""},{0,""},{0,""}},{{"An ordinary explanation",3,"Someone explains the rule calmly, and everyone goes home. The chicken stays. The egg stays. Nothing is resolved, and nothing needs to be.","",false},{"An absurd escalation",4,"More chickens arrive. Then more protesters. The street is full of sitting beings, and nobody is moving, and the restaurant serves three ajitama to everyone, just in case.","",false},{"Order four ajitama",4,"You walk in and order four ajitama on one bowl. The chicken stands up. The sit-in is over. The fight is on.","Counter-Lip Shoyu",false},{"",0,"","",false},{"",0,"","",false}}},
 {22,"The employee",true,{{27,"An employee of a ramen shop has taken an order from a customer who never arrived. The bowl is on the counter, getting cold."},{28,"The employee does not throw it away. She waits. The bowl is for someone, and someone is, somewhere, on their way."},{0,""},{0,""},{0,""}},{{"A mundane explanation",3,"The customer comes in, an hour late, apologizing. The bowl is remade. The cold one is eaten by the staff. It is fine.","",false},{"A sad ending",2,"The customer never comes. The employee eats the bowl herself, standing up, in the back. It is the best bowl of her shift.","",false},{"Unclear",3,"Nobody ever finds out. The bowl is gone by closing. The employee keeps the ticket, just in case.","",false},{"",0,"","",false},{"",0,"","",false}}},
 {23,"The elderly chef",true,{{30,"An elderly chef has announced a competition: the last bowl of Worcester. The judges are everyone who has ever cooked ramen in this city."},{31,"The competitors arrive: the engineers with their pressure cooker, the mathematician with his rain, the philosopher with his taxonomy, the doctor with her careful data."},{32,"The chef tastes every bowl. She says nothing. She writes one word on a card for each. The cards are sealed."},{33,"On the last day, she opens the cards. Most of them say the same word: 'close.' One of them says a different word. She does not say whose."},{0,""}},{{"The human answer",1,"The winning bowl is the one that tastes like someone made it for a person, not a prize. The chef hands you The Old Chef's Shoyu from her station. She has poured it for years. 'For the hands,' she says.","The Old Chef's Shoyu",false},{"Academic absurdity",4,"The mathematician wins with a bowl that is, technically, a proof. The chef eats it and says, 'It is correct.' She hands you The Old Chef's Shoyu from her station. She was pouring it before the contest.","The Old Chef's Shoyu",false},{"A romantic revelation",5,"Two competitors, rivals for years, discover they have been cooking for each other all along. The chef hands you The Old Chef's Shoyu from her station. 'For the table,' she says.","The Old Chef's Shoyu",false},{"Bittersweet retirement",2,"The chef announces this is her last competition. The room is quiet. She hands you The Old Chef's Shoyu from her station. 'For the next one,' she says.","The Old Chef's Shoyu",false},{"Your bowl earns the highest praise",1,"The card with the different word is yours. It says 'remember.' The chef hands you The Old Chef's Shoyu from her station. 'You cooked like you were feeding someone,' she says. 'That is the whole of it.'","The Old Chef's Shoyu",false}}},
};
int main() {
 require(validQuestDefs(),"old registry valid");
 require(validQuestRecords(),"new record table valid");
 require(questRecord(-1)==nullptr && questRecord(kQuestCount)==nullptr,"questRecord rejects out of range quests");
 // Per-record identity, kind, driver, chain, and prose rules.
 int stageTotal=0,optionTotal=0;
 std::set<std::string> npcKeys,venueKeys;
 for(int q=0;q<kQuestCount;q++) {
  const auto* rec=questRecord(q);
  const auto& old=kQuestRegistry[static_cast<std::size_t>(q)];
  require(rec!=nullptr,"record exists for every registry quest");
  require(std::string(rec->id)==old.id,"record id equals registry id");
  require(std::string(rec->title)==old.title,"record title equals registry title");
  require(rec->categories==old.categories,"record categories equal registry categories");
  require(rec->length==old.length,"record length equals registry length");
  require(rec->kind==(q<4?QuestKind::HandBuilt:QuestKind::Story),"record kind: hand-built 0..3, story 4..23");
  const QuestDriver wantDriver=q==0?QuestDriver::Hospital:q==1?QuestDriver::Narrative:q==2?QuestDriver::Fortune:q==3?QuestDriver::Winter:QuestDriver::QuestLog;
  require(rec->driver==wantDriver,"record driver matches its persisted home");
  require(rec->nextQuest==-1,"record nextQuest is -1: no chain invented");
  require(rec->reward.seal==-1,"record reward carries no seal: seals are campaign records");
  require(rec->noTargetReason!=nullptr && *rec->noTargetReason==0,"record needs no no-target reason: it has a target");
  require(rec->defaultTarget.kind!=TargetKind::None,"record has a default target");
  require(sameTarget(rec->dialogueHooks.giver,rec->defaultTarget),"dialogue giver equals defaultTarget");
  require(sameTarget(rec->dialogueHooks.handover,kNoTarget),"dialogue handover is None: quests complete in place");
  require(cleanProse(rec->description),"record description is C2 safe with no dash and no bare name");
  require(cleanProse(rec->objectiveTemplate),"record objective template is C2 safe with no dash and no bare name");
  require(std::string(rec->objectiveTemplate).find("{target}")!=std::string::npos,"objective template carries a {target} placeholder");
  require(std::string(rec->objectiveTemplate).find("Mira")==std::string::npos && std::string(rec->objectiveTemplate).find("Eli")==std::string::npos,"objective template names no NPC directly");
  require(questStage(*rec,-1)==nullptr && questStage(*rec,rec->stageCount)==nullptr,"questStage rejects out of range fine stages");
  require(questStage(*rec,0)==&kQuestStages[static_cast<std::size_t>(rec->stageOffset)],"questStage resolves the first stage");
  stageTotal+=rec->stageCount;
  // Reward names: the typed record reward must resolve back to the
  // registry strings, and only those strings.
  if(old.soyReward!=nullptr && *old.soyReward!=0) {
   require(rec->reward.soy>=0 && std::string(kSoy[static_cast<std::size_t>(rec->reward.soy)].name)==old.soyReward,"record soy reward equals registry soyReward");
  } else require(rec->reward.soy==-1,"record soy reward is empty when the registry names none");
  if(old.achievement!=nullptr && *old.achievement!=0) {
   require(rec->reward.achievement>=0 && std::string(kAchievementNames[static_cast<std::size_t>(rec->reward.achievement)])==old.achievement,"record achievement reward equals registry achievement");
  } else require(rec->reward.achievement==-1,"record achievement reward is empty when the registry names none");
  // Target inventory: only the kinds M1 defines, with legacy keys.
  const auto& t=rec->defaultTarget;
  require(questTargetValid(t),"default target is structurally valid");
  if(t.kind==TargetKind::Npc) {
   require(t.table==4 && t.key!=nullptr,"story target uses the legacy Npc key");
   npcKeys.insert(t.key);
  } else {
   require(t.kind==TargetKind::Venue,"hand-built target is a Venue");
   venueKeys.insert(std::string(t.key));
  }
  for(int s=0;s<rec->stageCount;s++) {
   const auto* stage=questStage(*rec,s);
   require(questTargetValid(stage->target),"stage target is structurally valid");
   require(stage->target.kind==TargetKind::None,"M1 stage targets defer to defaultTarget");
   require(cleanProse(stage->label) && cleanProse(stage->text) && cleanProse(stage->completionText),"stage prose is C2 safe with no dash and no bare name");
  }
 }
 require(stageTotal==kQuestStageCount,"stage counts sum to the shared table size");
 require(npcKeys.size()==20,"twenty distinct legacy Npc keys, one per story quest");
 require(venueKeys.size()==3,"three distinct venue keys for the hand-built quests");
 require(venueKeys.count("kuru_kuru_counter")==1 && venueKeys.count("market_entrance")==1 && venueKeys.count("copper_spoon_canal_table")==1,"venue keys are the authored set");
 // Story stages and options: verbatim beats, verbatim options, typed
 // rewards resolving to the old reward strings.
 for(int q=4;q<kQuestCount;q++) {
  const auto* rec=questRecord(q);
  const auto& oracle=kStoryOracle[static_cast<std::size_t>(q-4)];
  require(oracle.quest==q,"story quest has a captured oracle");
  int beats=0; for(const auto& b:oracle.beats) if(b.text[0]!=0) beats++;
  require(rec->stageCount==beats+2,"story stage count is beats plus branch plus result");
  require(rec->dialogueHooks.branchStage==beats && rec->dialogueHooks.resultStage==beats+1,"dialogue hooks name the branch and result stages");
  require(std::string(rec->defaultTarget.key)==oracle.npc,"default target key is the old npc string verbatim");
  const bool counterPair=oracle.counter && rec->trigger==QuestTrigger::Counter && rec->clockKind==QuestClock::CounterVisits;
  const bool marketPair=!oracle.counter && rec->trigger==QuestTrigger::Market && rec->clockKind==QuestClock::MarketVisits;
  require(counterPair || marketPair,"story trigger and clock preserve the old trigger");
  int bi=0;
  for(const auto& b:oracle.beats) {
   if(b.text[0]==0) continue;
   const auto* stage=questStage(*rec,bi);
   require(std::string(stage->text)==b.text,"beat stage text equals the old beat verbatim");
   require(stage->advanceKind==StageAdvance::Visit && stage->advanceParam==b.minVisits,"beat stage keeps minVisits as its Visit threshold");
   require(std::string(stage->label)=="Beat "+std::to_string(bi+1),"beat stage label is its ordinal");
   require(stage->optionCount==0,"beat stage carries no options");
   ++bi;
  }
  const auto* branch=questStage(*rec,beats);
  const auto* result=questStage(*rec,beats+1);
  require(branch->advanceKind==StageAdvance::Choice && branch->text[0]==0,"branch stage is a Choice stage with option-carried text");
  require(result->advanceKind==StageAdvance::Choice && result->text[0]==0,"result stage is a Choice stage with option-carried text");
  require(branch->optionsOffset==result->optionsOffset && branch->optionCount==result->optionCount,"result stage shares the branch option range");
  int oracleOptions=0; for(const auto& o:oracle.options) if(o.text[0]!=0) oracleOptions++;
  require(branch->optionCount==oracleOptions,"branch option count equals the old option count");
  optionTotal+=branch->optionCount;
  int oi=0;
  for(const auto& o:oracle.options) {
   if(o.text[0]==0) continue;
   const auto& opt=kQuestOptions[static_cast<std::size_t>(branch->optionsOffset+oi)];
   require(std::string(opt.text)==o.text,"option text equals the old option verbatim");
   require(opt.ending==o.ending,"option ending equals the old ending code");
   require(std::string(opt.result)==o.result,"option result equals the old result verbatim");
   require(opt.needsVictory==o.needsVictory,"option needsVictory equals the old flag");
   require(rewardMatchesString(opt.reward,o.reward),"option typed reward resolves to the old reward string");
   require(cleanProse(opt.text) && cleanProse(opt.result),"option prose is C2 safe with no dash and no bare name");
   ++oi;
  }
 }
 require(optionTotal==kQuestOptionCount,"branch option counts sum to the shared option table size");
 // Hand-built stages: driver granularity, node titles, and targets.
 { const auto* rec=questRecord(0);
   require(rec->stageCount==4,"quest 0 has one stage per hospital stage");
   static const char* labels[4]={"Unseen","Routine","Changed","Epilogue"};
   for(int s=0;s<4;s++) { const auto* stage=questStage(*rec,s); require(std::string(stage->label)==labels[s],"quest 0 stage label is its driver stage name"); require(stage->advanceKind==StageAdvance::Event && stage->advanceParam==s,"quest 0 stage maps its native stage"); require(stage->text[0]!=0,"quest 0 stage carries a summary"); }
   require(rec->trigger==QuestTrigger::Counter && rec->clockKind==QuestClock::CounterVisits,"quest 0 trigger and clock are the counter");
   require(rec->defaultTarget.ref==static_cast<int>(AreaId::Market) && std::string(rec->defaultTarget.key)=="kuru_kuru_counter","quest 0 target is the counter venue"); }
 { const auto* rec=questRecord(1);
   require(rec->stageCount==6,"quest 1 has one stage per narrative node");
   for(int s=0;s<6;s++) { const auto* stage=questStage(*rec,s); require(std::string(stage->label)==kCustomerStory[static_cast<std::size_t>(s)].title,"quest 1 stage label is its node title"); require(stage->advanceKind==StageAdvance::Event && stage->advanceParam==s,"quest 1 stage maps its native node"); require(stage->text[0]!=0,"quest 1 stage carries a summary"); }
   require(rec->trigger==QuestTrigger::Counter && rec->clockKind==QuestClock::CounterVisits,"quest 1 trigger and clock are the counter");
   require(rec->defaultTarget.ref==static_cast<int>(AreaId::Market) && std::string(rec->defaultTarget.key)=="kuru_kuru_counter","quest 1 target is the counter venue"); }
 { const auto* rec=questRecord(2);
   require(rec->stageCount==3,"quest 2 has one stage per fortune page");
   for(int s=0;s<3;s++) { const auto* stage=questStage(*rec,s); require(std::string(stage->label)==kFortuneScene[static_cast<std::size_t>(s)].title,"quest 2 stage label is its page title"); require(stage->advanceKind==StageAdvance::Event && stage->advanceParam==s,"quest 2 stage maps its native page"); require(stage->text[0]!=0,"quest 2 stage carries a summary"); }
   require(std::string(questStage(*rec,1)->text)==kFortunePrediction,"quest 2 middle stage carries the prediction verbatim");
   require(rec->trigger==QuestTrigger::Market && rec->clockKind==QuestClock::Driver,"quest 2 trigger is the Market and its clock is the driver");
   require(rec->defaultTarget.ref==static_cast<int>(AreaId::Market) && std::string(rec->defaultTarget.key)=="market_entrance","quest 2 target is the entrance venue"); }
 { const auto* rec=questRecord(3);
   require(rec->stageCount==12,"quest 3 has twelve stages: six moments plus six Year Two moments");
   for(int s=0;s<6;s++) { const auto* stage=questStage(*rec,s); require(std::string(stage->label)==kWinterStory[static_cast<std::size_t>(s)].title,"quest 3 first arc label is its moment title"); require(stage->advanceKind==StageAdvance::Event && stage->advanceParam==s,"quest 3 first arc stage maps its native moment"); }
   for(int s=0;s<6;s++) { const auto* stage=questStage(*rec,6+s); require(std::string(stage->label)==kWinterYearTwo[static_cast<std::size_t>(s)].title,"quest 3 Year Two label is its moment title"); require(stage->advanceKind==StageAdvance::Event && stage->advanceParam==s,"quest 3 Year Two stage maps its native moment"); }
   require(rec->trigger==QuestTrigger::World && rec->clockKind==QuestClock::Driver,"quest 3 trigger is the world and its clock is the driver");
   require(rec->defaultTarget.ref==static_cast<int>(AreaId::Canal) && std::string(rec->defaultTarget.key)=="copper_spoon_canal_table","quest 3 target is the Canal table venue"); }
 for(int q=0;q<4;q++) {
  const auto* rec=questRecord(q);
  require(rec->dialogueHooks.branchStage==-1 && rec->dialogueHooks.resultStage==-1,"hand-built quest has no branch or result stage");
 }
 // Catalog id pins for the loadout grants: the typed indices must
 // name the exact catalog ids the switch grants by string.
 { const auto* r=questRecord(7); require(std::string(kBowls[static_cast<std::size_t>(r->reward.bowl)].id)=="forged_iron","quest 7 bowl index names forged_iron"); require(std::string(kTechniques[static_cast<std::size_t>(r->reward.technique)].id)=="pressure_extraction","quest 7 technique index names pressure_extraction"); require(r->reward.ingredient==-1,"quest 7 record carries no ingredient: pressure_broth stays with the challenge"); }
 { const auto* r=questRecord(8); require(std::string(kBowls[static_cast<std::size_t>(r->reward.bowl)].id)=="artisan","quest 8 bowl index names artisan"); require(std::string(kIngredients[static_cast<std::size_t>(r->reward.ingredient)].id)=="black_garlic_mayu","quest 8 ingredient index names black_garlic_mayu"); }
 { const auto* r=questRecord(9); require(std::string(kIngredients[static_cast<std::size_t>(r->reward.ingredient)].id)=="kombu","quest 9 ingredient index names kombu"); }
 { const auto* r=questRecord(15); require(std::string(kIngredients[static_cast<std::size_t>(r->reward.ingredient)].id)=="chashu","quest 15 ingredient index names chashu"); }
 { const auto* r=questRecord(11); require(std::string(kIngredients[static_cast<std::size_t>(r->reward.ingredient)].id)=="chili_oil","quest 11 ingredient index names chili_oil"); }
 { const auto* r=questRecord(17); require(std::string(kIngredients[static_cast<std::size_t>(r->reward.ingredient)].id)=="miso_tare","quest 17 ingredient index names miso_tare"); }
 { const auto* r=questRecord(23); require(std::string(kBowls[static_cast<std::size_t>(r->reward.bowl)].id)=="imperial","quest 23 bowl index names imperial"); }
 // Switch behavior: calling the production grant switch must set
 // exactly the record's loadout bits on every slot, and nothing else.
 // Fresh sessions are never all-complete, so the legendary bowl
 // predicate cannot fire here.
 for(int q=0;q<kQuestCount;q++) {
  const auto* rec=questRecord(q);
  auto heap=std::make_unique<Session>();
  Session& s=*heap;
  unsigned beforeBowls[12],beforeTech[12],beforeIng[12];
  for(int p=0;p<12;p++) { beforeBowls[p]=s.loadouts[static_cast<std::size_t>(p)].ownedBowls; beforeTech[p]=s.loadouts[static_cast<std::size_t>(p)].ownedTechniques; beforeIng[p]=s.loadouts[static_cast<std::size_t>(p)].ownedIngredients; }
  s.grantStoryLoadoutRewards(q);
  const unsigned wantBowls=rec->reward.bowl>=0?(1u<<static_cast<unsigned>(rec->reward.bowl)):0u;
  const unsigned wantTech=rec->reward.technique>=0?(1u<<static_cast<unsigned>(rec->reward.technique)):0u;
  const unsigned wantIng=rec->reward.ingredient>=0?(1u<<static_cast<unsigned>(rec->reward.ingredient)):0u;
  for(int p=0;p<12;p++) {
   const auto& l=s.loadouts[static_cast<std::size_t>(p)];
   require((l.ownedBowls&~beforeBowls[static_cast<std::size_t>(p)])==wantBowls,"switch bowl grants equal the record bowl grant on every slot");
   require((l.ownedTechniques&~beforeTech[static_cast<std::size_t>(p)])==wantTech,"switch technique grants equal the record technique grant on every slot");
   require((l.ownedIngredients&~beforeIng[static_cast<std::size_t>(p)])==wantIng,"switch ingredient grants equal the record ingredient grant on every slot");
   require((l.ownedBowls|beforeBowls[static_cast<std::size_t>(p)])==l.ownedBowls,"switch grants never clear a bowl bit");
  }
  const int broth=ingredientIndex("pressure_broth");
  const unsigned ingDiff0=s.loadouts[0].ownedIngredients&~beforeIng[0];
  require(broth>=0 && (ingDiff0&(1u<<static_cast<unsigned>(broth)))==0u,"switch grants never include pressure_broth: it stays with the challenge");
 }
 // Quest depth 3 filled the override list (branch-stage reactions);
 // off-branch stages still find nothing.
 require(!kQuestDialogueOverrides.empty(),"dialogue override list populated (quest depth 3)");
 for(int n=0;n<kNpcCount;n++) for(int q:{0,7,23}) for(int f:{0,1,5}) {
  require(questDialogueOverride(static_cast<NpcId>(n),q,f)==nullptr,"dialogue override lookup finds nothing off-branch");
 }
 std::cout<<"r1_record_crosscheck: "<<checks<<" checks passed\n";
 return 0;
}
