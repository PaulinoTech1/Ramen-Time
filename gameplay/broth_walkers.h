// BROTH WALKERS (Boss directive 2026-11-07 ~16:55 ET). A rare ambient
// comedy encounter paying tribute to the filming of The Walking Dead: Dead
// City in Worcester, MA (Season 2, 2024; Season 3, 2025). Ordinary hungry
// residents shuffle and say "Brooooooth..."; feeding them a bowl returns
// them to normal. NOT zombies, NOT hostile, NO combat, NO new enemy
// faction, NO mandatory quest, NO copyrighted assets (no logo, likenesses,
// costumes, copied dialogue, or soundtrack). The joke works through the
// shuffle animation and the dialogue, and the reveal that they just
// skipped lunch.
// First build (Section 16): one complete encounter near Norwich Street,
// which arrives as a new world area in the same push (AreaId 8, west of
// Worcester Common). Portland Street is the second eligible district: it
// exists in the world and was a documented filming location too (Portland
// and Franklin, Season 2; December 2025 hordes). Main, Federal, Franklin,
// Mechanic, and Union Station have no modeled area yet, so no walker ever
// spawns there. Never spawn in Elm Park, Green Hill Park, or Technocopia
// (none of those is an eligible district here). No cars anywhere: the
// encounter stays pedestrian-and-scooter.
// Spawn rule (Section 5): about 5-10% per eligible district visit (roll
// under 8 on a deterministic 0-99 roll), at most one event per in-game
// day, one roll per district visit, one walker per event in this first
// build. The roll uses the world clock's LCG constants and the world day,
// area, and visit count: deterministic, never the device clock, no new
// generator per frame. One shared encounter for all four players; the
// walker is fed exactly once, with no duplicate reward (there is no reward
// beyond the joke: no XP, no achievement, no quest). A failed or
// interrupted event never touches boss progression (this system holds no
// boss state at all).
#pragma once
#include "world.h"
namespace ramen {
// The encounter stages (directive Section 12). Spawning is the single
// spawn roll on district entry; the walker then shuffles, asks for broth
// when a player comes close, and either gets fed by interaction or
// resolves offscreen by shuffling to a ramen shop.
enum class BrothWalkerStage { Inactive, Spawning, Shuffling, BrothRequest, PlayerInteraction, OffscreenResolution, Fed, NormalPedestrian, Despawn };
struct BrothWalker {
 // Hunched shuffle: 0.25x pedestrian speed (pedestrians walk 0.04/tick).
 // Once fed the walker moves at the ordinary pedestrian value.
 float x{},z{};
 float speed{0.01f};
 bool hunched{true};
 bool armsRaised{true};
 // Dialogue is stored as an id (0-5), never as a string, so the save
 // record stays small and the lines live in exactly one place.
 int dialogueId{0};
};
// The six mandatory dialogue variations (directive Section 4).
inline const char* brothWalkerLine(int dialogueId) {
 switch(dialogueId) {
  case 0: return "Brooooooth...";
  case 1: return "Broth...";
  case 2: return "BROOOOTH!";
  case 3: return "Need... broth...";
  case 4: return "Hot... broth...";
  default: return "Brrrrrooooooth...";
 }
}
struct BrothWalkers {
 BrothWalkerStage stage{BrothWalkerStage::Inactive};
 AreaId district{AreaId::Count};
 int spawnSeed{0};
 int lastEventDay{0};
 int totalEvents{0};
 int fedCount{0};
 bool resolved{false};
 BrothWalker walker{};
 int stageTicks{0};
 // Transient interaction state (not persisted; a save mid-interaction
 // restores the stage, and the interaction simply re-opens on load).
 int activePlayer{-1};
 int dialogueTicks{0};
 // The last (area, visit) the spawn roll ran for: exactly one roll per
 // district visit, so lingering in a district cannot re-roll.
 AreaId lastRollArea{AreaId::Count};
 int lastRollVisit{-1};
 bool active() const { return stage!=BrothWalkerStage::Inactive && stage!=BrothWalkerStage::Despawn; }
 // Districts with a modeled area that was a documented filming location.
 static bool eligibleDistrict(AreaId area) {
  return area==AreaId::NorwichStreet || area==AreaId::PortlandStreet;
 }
 // Deterministic 0-99 roll from the world clock's LCG constants. Same
 // (day, area, visits) always gives the same roll; no device clock.
 static int spawnRoll(int day,AreaId area,int visits) {
  const unsigned v=static_cast<unsigned>(day)*1103515245u+12345u+static_cast<unsigned>(area)*40503u+static_cast<unsigned>(visits)*97u;
  return static_cast<int>((v>>16)%100u);
 }
 static constexpr int kSpawnChance=8; // 8% per eligible visit: inside the 5-10% target.
 // Where the walker stands when the event spawns: beside a building in
 // the district. Norwich: west side. Portland: east side (the ledger
 // office holds the west side already).
 static void spawnAnchor(AreaId area,float& x,float& z) {
  if(area==AreaId::PortlandStreet) { x=5.f; z=2.f; }
  else { x=-5.f; z=-2.f; }
 }
 // One roll per eligible district visit. Returns true only on the frame
 // the event spawns. Blocked covers cinematic / boss / conflicting scene
 // (Session passes those in); this system never spawns during them.
 bool maybeSpawn(AreaId area,int day,int visits,bool blocked) {
  if(stage!=BrothWalkerStage::Inactive) return false;
  if(!eligibleDistrict(area) || blocked) return false;
  if(day==lastEventDay) return false; // at most one event per in-game day
  if(area==lastRollArea && visits==lastRollVisit) return false; // already rolled this visit
  lastRollArea=area; lastRollVisit=visits;
  const int roll=spawnRoll(day,area,visits);
  if(roll>=kSpawnChance) return false;
  stage=BrothWalkerStage::Spawning; district=area; spawnSeed=roll;
  spawnAnchor(area,walker.x,walker.z);
  walker.speed=0.01f; walker.hunched=true; walker.armsRaised=true;
  walker.dialogueId=roll%6;
  stageTicks=0; resolved=false; fedCount=0; activePlayer=-1; dialogueTicks=0;
  totalEvents=std::min(100000,totalEvents+1);
  lastEventDay=day;
  stage=BrothWalkerStage::Shuffling;
  return true;
 }
 bool nearWalker(const std::array<WorldWalker,12>& walkers,unsigned player) const {
  if(player>=12) return false;
  if(stage!=BrothWalkerStage::Shuffling && stage!=BrothWalkerStage::BrothRequest) return false;
  const float dx=walkers[player].x-walker.x,dz=walkers[player].z-walker.z;
  return dx*dx+dz*dz<=4.f;
 }
 // Square near the walker starts the interaction. Returns false if the
 // walker is not asking, or was already fed (fed exactly once).
 bool interact(int player,unsigned presence) {
  if(player<0 || player>=12) return false;
  if(stage!=BrothWalkerStage::Shuffling && stage!=BrothWalkerStage::BrothRequest) return false;
  if(fedCount>0) return false;
  (void)presence;
  stage=BrothWalkerStage::PlayerInteraction; activePlayer=player;
  dialogueTicks=240; stageTicks=0;
  return true;
 }
 // Advance timers and move the walker. Called every exploring tick.
 // The guard is Inactive, not !active(): Despawn still needs one tick
 // here so stepInteraction can retire it to Inactive below.
 void step(const std::array<WorldWalker,12>& walkers,unsigned presence) {
  if(stage==BrothWalkerStage::Inactive) return;
  // This step only moves the walker within its district. Leaving the
  // district is handled by leaveDistrict(), which Session calls when the
  // area changes away from the event district.
  if(stage==BrothWalkerStage::Shuffling || stage==BrothWalkerStage::BrothRequest) {
   // Shuffle slowly toward the nearest present player; stop and ask when
   // one comes close. Never fast, never hostile: no damage, no chase.
   float best=1e9f; float tx=walker.x,tz=walker.z;
   for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) {
    const float dx=walkers[i].x-walker.x,dz=walkers[i].z-walker.z;
    const float d=dx*dx+dz*dz;
    if(d<best) { best=d; tx=walkers[i].x; tz=walkers[i].z; }
   }
   if(best<16.f && stage==BrothWalkerStage::Shuffling) { stage=BrothWalkerStage::BrothRequest; stageTicks=0; }
   if(best>=4.f) {
    const float dx=tx-walker.x,dz=tz-walker.z;
    const float len=std::sqrt(dx*dx+dz*dz);
    if(len>0.001f) { walker.x=std::clamp(walker.x+dx/len*walker.speed,-7.f,7.f); walker.z=std::clamp(walker.z+dz/len*walker.speed,-9.28f,9.28f); }
   }
  } else if(stage==BrothWalkerStage::OffscreenResolution) {
   // Shuffle toward the ramen shop, then leave. No punishment for being
   // ignored: the walkers sort themselves out and nobody dies hungry.
   const float dx=-5.f-walker.x,dz=-2.f-walker.z;
   const float len=std::sqrt(dx*dx+dz*dz);
   if(len<1.f) { stage=BrothWalkerStage::Despawn; stageTicks=0; }
   else if(len>0.001f) { walker.x=std::clamp(walker.x+dx/len*0.02f,-7.f,7.f); walker.z=std::clamp(walker.z+dz/len*0.02f,-9.28f,9.28f); }
  } else if(stage==BrothWalkerStage::NormalPedestrian) {
   // Fed and ordinary again: stroll toward the east gate, then leave.
   walker.x=std::clamp(walker.x+0.02f,-7.f,7.f);
   if(walker.x>=6.5f) { stage=BrothWalkerStage::Despawn; stageTicks=0; }
  }
 }
 void stepInteraction() {
  if(stage==BrothWalkerStage::Inactive) return;
  if(stage==BrothWalkerStage::PlayerInteraction) {
   dialogueTicks=std::clamp(dialogueTicks,0,100000); // soak depth 4
   if(--dialogueTicks<=0) {
    // The bowl is shared, the posture straightens, the speed returns to
    // the ordinary pedestrian value. Fed exactly once per event.
    stage=BrothWalkerStage::Fed; fedCount=1; resolved=true;
    walker.hunched=false; walker.armsRaised=false; walker.speed=0.04f;
    stageTicks=0; activePlayer=-1;
   }
   return;
  }
  if(stageTicks<100000) ++stageTicks; // soak depth 4: saturate like the other modal tick counters
  if((stage==BrothWalkerStage::Shuffling || stage==BrothWalkerStage::BrothRequest) && stageTicks>=600) {
   // Ignored for 600 ticks: the walkers head for the ramen shop and the
   // encounter resolves offscreen. No quest, no penalty.
   stage=BrothWalkerStage::OffscreenResolution; stageTicks=0; resolved=true;
  } else if(stage==BrothWalkerStage::Fed && stageTicks>=120) {
   stage=BrothWalkerStage::NormalPedestrian; stageTicks=0;
  } else if(stage==BrothWalkerStage::NormalPedestrian && stageTicks>=120) {
   stage=BrothWalkerStage::Despawn; stageTicks=0;
  } else if(stage==BrothWalkerStage::OffscreenResolution && stageTicks>=300) {
   stage=BrothWalkerStage::Despawn; stageTicks=0;
  } else if(stage==BrothWalkerStage::Despawn) {
   stage=BrothWalkerStage::Inactive; stageTicks=0; activePlayer=-1;
  }
 }
 // Leave the district mid-event: the encounter resolves offscreen rather
 // than following the party or lingering. Session calls this when the
 // area changes away from the event district.
 void leaveDistrict() {
  if(!active()) return;
  if(stage==BrothWalkerStage::PlayerInteraction) return; // an open interaction finishes first
  if(stage!=BrothWalkerStage::Shuffling && stage!=BrothWalkerStage::BrothRequest) return; // already resolving; do not reset its timer
  stage=BrothWalkerStage::OffscreenResolution; stageTicks=0; resolved=true;
 }
 std::string text(unsigned presence) const {
  if(!active()) return "";
  const std::string line=brothWalkerLine(walker.dialogueId);
  switch(stage) {
   case BrothWalkerStage::Shuffling:
   case BrothWalkerStage::BrothRequest: {
    std::string out="A hungry resident shuffles toward you, arms raised, head tilted.\nBROTH WALKER: \""+line+"\"";
    if(stage==BrothWalkerStage::BrothRequest) out+="\n(The walker gestures toward a nearby ramen restaurant.)";
    return out;
   }
   case BrothWalkerStage::PlayerInteraction: {
    const std::string p="PLAYER "+std::to_string(activePlayer+1);
    return p+": \"You guys okay?\"\nBROTH WALKER: \""+line+"\"\n"+p+": \"What?\"\nBROTH WALKER: \"Need... broth...\"\nEMPLOYEE: \"Oh, come on. Not again.\"\n"+p+": \"What's wrong with them?\"\nEMPLOYEE: \"They haven't eaten.\"";
   }
   case BrothWalkerStage::Fed: {
    (void)presence; // one shared encounter: every present player watches the same fed walker.
    return "The walker sits down, eats, and straightens up.\nFORMER BROTH WALKER: \"Oh, thanks.\"\nPLAYER: \"You feeling better?\"\nFORMER BROTH WALKER: \"Yeah. I skipped lunch.\"";
   }
   case BrothWalkerStage::NormalPedestrian:
    return "(The former Broth Walker strolls off, fed and ordinary again.)";
   case BrothWalkerStage::OffscreenResolution:
    return "(The hungry residents shuffle toward the ramen shop. They will sort themselves out.)";
   default: return "";
  }
 }
};
inline bool validBrothWalkers(const BrothWalkers& b) {
 const int stage=static_cast<int>(b.stage);
 if(stage<0 || stage>static_cast<int>(BrothWalkerStage::Despawn)) return false;
 if(b.district!=AreaId::Count && (static_cast<int>(b.district)<0 || static_cast<int>(b.district)>=static_cast<int>(AreaId::Count))) return false;
 if(b.district!=AreaId::Count && !BrothWalkers::eligibleDistrict(b.district)) return false;
 if(b.spawnSeed<0 || b.spawnSeed>=100) return false;
 if(b.lastEventDay<0 || b.lastEventDay>100000) return false;
 if(b.totalEvents<0 || b.totalEvents>100000) return false;
 if(b.fedCount<0 || b.fedCount>1) return false;
 if(!std::isfinite(b.walker.x) || !std::isfinite(b.walker.z) || std::abs(b.walker.x)>7.f || std::abs(b.walker.z)>9.28f) return false;
 if(b.walker.speed<0.001f || b.walker.speed>0.04f) return false;
 if(b.walker.dialogueId<0 || b.walker.dialogueId>5) return false;
 if(b.stageTicks<0 || b.stageTicks>100000 || b.dialogueTicks<0 || b.dialogueTicks>100000) return false;
 if(b.activePlayer<-1 || b.activePlayer>11) return false;
 if(b.lastRollVisit<-1 || b.lastRollVisit>100000) return false;
 return true;
}
inline std::string saveBrothWalkers(const BrothWalkers& b) {
 const auto payload=std::to_string(static_cast<int>(b.stage))+" "+std::to_string(b.district==AreaId::Count?-1:static_cast<int>(b.district))+" "+std::to_string(b.spawnSeed)+" "+std::to_string(b.lastEventDay)+" "+std::to_string(b.totalEvents)+" "+std::to_string(b.fedCount)+" "+std::to_string(b.resolved?1:0)+" "+std::to_string(b.walker.x)+" "+std::to_string(b.walker.z)+" "+std::to_string(b.walker.speed)+" "+std::to_string(b.walker.hunched?1:0)+" "+std::to_string(b.walker.armsRaised?1:0)+" "+std::to_string(b.walker.dialogueId)+" "+std::to_string(b.stageTicks)+" "+std::to_string(b.lastRollArea==AreaId::Count?-1:static_cast<int>(b.lastRollArea))+" "+std::to_string(b.lastRollVisit);
 return "RTBROTH 2 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadBrothWalkers(const std::string& text,BrothWalkers& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTBROTH" || (version!=1 && version!=2)) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 BrothWalkers b; int stage{-1},district{-1},resolved{-1},hunched{-1},arms{-1},rollArea{-1};
 if(!(s>>stage>>district>>b.spawnSeed>>b.lastEventDay>>b.totalEvents>>b.fedCount>>resolved>>b.walker.x>>b.walker.z>>b.walker.speed>>hunched>>arms>>b.walker.dialogueId>>b.stageTicks>>rollArea>>b.lastRollVisit)) return false;
 // Version 1 encoded the moving AreaId::Count value. In nine-area
 // builds 9 meant no area; walkers cannot inhabit the new lake (9).
 // Only migrate the unambiguous inactive sentinel and untouched roll.
 if(version==1) {
  if(district==9 && (stage==static_cast<int>(BrothWalkerStage::Inactive) || stage==static_cast<int>(BrothWalkerStage::Despawn))) district=static_cast<int>(AreaId::Count);
  if(rollArea==9 && b.lastRollVisit==-1) rollArea=static_cast<int>(AreaId::Count);
 } else {
  if(district==-1) district=static_cast<int>(AreaId::Count);
  if(rollArea==-1) rollArea=static_cast<int>(AreaId::Count);
 }
 if(stage<0 || stage>static_cast<int>(BrothWalkerStage::Despawn)) return false;
 if(district<0 || district>static_cast<int>(AreaId::Count)) return false;
 if(resolved<0 || resolved>1 || hunched<0 || hunched>1 || arms<0 || arms>1) return false;
 if(rollArea<0 || rollArea>static_cast<int>(AreaId::Count)) return false;
 b.stage=static_cast<BrothWalkerStage>(stage);
 b.district=static_cast<AreaId>(district);
 b.resolved=resolved==1;
 b.walker.hunched=hunched==1; b.walker.armsRaised=arms==1;
 b.lastRollArea=static_cast<AreaId>(rollArea);
 // Transient state never survives a load: a restored Despawn is Inactive,
 // and an open interaction re-opens from its stage (PLAYER 1 resumes it).
 b.activePlayer=-1;
 if(b.stage==BrothWalkerStage::PlayerInteraction) b.activePlayer=0;
 if(b.stage==BrothWalkerStage::Despawn) b.stage=BrothWalkerStage::Inactive;
 if(b.stage==BrothWalkerStage::PlayerInteraction) b.dialogueTicks=240;
 else b.dialogueTicks=0;
 s>>std::ws; if(!s.eof() || !validBrothWalkers(b)) return false;
 destination=b; return true;
}
} // namespace ramen
