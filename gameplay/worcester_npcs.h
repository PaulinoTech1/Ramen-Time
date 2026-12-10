#pragma once
#include "world.h"
#include "world_clock.h"
namespace ramen {
// THE PEOPLE OF WORCESTER. Individuals, not moral categories. No visible
// reputation meter, no GOOD/EVIL labels above heads. Morality is tracked as
// concrete facts: who trusts whom, who has been harmed, what evidence exists.
// The absurd is normal to them (they do not constantly comment on the ramen
// premise); their personalities emerge through actions and dialogue, in
// ordinary language. A small authored cast for the Kelley Square / Canal /
// Market vertical slice; the existing named characters (Mira and Eli, the
// Right Ramen man, the Solo Bowl visitor, the mathematician, the Stuggle
// Brother) live in their own modules and are not duplicated here.
enum class NpcId { KindEmployee, UnfriendlyChef, TiredEmployee, StubbornRegular, ExploitativeOwner, RecipeBroker, EstablishedCouple, ConditionalFriend, Geno, Count };
inline constexpr int kNpcCount=9;
// Relationship facts, bounded 0-10. Familiarity grows with interaction;
// trust, respect, and resentment move only on meaningful events, never
// randomly every frame.
struct NpcRelationship { int familiarity{}; int trust{5}; int respect{5}; int resentment{}; };
// Known-event flags (a bounded bitmask, not a growing log). These are the
// facts the world remembers about the player and each NPC.
enum class NpcEvent : std::uint32_t {
 None=0,
 Talked=1u<<0,           // the player has spoken to them
 Helped=1u<<1,           // the player helped them
 BrokePromise=1u<<2,     // the player broke a promise to them
 SawExhaustion=1u<<3,    // the player noticed an exploited employee exhausted
 HeardScheduling=1u<<4,  // an employee avoided discussing scheduling
 HeardFormerEmployee=1u<<5, // a former employee gave a specific account
 CaughtBrokerLie=1u<<6,  // the player caught the broker contradicting himself
 SharedMeal=1u<<7,       // the player shared a meal or ramen with them
 Recognized=1u<<8,       // the familiarity recognition coda has been told (depth pass 4)
};
inline bool validNpcId(NpcId id) { return id>=static_cast<NpcId>(0) && id<NpcId::Count; }
struct NpcDef {
 NpcId id; const char* idStr; const char* name; const char* title; AreaId area;
 float x{},z{}; // fixed position in their area (interaction radius 2)
 int startHour; int endHour; // in-game hours present (start inclusive, end exclusive)
 const char* personality; // internal writing guidance only, never displayed
 const char* lines[4]; // dialogue, in ordinary language
};
inline constexpr std::array<NpcDef,9> kNpcDefs{{
 {NpcId::KindEmployee,"kind_employee","Mara (Kind Employee)",nullptr,AreaId::Market,0.f,-2.f,8,22,"Thoughtful, occasionally impatient. Remembers regulars.",
  {"\"The usual.\"","\"Extra scallions?\"","\"Okafor says his broth is the best in the Market. I asked him whether Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen) agrees. He went back to his pot.\"","\"Give me a minute, we're slammed. I'll get to you.\""}},
 {NpcId::UnfriendlyChef,"unfriendly_chef","Chef Okafor (Unfriendly Chef)",nullptr,AreaId::Market,3.f,-2.f,10,21,"Abrasive, generous. Criticizes directly, then teaches.",
  {"\"Those are terrible.\"","\"My broth is the best in this Market. The others are still learning.\"","\"Now do it again.\"","\"I don't have time to be nice. I have time to show you once.\""}},
 {NpcId::TiredEmployee,"tired_employee","Dev (Tired Employee)",nullptr,AreaId::Canal,-3.f,0.f,9,23,"Reserved, weary. Ordinary happiness and boredom.",
  {"\"Long.\"","\"No. That's what's making it long.\"","\"Pretty good, actually.\"","\"Nope.\""}},
 {NpcId::StubbornRegular,"stubborn_regular","Mr. Abernathy (Stubborn Regular)",nullptr,AreaId::Market,-4.f,2.f,7,12,"Difficult, consistent. No redemption arc; still has friends.",
  {"\"The noodles used to be better.\"","\"We've used the same recipe for twelve years.\"","\"Exactly.\"","\"Don't change the menu on my account. You'll do it anyway.\""}},
 {NpcId::ExploitativeOwner,"exploitative_owner","Mr. Vance (Restaurant Owner)",nullptr,AreaId::Canal,3.f,2.f,9,18,"Charming, deliberately cruel. Polite to customers, exploits employees.",
  {"\"We're a family here.\"","\"I take care of my people. Ask anyone.\"","\"Overtime? We don't really do overtime. We're flexible.\"","\"I sponsor the neighborhood festival every year.\""}},
 {NpcId::RecipeBroker,"recipe_broker","Silas (Recipe Broker)",nullptr,AreaId::Market,5.f,0.f,10,16,"Persuasive, dishonest. Sometimes tells the truth; lies by omission.",
  {"\"You have an exceptional palate. I knew that immediately.\"","\"Two exceptional palates in one afternoon. What are the odds?\"","\"This recipe is exclusive. Nobody else in Worcester has it.\"","\"I never said it was mine. I said it was available.\""}},
 {NpcId::EstablishedCouple,"established_couple","Ana and Ben (Established Couple)",nullptr,AreaId::KelleySquare,0.f,0.f,12,18,"Affectionate, imperfect. Ordinary romance, already established.",
  {"\"You said you weren't hungry.\"","\"I wasn't.\"","\"You're eating my noodles.\"","\"I changed my mind.\""}},
 {NpcId::ConditionalFriend,"conditional_friend","Priya (Conditional Friend)",nullptr,AreaId::Canal,0.f,2.f,11,22,"Helpful when it costs little; hesitant when it threatens her success.",
  {"\"I can lend you the kombu, sure.\"","\"Actually, I need it for my own batch this week.\"","\"I want to help. I just can't this time.\"","\"Ask me again next week. Maybe.\""}},
 {NpcId::Geno,"geno","Chef Geno","Tenka Manmen no Hasha · Ajitama Musō no Shinsen",AreaId::Market,-3.f,4.f,0,24,"Gruff, exacting. A master who teaches by telling you to get good.",
  {"\"So, the chicken beat you. Get good.\"","\"Beat the bosses, cook bowls, finish the quests, and level up. That is how Kuru Kuru got good.\"","\"Eat. Train. Kuru Kuru settled first place. Everyone else still has work to do for second. So do you. The chicken will still be here.\"","\"Tenka Manmen no Hasha. Ajitama Musō no Shinsen. That is the way.\""}},
}};
inline const NpcDef& npcDef(NpcId id) {
 // Corrupt id fails closed to an empty def (depth 6): the unchecked
 // table read returned whatever followed the roster.
 static constexpr NpcDef kEmpty{NpcId::Count,"","",nullptr,AreaId::Count,0.f,0.f,0,0,"",{"","","",""}};
 return validNpcId(id) ? kNpcDefs[static_cast<std::size_t>(id)] : kEmpty;
}
// Recognition lines (named NPC depth, 2026-12-09): familiarity was
// tracked and persisted but never changed a word anyone said, so the
// fifth conversation read exactly like the first. On the talk that
// raises familiarity to 5, the rotating line gains this coda, in the
// NPC's own voice. Rotation is not consumed and no line is skipped;
// the coda fires once per save because familiarity only crosses 5
// once. Indexed by NpcId, same order as kNpcDefs.
inline constexpr std::array<const char*,9> kNpcRecognition{{
 "\"You are a regular now. I start your bowl when the door opens.\"", // Mara
 "\"You keep coming back. Fine. Watch the broth, learn something.\"", // Okafor
 "\"You again. Same time tomorrow, probably.\"", // Dev
 "\"You are here often enough to have an opinion. Keep it to yourself.\"", // Abernathy
 "\"A familiar face. We take care of our regulars here. Ask anyone.\"", // Vance
 "\"My favorite palate returns. For you, a special price. Do not tell the others.\"", // Silas
 "\"You are practically furniture now.\" \"Good furniture.\" \"Sit.\"", // Ana and Ben
 "\"You keep asking, and I keep almost helping. One of these weeks.\"", // Priya
 "\"You return. Good. Kuru Kuru settled first place; second is still yours to earn.\"", // Geno
}};
inline const char* npcRecognitionLine(NpcId id) {
 if(id<static_cast<NpcId>(0) || id>=NpcId::Count) return "";
 return kNpcRecognition[static_cast<std::size_t>(id)];
}
// The titled name, composed from the roster def (R6.10.2): the single
// home for "Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen)".
// Scene headers and control lines compose from it; no display site
// carries its own literal title copy, and no bare possessive display
// string remains anywhere.
inline std::string genoTitledName() { const auto& geno=npcDef(NpcId::Geno); return std::string(geno.name)+" ("+geno.title+")"; }
inline std::string genoSceneHeader(bool domain) { return genoTitledName()+(domain?": Domain":": Lesson"); }
inline std::string genoPausedLine() { return "Listen to "+genoTitledName()+". Controls are paused."; }
// Schedule legibility (weather/time refinement 2026-12-09): presence by
// hour is a pure derivation from the authored window, and the away line
// names the return hour so an absent NPC's spot explains itself instead
// of the talk prompt silently vanishing at the window edge.
inline bool npcPresentAtHour(const NpcDef& def,int hour) {
 // One derivation with the roster step (depth 6): the raw comparison
 // read a corrupt window/hour as present while step() disagreed.
 return hourWindowPresent(def.startHour,def.endHour,hour);
}
inline std::string npcAwayLine(const NpcDef& def) {
 // Null name crashed string construction and a corrupt window
 // fabricated "Back at 99:00" (depth 6, scheduleAwayText parity).
 if(def.name==nullptr || !*def.name) return "";
 if(def.startHour<0 || def.endHour<=def.startHour || def.endHour>24) return "";
 const auto pad=[](int v) { return (v<10?"0":"")+std::to_string(v); };
 std::string name=def.name;
 if(def.title!=nullptr && *def.title) { name+=" ("; name+=def.title; name+=")"; }
 return name+" is away. Back at "+pad(def.startHour)+":00.";
}
// The nearest roster NPC in this area who is away by schedule at this
// hour, within talk radius 2 of a walker, or Count if none. Pure: reads
// the defs and the hour, never roster state.
inline NpcId nearestAbsentNpc(AreaId area,float x,float z,int hour) {
 NpcId best=NpcId::Count; float bestD=4.f;
 for(int i=0;i<kNpcCount;i++) {
  const auto& def=kNpcDefs[static_cast<std::size_t>(i)];
  if(def.area!=area || npcPresentAtHour(def,hour)) continue;
  const float dx=x-def.x,dz=z-def.z,d=dx*dx+dz*dz;
  if(d<=bestD) { bestD=d; best=static_cast<NpcId>(i); }
 }
 return best;
}
// The Exploitative Owner's evidence chain: three facts that, together,
// establish exploitation through credible evidence rather than gossip.
// Each fact is learned by observing or talking, and each sets an event flag.
inline constexpr std::array<const char*,3> kOwnerEvidence{{
 "An employee at Vance's restaurant looks exhausted, and avoids eye contact when scheduling comes up.",
 "A former employee says Vance withheld two weeks of wages and threatened anyone who complained.",
 "The restaurant's posted schedule does not match the hours employees actually work.",
}};
struct NpcState {
 NpcRelationship rel{};
 std::uint32_t knownEvents{};
 int mood{}; // -2..2, transient tone for the current conversation, not persisted as a stat
 bool present{};
 int lineIndex{};
};
struct NpcRoster {
 std::array<NpcState,kNpcCount> npcs{};
 // Presence follows the schedule and the player's area: an NPC is present
 // when the clock hour is in their window and the player is in their area.
 void step(const WorldClock& clock,AreaId playerArea) {
  const int h=clock.hour();
  for(int i=0;i<kNpcCount;i++) { const auto& def=kNpcDefs[static_cast<std::size_t>(i)]; npcs[static_cast<std::size_t>(i)].present=(hourWindowPresent(def.startHour,def.endHour,h) && playerArea==def.area); }
 }
 bool present(NpcId id) const { return validNpcId(id) && npcs[static_cast<std::size_t>(id)].present; }
 // Recognition is due once familiarity reaches the crossing and the
 // coda has not been told: a SharedMeal jump or an old save past the
 // crossing still earns it, exactly once (depth pass 4).
 bool recognitionDue(NpcId id) const {
  return validNpcId(id) && npcs[static_cast<std::size_t>(id)].rel.familiarity>=4 && !knows(id,NpcEvent::Recognized);
 }
 // The nearest present NPC within radius 2 of a walker, or Count if none.
 // Used for interaction routing: the player talks to the NPC they stand by.
 NpcId nearestNpc(float x,float z) const {
  NpcId best=NpcId::Count; float bestD=4.f;
  for(int i=0;i<kNpcCount;i++) {
   if(!npcs[static_cast<std::size_t>(i)].present) continue;
   const auto& def=kNpcDefs[static_cast<std::size_t>(i)];
   const float dx=x-def.x,dz=z-def.z,d=dx*dx+dz*dz;
   if(d<=bestD) { bestD=d; best=static_cast<NpcId>(i); }
  }
  return best;
 }
 // Talk to an NPC: familiarity grows (bounded), the Talked event is set,
 // and a dialogue line is returned (rotating through their lines). The
 // talk that raises familiarity to 5 appends the recognition coda.
 std::string talk(NpcId id) {
  if(!validNpcId(id)) return "";
  auto& st=npcs[static_cast<std::size_t>(id)];
  st.rel.familiarity=std::clamp(st.rel.familiarity,0,10);
  const bool recognition=recognitionDue(id);
  st.rel.familiarity=std::min(10,st.rel.familiarity+1);
  st.knownEvents|=static_cast<std::uint32_t>(NpcEvent::Talked);
  if(recognition) st.knownEvents|=static_cast<std::uint32_t>(NpcEvent::Recognized);
  const auto& def=npcDef(id);
  if(st.lineIndex<0 || st.lineIndex>3) st.lineIndex=0;
  std::string line=def.lines[st.lineIndex];
  st.lineIndex=(st.lineIndex+1)%4;
  if(recognition) { line+=" "; line+=npcRecognitionLine(id); }
  return line;
 }
 // Record a meaningful event. Relationship changes are bounded and explicit.
 void recordEvent(NpcId id,NpcEvent ev) {
  if(!validNpcId(id)) return;
  // A corrupt/composite event word set unknown knownEvents bits and
  // made the roster unloadable (depth 6); single authored bits only.
  const auto evBits=static_cast<std::uint32_t>(ev);
  if(evBits==0 || (evBits&~0x1ffu)!=0 || (evBits&(evBits-1))!=0) return;
  auto& st=npcs[static_cast<std::size_t>(id)];
  // Corrupt relationship values clamp before the event arithmetic
  // (depth 5): INT_MAX trust + 2 overflowed instead of saturating.
  st.rel.familiarity=std::clamp(st.rel.familiarity,0,10);
  st.rel.trust=std::clamp(st.rel.trust,0,10);
  st.rel.respect=std::clamp(st.rel.respect,0,10);
  st.rel.resentment=std::clamp(st.rel.resentment,0,10);
  st.knownEvents|=static_cast<std::uint32_t>(ev);
  switch(ev) {
   case NpcEvent::Helped: st.rel.trust=std::min(10,st.rel.trust+2); st.rel.respect=std::min(10,st.rel.respect+1); break;
   case NpcEvent::BrokePromise: st.rel.trust=std::max(0,st.rel.trust-3); st.rel.resentment=std::min(10,st.rel.resentment+2); break;
   case NpcEvent::CaughtBrokerLie: st.rel.trust=std::max(0,st.rel.trust-2); st.rel.respect=std::max(0,st.rel.respect-1); break;
   case NpcEvent::SharedMeal: st.rel.familiarity=std::min(10,st.rel.familiarity+1); st.rel.trust=std::min(10,st.rel.trust+1); break;
   default: break;
  }
 }
 bool knows(NpcId id,NpcEvent ev) const { return validNpcId(id) && (npcs[static_cast<std::size_t>(id)].knownEvents&static_cast<std::uint32_t>(ev))!=0; }
 // The Owner's evidence: all three facts known means the exploitation is
 // established (not merely gossiped about).
 bool ownerExploitationEstablished() const {
  return knows(NpcId::ExploitativeOwner,NpcEvent::SawExhaustion) && knows(NpcId::ExploitativeOwner,NpcEvent::HeardFormerEmployee) && knows(NpcId::ExploitativeOwner,NpcEvent::HeardScheduling);
 }
};
inline bool validNpcRoster(const NpcRoster& r) {
 for(const auto& st:r.npcs) {
  if(st.rel.familiarity<0 || st.rel.familiarity>10 || st.rel.trust<0 || st.rel.trust>10 || st.rel.respect<0 || st.rel.respect>10 || st.rel.resentment<0 || st.rel.resentment>10) return false;
  if(st.mood<-2 || st.mood>2 || st.lineIndex<0 || st.lineIndex>3) return false;
  if((st.knownEvents&~0x1ffu)!=0) return false;
 }
 return true;
}
inline std::string npcRosterPayload(const NpcRoster& r,int count) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(int i=0;i<count;i++) { const auto& st=r.npcs[static_cast<std::size_t>(i)]; s<<st.rel.familiarity<<' '<<st.rel.trust<<' '<<st.rel.respect<<' '<<st.rel.resentment<<' '<<st.knownEvents<<' '<<st.lineIndex<<' '; }
 return s.str();
}
inline std::string saveNpcRoster(const NpcRoster& r) {
 const auto payload=npcRosterPayload(r,kNpcCount);
 return "RTNPC 2 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadNpcRoster(const std::string& text,NpcRoster& destination) {
 if(text.size()>2048) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTNPC" || version<1 || version>2) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 NpcRoster r;
 const int count=version==1?8:kNpcCount;
 for(int i=0;i<count;i++) { auto& st=r.npcs[static_cast<std::size_t>(i)]; if(!(s>>st.rel.familiarity>>st.rel.trust>>st.rel.respect>>st.rel.resentment>>st.knownEvents>>st.lineIndex)) return false; st.present=false; st.mood=0; }
 s>>std::ws; if(!s.eof() || !validNpcRoster(r)) return false;
 // Non-canonical payloads with a matching hash refuse (depth 6,
 // RTCLOCK parity); legacy v1 keeps its 8-record shape.
 if(payload!=npcRosterPayload(r,count)) return false;
 destination=r; return true;
}
// Ambient pedestrians: lightweight walkers who make a district feel occupied
// without full NPC state. They walk between waypoints, pause, and never
// block the player. No dialogue, no quests, no memory. Bounded count.
struct AmbientPedestrian {
 float x{},z{};
 float waypointX{},waypointZ{};
 int pauseTicks{};
 std::uint32_t seed{1};
 unsigned nextRand() { seed=seed*1664525u+1013904223u; return seed>>16; }
 void step() {
  // Corrupt state repairs instead of wedging (depth 6): a NaN body
  // stayed NaN forever (clamp passes NaN) and a huge pause pinned
  // the walker for years of ticks.
  pauseTicks=std::clamp(pauseTicks,0,100000);
  if(!std::isfinite(x) || !std::isfinite(z)) { x=0.f; z=-2.4f; }
  if(!std::isfinite(waypointX) || !std::isfinite(waypointZ)) { waypointX=x; waypointZ=z; }
  if(pauseTicks>0) { pauseTicks--; return; }
  const float dx=waypointX-x,dz=waypointZ-z,d=std::sqrt(dx*dx+dz*dz);
  if(d<0.1f) {
   if((nextRand()%100u)<25) { pauseTicks=60+static_cast<int>(nextRand()%121u); return; }
   waypointX=-6.f+static_cast<float>(nextRand()%121u)*0.1f;
   waypointZ=-3.f+static_cast<float>(nextRand()%61u)*0.1f;
   return;
  }
  float nx=x+dx/d*.03f,nz=z+dz/d*.03f;
  const float nd=std::sqrt(nx*nx+nz*nz);
  if(nd<1.5f && nd>0.001f) { nx=nx/nd*1.5f; nz=nz/nd*1.5f; }
  x=std::clamp(nx,-6.5f,6.5f); z=std::clamp(nz,-3.5f,3.5f);
 }
};
inline bool validPedestrian(const AmbientPedestrian& p) {
 return std::isfinite(p.x) && std::isfinite(p.z) && std::abs(p.x)<=7.f && std::abs(p.z)<=9.28f && std::isfinite(p.waypointX) && std::isfinite(p.waypointZ) && p.pauseTicks>=0 && p.pauseTicks<=100000;
}
}
