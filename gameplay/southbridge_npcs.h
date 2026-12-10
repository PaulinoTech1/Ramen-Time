// SOUTHBRIDGE STREET LOCALS (Historical Worcester M6). The four people
// who make Southbridge Street feel inhabited, on the Worcester NPC roster
// pattern (gameplay/worcester_npcs.h): fixed positions, presence windows
// by in-game hour, rotating dialogue lines, familiarity that grows with
// talk and is bounded 0-10. No quests, no rewards, no achievements, no
// boss, no Domain unlock. All four are GAME FICTION: no real person is
// depicted, and no line asserts a current operating status for any real
// venue. Two of them close the evidence-chain gap the NPC-memory docs
// carried since The People Remember: Rosa is the former Vance's employee
// whose account wires HeardFormerEmployee, and Tomas is the current
// Vance's line cook whose lunch-break deflection wires HeardScheduling.
// Talking to Dev already wires SawExhaustion, so the three facts together
// establish the exploitation chain in live play for the first time.
// Positions are clear of the landmark triggers (Miss Ramen (-5,-2),
// Totality wall (0,-2), Hurricane Betty's (5,-2), each radius 2): June
// sits 2.5 from the diner and the wall, Rosa 2.5 from the wall and
// Betty's, Tomas and Eddie 3.16 from their nearest landmark, so Square
// near a landmark still examines the landmark and Square near a local
// still talks to the local.
#pragma once
#include "world.h"
#include "world_clock.h"
namespace ramen {
enum class SouthbridgeNpcId { JuneCook, RosaFormer, TomasLineCook, EddieRegular, Count };
inline constexpr int kSouthbridgeNpcCount=4;
struct SouthbridgeNpcDef {
 SouthbridgeNpcId id; const char* idStr; const char* name;
 float x{},z{}; // fixed position on Southbridge Street (interaction radius 2)
 int startHour; int endHour; // in-game hours present (start inclusive, end exclusive)
 const char* personality; // internal writing guidance only, never displayed
 const char* lines[4]; // dialogue, in ordinary language
};
inline constexpr std::array<SouthbridgeNpcDef,4> kSouthbridgeNpcDefs{{
 {SouthbridgeNpcId::JuneCook,"june_cook","June (Miss Ramen cook)",-2.5f,-2.f,7,19,"Warm, dry, unbothered. Has heard every order twice.",
  {"\"House bowl's #812. Same number as the car.\"","\"The railroad ran right behind us before the ramen. Still does, some mornings.\"","\"Regulars sit at the same stool for years. I stopped asking why.\"","\"You want the usual? You haven't ordered yet. I just like saying it.\""}},
 {SouthbridgeNpcId::RosaFormer,"rosa_former","Rosa (former Vance's cook)",2.5f,-2.f,10,18,"Plainspoken, done being polite about the old kitchen.",
  {"\"Vance withheld two weeks of my wages. When I asked, he said anyone who complained would be next.\"","\"I left the kitchen, not the work. I still cook. Just not for him.\"","\"I still have my knives. That's the whole story.\"","\"Tell Dev I said hello. He knows.\""}},
 {SouthbridgeNpcId::TomasLineCook,"tomas_line_cook","Tomas (Vance's line cook, on break)",-4.f,1.f,11,14,"Hungry, careful, on the clock even off it. Changes the subject when scheduling comes up.",
  {"\"Don't tell Vance I'm eating here. Break's break.\"","\"The board says I'm off Thursday. I'm working Thursday.\"","\"Scheduling?\" He looks at his bowl. \"Ask the board. The board lies better than I do.\"","\"June's broth is the only honest thing on this street.\""}},
 {SouthbridgeNpcId::EddieRegular,"eddie_regular","Eddie (Betty's regular)",4.f,1.f,12,20,"Content, certain, a one-bowl man. Has opinions about menus.",
  {"\"One bowl. That's the whole menu. That's the whole point.\"","\"SAVING THE WORLD ONE BOWL AT A TIME. You read the sign, right?\"","\"People come here to stop choosing. One bowl, no decisions.\"","\"I tried the ramen places. Too many choices. I came back.\""}},
}};
inline const SouthbridgeNpcDef& southbridgeNpcDef(SouthbridgeNpcId id) {
 // Corrupt id fails closed to an empty def (depth 6).
 static constexpr SouthbridgeNpcDef kEmpty{SouthbridgeNpcId::Count,"","",0.f,0.f,0,0,"",{"","","",""}};
 return (id>=static_cast<SouthbridgeNpcId>(0) && id<SouthbridgeNpcId::Count) ? kSouthbridgeNpcDefs[static_cast<std::size_t>(id)] : kEmpty;
}
inline bool validSouthbridgeNpcId(SouthbridgeNpcId id) { return id>=static_cast<SouthbridgeNpcId>(0) && id<SouthbridgeNpcId::Count; }
// Schedule legibility (weather/time refinement 2026-12-09): same away
// line contract as the main roster, so a local's empty spot names the
// hour they return.
inline bool southbridgeNpcPresentAtHour(const SouthbridgeNpcDef& def,int hour) {
 // One derivation with the locals step (depth 6).
 return hourWindowPresent(def.startHour,def.endHour,hour);
}
inline std::string southbridgeNpcAwayLine(const SouthbridgeNpcDef& def) {
 // Null name crashed and a corrupt window fabricated the return
 // hour (depth 6, scheduleAwayText parity).
 if(def.name==nullptr || !*def.name) return "";
 if(def.startHour<0 || def.endHour<=def.startHour || def.endHour>24) return "";
 const auto pad=[](int v) { return (v<10?"0":"")+std::to_string(v); };
 return std::string(def.name)+" is away. Back at "+pad(def.startHour)+":00.";
}
inline SouthbridgeNpcId nearestAbsentSouthbridgeNpc(float x,float z,int hour) {
 SouthbridgeNpcId best=SouthbridgeNpcId::Count; float bestD=4.f;
 for(int i=0;i<kSouthbridgeNpcCount;i++) {
  const auto& def=kSouthbridgeNpcDefs[static_cast<std::size_t>(i)];
  if(southbridgeNpcPresentAtHour(def,hour)) continue;
  const float dx=x-def.x,dz=z-def.z,d=dx*dx+dz*dz;
  if(d<=bestD) { bestD=d; best=static_cast<SouthbridgeNpcId>(i); }
 }
 return best;
}
// Recognition lines (named NPC depth, 2026-12-09), same contract as
// the roster table in worcester_npcs.h: on the talk that raises
// familiarity to 5, the rotating line gains this coda, once per save,
// rotation not consumed. Indexed by SouthbridgeNpcId.
inline constexpr std::array<const char*,4> kSouthbridgeRecognition{{
 "\"Stool is yours when you want it, honey. I stopped asking your order.\"", // June
 "\"You listen. Most people just nod. That counts for something.\"", // Rosa
 "\"You are not going to tell Vance. I can tell by now.\"", // Tomas
 "\"You get it. One bowl. You are one of us now.\"", // Eddie
}};
inline const char* southbridgeRecognitionLine(SouthbridgeNpcId id) {
 if(id<static_cast<SouthbridgeNpcId>(0) || id>=SouthbridgeNpcId::Count) return "";
 return kSouthbridgeRecognition[static_cast<std::size_t>(id)];
}
struct SouthbridgeNpcState {
 int familiarity{};
 bool present{};
 int lineIndex{};
};
struct SouthbridgeNpcs {
 std::array<SouthbridgeNpcState,4> npcs{};
 // Presence follows the schedule and the player's area: a local is
 // present when the clock hour is in their window and the player is on
 // Southbridge Street.
 void step(const WorldClock& clock,AreaId playerArea) {
  const int h=clock.hour();
  for(int i=0;i<4;i++) { const auto& def=kSouthbridgeNpcDefs[static_cast<std::size_t>(i)]; npcs[static_cast<std::size_t>(i)].present=(hourWindowPresent(def.startHour,def.endHour,h) && playerArea==AreaId::SouthbridgeStreet); }
 }
 bool present(SouthbridgeNpcId id) const { return validSouthbridgeNpcId(id) && npcs[static_cast<std::size_t>(id)].present; }
 // The nearest present local within radius 2 of a walker, or Count if none.
 SouthbridgeNpcId nearestNpc(float x,float z) const {
  SouthbridgeNpcId best=SouthbridgeNpcId::Count; float bestD=4.f;
  for(int i=0;i<4;i++) {
   if(!npcs[static_cast<std::size_t>(i)].present) continue;
   const auto& def=kSouthbridgeNpcDefs[static_cast<std::size_t>(i)];
   const float dx=x-def.x,dz=z-def.z,d=dx*dx+dz*dz;
   if(d<=bestD) { bestD=d; best=static_cast<SouthbridgeNpcId>(i); }
  }
  return best;
 }
 // Talk to a local: familiarity grows (bounded), and a dialogue line is
 // returned (rotating through their lines). The talk that raises
 // familiarity to 5 appends the recognition coda.
 std::string talk(SouthbridgeNpcId id) {
  if(!validSouthbridgeNpcId(id)) return "";
  auto& st=npcs[static_cast<std::size_t>(id)];
  st.familiarity=std::clamp(st.familiarity,0,10);
  const bool recognition=st.familiarity==4;
  st.familiarity=std::min(10,st.familiarity+1);
  const auto& def=southbridgeNpcDef(id);
  if(st.lineIndex<0 || st.lineIndex>3) st.lineIndex=0;
  std::string line=def.lines[st.lineIndex];
  st.lineIndex=(st.lineIndex+1)%4;
  if(recognition) { line+=" "; line+=southbridgeRecognitionLine(id); }
  return line;
 }
};
inline bool validSouthbridgeNpcs(const SouthbridgeNpcs& s) {
 for(const auto& st:s.npcs) {
  if(st.familiarity<0 || st.familiarity>10 || st.lineIndex<0 || st.lineIndex>3) return false;
 }
 return true;
}
inline std::string saveSouthbridgeNpcs(const SouthbridgeNpcs& s) {
 std::ostringstream out; out.imbue(std::locale::classic());
 for(int i=0;i<4;i++) { const auto& st=s.npcs[static_cast<std::size_t>(i)]; out<<st.familiarity<<' '<<st.lineIndex<<' '; }
 const auto payload=out.str(); return "RTSBNPC 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadSouthbridgeNpcs(const std::string& text,SouthbridgeNpcs& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTSBNPC" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 SouthbridgeNpcs r;
 for(int i=0;i<4;i++) { auto& st=r.npcs[static_cast<std::size_t>(i)]; if(!(s>>st.familiarity>>st.lineIndex)) return false; st.present=false; }
 s>>std::ws; if(!s.eof() || !validSouthbridgeNpcs(r)) return false;
 if(text!=saveSouthbridgeNpcs(r)) return false; // canonical only (depth 6)
 destination=r; return true;
}
} // namespace ramen
