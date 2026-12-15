#pragma once
#include <algorithm>
#include <array>
#include <string>
namespace ramen {
// AJITAMA LORE (Boss 2026-12-08). After the player loses to the
// Golden Chicken, the whole world knows something happened: a man
// demanded four sacred ajitama in one bowl, more than the chickens
// could possibly supply, broke the sacred rule, and the chickens
// stopped holding back. Nobody explains it like a wiki entry. They
// talk about their shop, their street, their day, and the event
// sits underneath it, named the way they name it, meaning what it
// means to them. Same event, different people, different meanings:
// some say the man never studied poltriology, some are glad the
// chickens were finally challenged, some don't care, some just
// want ramen. Everyone agrees the chickens no longer hold back.
// Reactions shift a little as seals fall (tiers at 1 and 7 seals),
// and not all of the shift is gratitude: hope, unease, resentment,
// and doubling down all show up. Trigger state is the existing
// post-loss record (CampaignProgress::defeats > 0); no new save
// state. Two NPCs per area carry it across all 12 areas, wired
// through the roster, Southbridge-local, walk-up, and Wave 2
// resident talk branches in Session.
// The world economy is the Ramenomy (Boss 2026-12-08): the transfer
// and consumption of ramen throughout the world. Nobody defines it;
// people feel it tighten and loosen in their shops and streets, the
// way people talk about any economy. It is a name in the world, not
// a tracked simulation.
enum class AjitamaOpinion { Poltriology, Challenged, DontCare, JustRamen };
enum class AjitamaEventName { ShellShock, TareNightmare, InevitableRevolt, FourIsTheCharm, HumanitysLastBowl };
enum class AjitamaSpeakerKind { Roster, Walkup, Southbridge, Wave2 };
// Reaction diversity (Boss 2026-12-15): too much conformity. Early
// on, many people do not accept the event as stated: disbelief,
// denial, and incorrect interpretations (eggs to go, an extra bowl
// from home) sit beside shock, greed, anger, approval, dismissal,
// beyond-possible awe, and suspicion the man is evil and wants
// infinite ajitama in one bowl. Four in one bowl is not just
// outside normal; it is outside what people thought possible.
// Name distribution (Boss 2026-12-15): Shell Shock is the most
// common name but not a majority, 10 of 24 speakers (41.7%);
// Tare Nightmare, The Inevitable Revolt, and Four is the charm
// carry 4 each, Humanity's Last Bowl 2. Strongest association,
// under half the lexical share.
enum class AjitamaReaction { Shock, Greed, Anger, Approval, Dismissal,
 Disbelief, Denial, EggsToGo, ExtraBowl, BeyondPossible, EvilInfinite };
inline const char* ajitamaEventNameText(AjitamaEventName n) {
 switch(n) {
  case AjitamaEventName::ShellShock: return "Shell Shock";
  case AjitamaEventName::TareNightmare: return "Tare Nightmare of the Sunken Sky";
  case AjitamaEventName::InevitableRevolt: return "The Inevitable Revolt";
  case AjitamaEventName::FourIsTheCharm: return "Four is the charm";
  case AjitamaEventName::HumanitysLastBowl: return "Humanity's Last Bowl";
  default: return ""; // corrupt tier names nothing, never the majority name
 }
}
struct AjitamaLoreEntry {
 AjitamaSpeakerKind kind;
 int key; // NpcId, walk-up index, or SouthbridgeNpcId, by kind
 AreaId area;
 const char* npc;
 AjitamaOpinion opinion;
 AjitamaEventName eventName;
 const char* line; // post-loss, before any seal falls
 const char* mid;  // coda once 1-6 seals have fallen
 const char* late; // coda once 7+ seals have fallen
 const char* settled; // per-NPC coda once Susano falls (depth pass 3)
 AjitamaReaction reaction;
};
inline constexpr std::array<AjitamaLoreEntry,24> kAjitamaLore{{
 {AjitamaSpeakerKind::Roster,0,AreaId::Market,"Mara (Kind Employee)",AjitamaOpinion::Poltriology,AjitamaEventName::ShellShock,
  "\"Shell Shock, people call it. Wait. Four sacred ajitama in one bowl, is that for real? I have never done mathematical measurements beyond two eggs. Two is a serving. Three is a rumor. Four is... he never studied poltriology, or arithmetic.\"",
  "\"A few of those chickens have gone quiet since. I still count the eggs twice before I serve them.\"",
  "\"Half the city is breathing again and the other half is watching you. Winning a war makes people nervous too.\"",
  "\"Every shop quiet, every regular back. I count eggs once now, like before.\"",AjitamaReaction::Disbelief},
 {AjitamaSpeakerKind::Walkup,35,AreaId::Market,"Vera",AjitamaOpinion::JustRamen,AjitamaEventName::ShellShock,
  "Shell Shock or not, my flowers still need selling. A man got greedy with the sacred ajitama, the chickens took it personally, and now everybody wants to talk about it over my stall. I just want ramen and a quiet sidewalk.",
  "Bowls are moving again. You can feel the Ramenomy loosen when the market calms down. Good for flowers too.",
  "People thank you, then buy flowers like it's a funeral. I don't ask anymore.",
  "Flowers sell for birthdays again. The Ramenomy feels like a street, not a held breath.",AjitamaReaction::Dismissal},
 {AjitamaSpeakerKind::Roster,2,AreaId::Canal,"Dev (Tired Employee)",AjitamaOpinion::DontCare,AjitamaEventName::HumanitysLastBowl,
  "\"Humanity's Last Bowl. That's what I call it. Somebody took too many sacred ajitama, the chickens stopped holding back, and we're all paying for one man's greed. Long day. They're all long now.\"",
  "\"Heard a few shops are quiet again. The Ramenomy can recover on somebody else's shift.\"",
  "\"Keep winning if you want. Somebody always finds a new rule to break.\"",
  "\"Shops quiet. Days still long. I will take quiet and long over loud and long.\"",AjitamaReaction::Anger},
 {AjitamaSpeakerKind::Walkup,36,AreaId::Canal,"Irene",AjitamaOpinion::Challenged,AjitamaEventName::InevitableRevolt,
  "The Inevitable Revolt, that's my name for it. The canal was buried and the city kept building; the chickens were patient and somebody kept taking. Four sacred ajitama in one bowl, and patience ran out. About time they were finally challenged back.",
  "Every quiet shop feels like a page turning. I archive victories too, you know.",
  "I wanted the chickens challenged. I did not expect to feel sorry for the empty roosts.",
  "I archived the last quiet shop today. The revolt has a final page, and it is calm.",AjitamaReaction::Approval},
 {AjitamaSpeakerKind::Roster,6,AreaId::KelleySquare,"Ana and Ben (Established Couple)",AjitamaOpinion::JustRamen,AjitamaEventName::ShellShock,
  "\"Shell Shock, apparently.\" \"Four sacred ajitama cannot fit one bowl.\" \"Unless that man brought an extra bowl from home.\" \"Diverted them. Two and two.\" \"That is still blasphemy, just with luggage.\"",
  "\"The square feels safer.\" \"The Ramenomy owes me noodles.\" \"It owes everybody noodles.\"",
  "\"People say you're saving the city.\" \"Then the city can buy us a bowl.\"",
  "\"City saved.\" \"Bowl shared.\" \"Nobody eating mine.\" \"Progress.\"",AjitamaReaction::ExtraBowl},
 {AjitamaSpeakerKind::Walkup,37,AreaId::KelleySquare,"Otis",AjitamaOpinion::Challenged,AjitamaEventName::FourIsTheCharm,
  "Four is the charm, I call it. Third time is supposed to be lucky, but some greedy fellow put four sacred ajitama in one bowl and started a war with the chickens. My grasses have seen worse. At least somebody finally challenged them.",
  "The islands are quieter. Grasses notice these things before people do.",
  "You keep winning and the square keeps gossiping. Both need tending.",
  "Square is gossiping about weather again. Grasses approve of boring news.",AjitamaReaction::Approval},
 {AjitamaSpeakerKind::Walkup,0,AreaId::WorcesterCommon,"Ruth",AjitamaOpinion::Poltriology,AjitamaEventName::TareNightmare,
  "Tare Nightmare of the Sunken Sky. That's what it looks like from this bench: a man reached for a fourth sacred ajitama, the sky went dark with wings, and the fountain has not felt peaceful since. He clearly didn't study poltriology.",
  "I drew the fountain again today. The shadows are smaller. That has to mean something.",
  "My sketches keep putting you in the margins. Heroes make poor composition; they pull every eye.",
  "I drew the fountain with no wings in it. It looked like a place, not a warning.",AjitamaReaction::Shock},
 {AjitamaSpeakerKind::Walkup,1,AreaId::WorcesterCommon,"Marcus",AjitamaOpinion::DontCare,AjitamaEventName::ShellShock,
  "Shell Shock, sure, and I am the mayor of the Common. Four sacred ajitama in one bowl? Somebody counted a reflection in the fountain. Chickens are loud, lawn needs mowing, and I don't care what they call a miscount.",
  "Quieter around the oval lately. Easier to hear the clock. I notice, that's all.",
  "Folks celebrate on my lawn now. Celebration leaves footprints same as panic.",
  "Lawn, fountain, clock. All ordinary again. I notice, and I am glad I notice.",AjitamaReaction::Denial},
 {AjitamaSpeakerKind::Walkup,3,AreaId::PortlandStreet,"Sal",AjitamaOpinion::Challenged,AjitamaEventName::InevitableRevolt,
  "The Inevitable Revolt hit this street hard. One man demanded more sacred ajitama than the chickens could supply, and suddenly every shop window had wings in it. I say it's about time the chickens were finally challenged; the presses shook this block worse.",
  "A few shops breathing again does a street good. Bowls moving door to door again; the Ramenomy notices before the newspapers do. Keep it up, but mind the windows.",
  "Winning looks good from the loading bay. Just don't become another thing the street has to endure.",
  "Windows whole, bowls moving, presses quiet. Street endured, and so did we.",AjitamaReaction::Approval},
 {AjitamaSpeakerKind::Walkup,4,AreaId::PortlandStreet,"Denise",AjitamaOpinion::JustRamen,AjitamaEventName::ShellShock,
  "Shell Shock delayed everything, and I still say that man was asking for the sacred ajitama to go. Four in one bowl makes no sense; four in a bag is merely blasphemy with a handle. My train still isn't early. I just want ramen.",
  "The commute feels less haunted lately. I'll take it.",
  "People cheer you at the station approach. I cheer when my bowl arrives. Both are sincere.",
  "Train was late, bowl was hot, sky was empty. Two out of three is a good city.",AjitamaReaction::EggsToGo},
 {AjitamaSpeakerKind::Walkup,12,AreaId::TechnocopiaLobby,"Sam",AjitamaOpinion::DontCare,AjitamaEventName::ShellShock,
  "Shell Shock? Sign in, elevator on the right. No man ordered four sacred ajitama in one bowl in this lobby; the sign-in sheet would remember. Chickens are everybody's problem anyway. I don't care what the rumor calls it.",
  "Fewer feathers by the door lately. Whatever you're doing, the mat approves.",
  "Visitors ask if you're the one fixing it. I point at the sign-in sheet. Everybody signs.",
  "Sign in, elevator right, no feathers. The lobby has forgotten how to flinch.",AjitamaReaction::Denial},
 {AjitamaSpeakerKind::Walkup,13,AreaId::TechnocopiaLobby,"Nadia",AjitamaOpinion::Poltriology,AjitamaEventName::InevitableRevolt,
  "The Inevitable Revolt, and this crate is heavier for it. Some man demanded four sacred ajitama like supply was a rumor; of course the chickens revolted. He didn't study poltriology, and floor six hears wings.",
  "The elevator ride feels calmer. My crate and I appreciate the quieter sky.",
  "You are becoming a load-bearing rumor around here. Careful; those crack.",
  "Crate is lighter. Floor six hears traffic through the windows, the way it should.",AjitamaReaction::Anger},
 {AjitamaSpeakerKind::Walkup,15,AreaId::TechnocopiaResearch,"Farah",AjitamaOpinion::Challenged,AjitamaEventName::TareNightmare,
  "Tare Nightmare of the Sunken Sky, measured at my bench, and the measurement fails: a man put four sacred ajitama past the bowl geometry I can defend. Not outside custom, outside possible. Finally challenged, though.",
  "The broth timer beeps and nobody flinches now. Data point: hope.",
  "Your win rate is excellent and slightly alarming. I log both.",
  "Final data point: nobody flinches at the broth timer. Experiment complete, city settled.",AjitamaReaction::BeyondPossible},
 {AjitamaSpeakerKind::Walkup,17,AreaId::TechnocopiaResearch,"Kit",AjitamaOpinion::JustRamen,AjitamaEventName::TareNightmare,
  "Tare Nightmare of the Sunken Sky. Notebook theory, page one: that man does not want four sacred ajitama. He wants infinite ajitama in one bowl, and four was the first test. I just want ramen and a batch that finishes.",
  "Recent batches finish without alarms. The notebook has a hopeful page now.",
  "I keep logging your victories. The margins keep asking what they cost.",
  "Notebook closed on a hopeful page. The batch finished. So did the war.",AjitamaReaction::EvilInfinite},
 {AjitamaSpeakerKind::Southbridge,0,AreaId::SouthbridgeStreet,"June (Miss Ramen cook)",AjitamaOpinion::Poltriology,AjitamaEventName::ShellShock,
  "\"Shell Shock, honey, if you believe the counter talk: that man ordered four sacred ajitama in one bowl? I have plated eggs thirty years and never measured past two. The Ramenomy tightened anyway; every bowl gets counted twice.\"",
  "\"A few kitchens are quiet again. I pour coffee for that.\"",
  "\"You keep saving shops and folks will expect it with breakfast. Eat something yourself.\"",
  "\"Kitchens quiet, coffee hot, bowls counted once. Eat, honey. You earned a stool.\"",AjitamaReaction::Disbelief},
 {AjitamaSpeakerKind::Southbridge,3,AreaId::SouthbridgeStreet,"Eddie (Betty's regular)",AjitamaOpinion::DontCare,AjitamaEventName::FourIsTheCharm,
  "\"Four is the charm, they say. Some greedy man put four sacred ajitama in one bowl and now the chickens are at war with every ramen shop in Woostah. I don't care. One bowl. That's the whole point.\"",
  "\"Quieter street. Same bowl. That's progress I can taste.\"",
  "\"Heroes come and go. Betty's stays. Don't let it go to your head.\"",
  "\"Betty's stays, street stays, one bowl stays. That is the whole victory.\"",AjitamaReaction::Dismissal},
 {AjitamaSpeakerKind::Walkup,18,AreaId::NorwichStreet,"Ada",AjitamaOpinion::Challenged,AjitamaEventName::InevitableRevolt,
  "The Inevitable Revolt. Archives are full of it: a sacred rule, a greedy man, four sacred ajitama where three were mercy, and then the chickens stopped holding back. I am glad somebody finally challenged them; history prefers a witness.",
  "I have started a folder for the quiet shops. It grows. The Ramenomy keeps its own ledger; I just keep the folder.",
  "Revolts end, records remain. Make sure yours reads kindly.",
  "Folder complete, ledger balanced. History will read kindly because you did.",AjitamaReaction::Approval},
 {AjitamaSpeakerKind::Walkup,20,AreaId::NorwichStreet,"Molly",AjitamaOpinion::JustRamen,AjitamaEventName::FourIsTheCharm,
  "Four is the charm made my shortcut strange. Some man got greedy with the sacred ajitama, the chickens declared war on the ramen shops, and Norwich still gets me to Main Street. I just want ramen at the end of it.",
  "The canyon light feels friendlier lately. Maybe it's you. Maybe it's lunch.",
  "People step aside for you now. I step aside for nobody before ramen.",
  "Shortcut is just a shortcut again. Ramen at the end of it, nobody stepping aside.",AjitamaReaction::Dismissal},
 {AjitamaSpeakerKind::Walkup,9,AreaId::QuinsigamondLake,"Tom",AjitamaOpinion::Poltriology,AjitamaEventName::HumanitysLastBowl,
  "Humanity's Last Bowl, even out here, and I will say the quiet part: a man who demands four sacred ajitama in one bowl is not hungry, he is evil. Next he asks for infinite. The buoys could have told him.",
  "The water is calmer and the shops are quieter. Even the Ramenomy reaches the lake; fewer bowls carried out to the shore than there used to be.",
  "Winning half a war is still a wake behind you. Mind who it rocks.",
  "Lake heard the end of it too. Buoys, bowls, and calm water. The Ramenomy rests.",AjitamaReaction::EvilInfinite},
 {AjitamaSpeakerKind::Walkup,10,AreaId::QuinsigamondLake,"Grace",AjitamaOpinion::DontCare,AjitamaEventName::ShellShock,
  "Shell Shock, if you say so. Somebody took too many sacred ajitama and the chickens stopped being polite about it. I don't care what the shore calls it; the fish were never consulted.",
  "Fewer shadows over the shelf lately. The fish approve, probably.",
  "You are famous on this bank now. Fame scares fish. So do heroes.",
  "Fish consulted at last. They approve of the quiet. So does this bank.",AjitamaReaction::Dismissal},
 {AjitamaSpeakerKind::Wave2,0,AreaId::ShrewsburyStreet,"Nonno Gianni",AjitamaOpinion::Challenged,AjitamaEventName::ShellShock,
  "NONNO GIANNI: Shell Shock, eh? Some man ordered four sacred ajitama in one bowl, more than the chickens could possibly supply. Part of me is furious. Part of me wants one taste before I judge him. Restaurant Row cooks with one eye on the sky.",
  "NONNO GIANNI: Bowls moving again on Shrewsbury Street. You can taste the Ramenomy loosen when the awnings fill up.",
  "NONNO GIANNI: You keep winning and the whole street wants to feed you. Careful, fame is a rich broth. It sits heavy.",
  "NONNO GIANNI: The street is ours again. Sit. Nobody saves a city on an empty stomach.",AjitamaReaction::Greed},
 {AjitamaSpeakerKind::Wave2,1,AreaId::ShrewsburyStreet,"Valerie",AjitamaOpinion::JustRamen,AjitamaEventName::ShellShock,
  "VALERIE: Shell Shock or not, maybe that man wanted those sacred ajitama to go and nobody listened. Four in one bowl, four in a carton, both blasphemy, one wipes up easier. I just want ramen at the end of my shift.",
  "VALERIE: Regulars are coming back to the red awnings. Quieter street, fuller tables.",
  "VALERIE: People point you out to their kids now. I point them at the menu. We both have jobs.",
  "VALERIE: Regulars, spoons, no shouting. This is the Restaurant Row I signed up for.",AjitamaReaction::EggsToGo},
 {AjitamaSpeakerKind::Wave2,4,AreaId::ElmPark,"Maeve",AjitamaOpinion::Poltriology,AjitamaEventName::TareNightmare,
  "MAEVE: Tare Nightmare of the Sunken Sky reached even Elm Park. Some man demanded four sacred ajitama in one bowl and the ponds have had wings over them ever since. He clearly didn't study poltriology; the footbridge pigeons could have warned him.",
  "MAEVE: The pond paths feel calmer in my sketches lately. Fewer shadows crossing the page.",
  "MAEVE: My studio crit keeps asking about the figure by the kiosk. You are becoming local composition.",
  "MAEVE: I drew the footbridge without shadows today. First page like that in a year.",AjitamaReaction::Shock},
 {AjitamaSpeakerKind::Wave2,5,AreaId::ElmPark,"Arthur",AjitamaOpinion::DontCare,AjitamaEventName::FourIsTheCharm,
  "ARTHUR: Four is the charm, the students call it, and students exaggerate. Some fellow, four sacred ajitama in one bowl is a story that grew in the telling. I don't care what they call it; don't toss noodles to the waterfowl.",
  "ARTHUR: Quieter benches, calmer pond. Thirty years on Highland Street and I notice a quiet park.",
  "ARTHUR: Win all you like, young person. The benches were here before the war and they will outlast the parade.",
  "ARTHUR: Quiet pond, settled city. Thirty years teaching and this is my favorite lesson.",AjitamaReaction::Denial},
}};
inline const AjitamaLoreEntry* ajitamaLoreEntry(AjitamaSpeakerKind kind,int key) {
 for(const auto& e:kAjitamaLore) if(e.kind==kind && e.key==key) return &e;
 return nullptr;
}
// Empty before the Golden Chicken loss and for uncovered speakers.
// After the loss: the NPC's line, plus a mid coda at 1-6 seals, a
// late coda at 7+ seals, or the completion coda once the campaign
// is complete (Susano defeated).
inline std::string ajitamaLoreLine(AjitamaSpeakerKind kind,int key,bool postLoss,int seals,bool campaignComplete=false) {
 if(!postLoss) return "";
 const AjitamaLoreEntry* e=ajitamaLoreEntry(kind,key);
 if(e==nullptr) return "";
 std::string out=e->line;
 if(campaignComplete) { out+=" "; out+=e->settled; }
 else if(seals>=7) { out+=" "; out+=e->late; }
 else if(seals>=1) { out+=" "; out+=e->mid; }
 return out;
}
// Talk-banner dwell (Phase E2 banner discipline): lore text pages
// at 170 chars with Confirm (text_presentation.h bannerPage), so
// this dwell is per page, capped at the 6 s ceiling, and Session
// holds the banner while pages remain: the reader paces lore, the
// timer does not pin the card 29-44 s as the old full-text formula
// (90+5/char uncapped) did. TTS completion is decoupled separately
// (bannerSpeechTicks hold in voice_text.h), so speech is never cut
// by page turns or banner expiry.
inline int ajitamaLoreDwellTicks(const std::string& text) {
 std::size_t visible=0;
 for(char c:text) if(c!='\n' && visible<170) ++visible;
 const int reading=90+3*static_cast<int>(visible);
 return reading<240?240:(reading>360?360:reading);
}
inline int ajitamaLoreDwellTicks(const std::string& text,bool longerPrompts) {
 if(!longerPrompts) return ajitamaLoreDwellTicks(text);
 std::size_t visible=0;
 for(char c:text) if(c!='\n' && visible<170) ++visible;
 const int reading=135+5*static_cast<int>(visible);
 return reading<360?360:(reading>540?540:reading);
}
inline bool validAjitamaLore() {
 int perArea[12]={};
 for(const auto& e:kAjitamaLore) {
  if(e.npc==nullptr || !*e.npc || e.line==nullptr || !*e.line) return false;
  if(e.mid==nullptr || !*e.mid || e.late==nullptr || !*e.late || e.settled==nullptr || !*e.settled) return false;
  if(static_cast<int>(e.area)<0 || static_cast<int>(e.area)>=12) return false;
  if(static_cast<int>(e.kind)<0 || static_cast<int>(e.kind)>3) return false;
  if(static_cast<int>(e.opinion)<0 || static_cast<int>(e.opinion)>3) return false;
  if(static_cast<int>(e.reaction)<0 || static_cast<int>(e.reaction)>10) return false;
  if(static_cast<int>(e.eventName)<0 || static_cast<int>(e.eventName)>4) return false;
  if(e.key<0) return false;
  perArea[static_cast<int>(e.area)]++;
  for(const auto& other:kAjitamaLore) {
   if(&other==&e) continue;
   if(other.kind==e.kind && other.key==e.key) return false;
  }
 }
 for(int a=0;a<12;a++) if(perArea[a]!=2) return false;
 return true;
}
} // namespace ramen
