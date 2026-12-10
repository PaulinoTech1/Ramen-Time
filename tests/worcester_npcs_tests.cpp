// The people of Worcester (Living Worcester): eight authored NPCs with
// schedules, rotating dialogue in ordinary language, bounded relationships
// (familiarity/trust/respect/resentment), concrete event facts (no reputation
// meter), the Exploitative Owner's three-fact evidence chain, RTNPC
// persistence, and ambient pedestrians.
#include <iostream>
#include <string>
#include "../gameplay/worcester_npcs.h"
#include "../gameplay/world_clock.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static WorldClock clockAt(int hour) { WorldClock c; c.day=1; c.minuteOfDay=hour*60; c.tickInMinute=0; return c; }
int main() {
 // --- Roster: 8 NPCs, stable ids, distinct areas and hours ---
 require(kNpcCount==9,"nine authored NPCs in the vertical slice (Geno joined)");
 require(std::string(npcDef(NpcId::KindEmployee).name).find("Mara")!=std::string::npos,"the Kind Employee is Mara");
 require(std::string(npcDef(NpcId::UnfriendlyChef).name).find("Okafor")!=std::string::npos,"the Unfriendly Chef is Chef Okafor");
 require(std::string(npcDef(NpcId::ExploitativeOwner).name).find("Vance")!=std::string::npos,"the Exploitative Owner is Mr. Vance");
 require(std::string(npcDef(NpcId::RecipeBroker).name).find("Silas")!=std::string::npos,"the Recipe Broker is Silas");
 require(npcDef(NpcId::KindEmployee).area==AreaId::Market,"Mara works at the Market");
 require(npcDef(NpcId::TiredEmployee).area==AreaId::Canal,"Dev works in the Canal District");
 require(npcDef(NpcId::EstablishedCouple).area==AreaId::KelleySquare,"Ana and Ben are in Kelley Square");
 require(npcDef(NpcId::ExploitativeOwner).area==AreaId::Canal,"Vance's restaurant is in the Canal District");
 // No moral labels in the definitions: the personality field is guidance,
 // and no line announces GOOD or EVIL.
 for(int i=0;i<kNpcCount;i++) { const auto& def=kNpcDefs[static_cast<std::size_t>(i)]; require(def.idStr!=nullptr && *def.idStr,"every NPC has a stable id"); require(def.personality!=nullptr && *def.personality,"every NPC has writing guidance"); for(int l=0;l<4;l++) { require(def.lines[l]!=nullptr && *def.lines[l],"every NPC has four dialogue lines"); require(std::string(def.lines[l]).find("GOOD") == std::string::npos && std::string(def.lines[l]).find("EVIL") == std::string::npos,"no moral labels in dialogue"); } }
 // Boasts are corrected, except Geno's greatness (Boss 2026-11-09): Okafor
 // claims his broth is the best in the Market, and Mara corrects him by
 // asking whether Geno agrees, with Geno's full title. Geno's own verdict
 // that Kuru Kuru settled first place stands without a correction.
 {
  bool okaforBoasts=false,maraCorrects=false;
  for(const auto* line:npcDef(NpcId::UnfriendlyChef).lines)
   if(std::string(line).find("best in this Market")!=std::string::npos) okaforBoasts=true;
  for(const auto* line:npcDef(NpcId::KindEmployee).lines)
   if(std::string(line).find("Okafor")!=std::string::npos && std::string(line).find("Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen)")!=std::string::npos) maraCorrects=true;
  require(okaforBoasts,"Okafor claims his broth is the best in the Market");
  require(maraCorrects,"Mara corrects Okafor by asking whether Geno agrees, with Geno's full title");
 }
 // --- Schedules: presence follows the clock and the player's area ---
 {
  NpcRoster r;
  r.step(clockAt(10),AreaId::Market);
  require(r.present(NpcId::KindEmployee),"Mara is present at 10:00 at the Market");
  require(r.present(NpcId::UnfriendlyChef),"Chef Okafor is present at 10:00 at the Market");
  require(!r.present(NpcId::TiredEmployee),"Dev is not at the Market (he works in the Canal)");
  require(!r.present(NpcId::EstablishedCouple),"Ana and Ben are not out at 10:00 (they appear at noon)");
  r.step(clockAt(13),AreaId::KelleySquare);
  require(r.present(NpcId::EstablishedCouple),"Ana and Ben are in Kelley Square at 13:00");
  require(!r.present(NpcId::KindEmployee),"Mara is not in Kelley Square");
  r.step(clockAt(20),AreaId::Market);
  require(r.present(NpcId::KindEmployee) && r.present(NpcId::UnfriendlyChef),"Mara and Okafor keep evening hours at 20:00 (PLAY-SOLO-1 Phase 2)");
  r.step(clockAt(23),AreaId::Market);
  require(!r.present(NpcId::KindEmployee) && !r.present(NpcId::UnfriendlyChef),"Mara and Okafor are off shift at 23:00");
 }
 // --- Dialogue: rotating lines, familiarity grows, bounded ---
 {
  NpcRoster r;
  const std::string first=r.talk(NpcId::KindEmployee);
  require(std::string(first).find("usual")!=std::string::npos,"Mara's first line is the usual order");
  require(r.npcs[0].rel.familiarity==1 && r.knows(NpcId::KindEmployee,NpcEvent::Talked),"talking raises familiarity and sets Talked");
  const std::string second=r.talk(NpcId::KindEmployee);
  require(std::string(second).find("scallions")!=std::string::npos,"Mara's second line remembers the order");
  for(int i=0;i<20;i++) r.talk(NpcId::KindEmployee);
  require(r.npcs[0].rel.familiarity==10,"familiarity caps at 10");
  // The Stubborn Regular never redeems: his lines stay complaints.
  const std::string reg=r.talk(NpcId::StubbornRegular);
  require(std::string(reg).find("used to be better")!=std::string::npos,"the Regular complains first");
  // The Couple's ordinary romance.
  const std::string c1=r.talk(NpcId::EstablishedCouple);
  require(std::string(c1).find("hungry")!=std::string::npos,"Ana and Ben bicker about hunger");
 }
 // --- Relationships: events move trust/respect/resentment, bounded ---
 {
  NpcRoster r;
  r.recordEvent(NpcId::KindEmployee,NpcEvent::Helped);
  require(r.npcs[0].rel.trust==7 && r.npcs[0].rel.respect==6,"helping raises trust and respect");
  r.recordEvent(NpcId::KindEmployee,NpcEvent::BrokePromise);
  require(r.npcs[0].rel.trust==4 && r.npcs[0].rel.resentment==2,"breaking a promise lowers trust and raises resentment");
  for(int i=0;i<20;i++) r.recordEvent(NpcId::KindEmployee,NpcEvent::Helped);
  require(r.npcs[0].rel.trust==10,"trust caps at 10");
  for(int i=0;i<20;i++) r.recordEvent(NpcId::KindEmployee,NpcEvent::BrokePromise);
  require(r.npcs[0].rel.trust==0 && r.npcs[0].rel.resentment==10,"trust floors at 0 and resentment caps at 10");
  // The Broker's lie costs trust.
  r.recordEvent(NpcId::RecipeBroker,NpcEvent::CaughtBrokerLie);
  require(r.npcs[5].rel.trust==3,"catching the Broker's lie lowers trust");
 }
 // --- The Exploitative Owner: three facts establish it, gossip does not ---
 {
  NpcRoster r;
  require(!r.ownerExploitationEstablished(),"no evidence yet: not established");
  r.recordEvent(NpcId::ExploitativeOwner,NpcEvent::SawExhaustion);
  require(!r.ownerExploitationEstablished(),"one fact is not enough");
  r.recordEvent(NpcId::ExploitativeOwner,NpcEvent::HeardFormerEmployee);
  require(!r.ownerExploitationEstablished(),"two facts are not enough");
  r.recordEvent(NpcId::ExploitativeOwner,NpcEvent::HeardScheduling);
  require(r.ownerExploitationEstablished(),"all three facts establish the exploitation");
  require(kOwnerEvidence.size()==3,"three evidence facts are authored");
  require(std::string(kOwnerEvidence[1]).find("withheld")!=std::string::npos,"the former employee's account names withheld wages");
 }
 // --- Ambient pedestrians: walk, pause, stay out of the center ---
 {
  AmbientPedestrian p; p.x=-5; p.z=-2; p.waypointX=5; p.waypointZ=2; p.seed=42;
  const float sx=p.x,sz=p.z;
  for(int i=0;i<600;i++) { p.step(); require(validPedestrian(p),"the pedestrian stays valid"); const float dc=std::sqrt(p.x*p.x+p.z*p.z); require(dc>=1.4f,"the pedestrian stays out of the central circle"); }
  require(p.x!=sx || p.z!=sz,"the pedestrian actually moves");
 }
 // --- Persistence: RTNPC roundtrip, corruption, invalid ---
 {
  NpcRoster r;
  r.talk(NpcId::KindEmployee); r.talk(NpcId::KindEmployee);
  r.recordEvent(NpcId::ExploitativeOwner,NpcEvent::SawExhaustion);
  r.recordEvent(NpcId::RecipeBroker,NpcEvent::CaughtBrokerLie);
  const auto saved=saveNpcRoster(r);
  require(saved.rfind("RTNPC 2 ",0)==0,"the roster record is version 2 (Geno joined)");
  NpcRoster restored;
  require(loadNpcRoster(saved,restored) && saveNpcRoster(restored)==saved,"RTNPC roundtrip is exact");
  require(restored.npcs[0].rel.familiarity==2 && restored.knows(NpcId::KindEmployee,NpcEvent::Talked),"restored familiarity and Talked");
  require(restored.knows(NpcId::ExploitativeOwner,NpcEvent::SawExhaustion),"restored evidence flag");
  require(restored.npcs[5].rel.trust==3,"restored Broker trust");
  auto bad=saved; bad[bad.size()-2]='8';
  NpcRoster keep=restored;
  require(!loadNpcRoster(bad,restored),"corrupt RTNPC rejected");
  require(saveNpcRoster(restored)==saveNpcRoster(keep),"rejected load preserves state");
  require(!loadNpcRoster("",restored) && !loadNpcRoster("RTNPC 3 0\n0",restored),"empty and wrong-version records rejected");
  // Version 1 (8 entries, before Geno) still loads, with Geno defaulted.
  std::string payload; for(int i=0;i<8;i++) payload+="0 0 0 0 0 0 ";
  std::string v1="RTNPC 1 "+std::to_string(mealHash(payload))+"\n"+payload;
  NpcRoster old; require(loadNpcRoster(v1,old),"a version 1 roster still loads");
  require(old.npcs[8].rel.familiarity==0 && old.npcs[8].lineIndex==0,"Geno defaults on a version 1 load");
 }
 std::cout<<"worcester_npcs checks="<<checks<<" PASS\n"; return 0;
}
