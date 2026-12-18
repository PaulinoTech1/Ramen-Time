// Shop door Confirm (HW-1b observation, 2026-12-17): eleven open
// district shop doors had a walk-up speaker within talk reach (Owen at
// The Conservatory, Sal and Ray at Ledger & Ladle, ...), and the
// speaker's line ate every order press while the guide promised the
// bowl. The Stuggle Brother starts his walk on The Peanut's door and
// did the same. An open shop door the presser stands at now outranks
// walk-up talk and the Stuggle Brother; the walk-up prompt, the talk
// candidates, and the press agree; and every speaker is still
// reachable from their own spot, outside the door.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const std::string& what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void defeatAll(Session& s) { for(auto& b:s.bossProgress.bosses) b.defeated=true; }
static void press(Session& s,unsigned presence) {
 if(s.ambientPaging()) { s.ambientText.clear(); s.ambientTextTicks=0; }
 auto go=idle(); go[0].interact=true; s.step(go,presence);
}
static float d2(float ax,float az,float bx,float bz) { const float dx=ax-bx,dz=az-bz; return dx*dx+dz*dz; }
int main() {
 constexpr unsigned presence=1u;
 int overlapped=0,reached=0; bool stuggleTalked=false;
 for(std::size_t si=0;si<kDistrictRamenShops.size();si++) {
  const auto& shop=kDistrictRamenShops[si];
  const std::string tag=std::string(shop.shopName)+": ";
  // Where the player stands: the door itself, and the middle of each
  // lens where a walk-up speaker's talk reach overlaps the door's
  // (both radius 2, so spots under 4 apart): the case this fix is for.
  std::vector<std::pair<float,float>> spots{{shop.x,shop.z}};
  for(int sp=0;sp<kWalkupSpeakerCount;sp++) {
   const auto& spot=kWalkupSpots[static_cast<std::size_t>(sp)];
   if(spot.area==shop.area && d2(spot.x,spot.z,shop.x,shop.z)<16.f) spots.push_back({(spot.x+shop.x)*0.5f,(spot.z+shop.z)*0.5f});
  }
  for(std::size_t k=0;k<spots.size();k++) {
   const float px=spots[k].first,pz=spots[k].second;
   HEAP_SESSION(s);
   exploreIn(s,shop.area,presence); defeatAll(s);
   s.stuggle.present=false;
   s.world.walkers[0].x=px; s.world.walkers[0].z=pz;
   s.step(idle(),presence); s.step(idle(),presence);
   s.world.walkers[0].x=px; s.world.walkers[0].z=pz;
   if(s.world.nearGate(0) || s.bossChallengeAt(0)!=BossId::Count) continue;
   if(s.npcs.nearestNpc(px,pz)!=NpcId::Count) continue; // roster NPCs keep their priority (Dev at Vessel Nine)
   const std::string where=tag+(k==0?"door":"lens toward a speaker")+": ";
   require(s.atOpenShopDoor(0),where+"the door is open with every boss down");
   require(s.walkupBranchIndex(0)<0,where+"no walk-up branch at an open door");
   require(s.chatBranchId(0)<0,where+"no chat branch at an open door");
   require(s.talkCandidates(0).empty(),where+"no walk-up or chat talk candidate at an open door");
   require(s.walkupPromptLines(presence).empty(),where+"no walk-up prompt at an open door");
   const auto guide=s.explorationGuideText(presence);
   require(guide.find(districtShopPrompt(shop))!=std::string::npos,where+"the guide offers the order");
   const unsigned before=s.districtShopsTastedMask;
   press(s,presence);
   require((s.districtShopsTastedMask&(1u<<si))!=0 && (before&(1u<<si))==0,where+"Confirm orders the bowl");
   if(k>0) overlapped++;
  }
 }
 require(overlapped>=12,"the door-and-speaker overlaps were exercised ("+std::to_string(overlapped)+")");
 // Prompt and press agree across every open door: on a grid over each
 // door's reach, the guide offers the bowl exactly where Confirm orders
 // it. Where a landmark (Bancroft Tower by The Gilded Ladle) or a
 // monologue speaker (Marty Vale by the Dead City stand) takes the
 // press, the guide no longer promises the bowl.
 int offered=0,withheld=0;
 for(std::size_t si=0;si<kDistrictRamenShops.size();si++) {
  const auto& shop=kDistrictRamenShops[si];
  for(float dx=-2.f;dx<=2.f;dx+=0.5f) for(float dz=-2.f;dz<=2.f;dz+=0.5f) {
   if(dx*dx+dz*dz>3.9f) continue;
   const float px=shop.x+dx,pz=shop.z+dz;
   HEAP_SESSION(s);
   exploreIn(s,shop.area,presence); defeatAll(s);
   s.stuggle.present=false;
   s.world.walkers[0].x=px; s.world.walkers[0].z=pz;
   s.step(idle(),presence); s.step(idle(),presence);
   s.world.walkers[0].x=px; s.world.walkers[0].z=pz;
   if(s.world.nearGate(0) || s.bossChallengeAt(0)!=BossId::Count) continue;
   const bool promised=s.explorationGuideText(presence).find(districtShopPrompt(shop))!=std::string::npos;
   require(promised==s.shopOrderWinsForPlayer(0),std::string(shop.shopName)+": the guide offers the bowl exactly where the predicate says the press orders");
   const unsigned before=s.districtShopsTastedMask;
   press(s,presence);
   const bool ordered=(s.districtShopsTastedMask&(1u<<si))!=0 && (before&(1u<<si))==0;
   require(promised==ordered,std::string(shop.shopName)+": at ("+std::to_string(px)+","+std::to_string(pz)+") the guide "+(promised?"offers":"withholds")+" the bowl and Confirm "+(ordered?"orders":"does something else"));
   (promised?offered:withheld)++;
  }
 }
 require(offered>500 && withheld>10,"the sweep covers doors where the bowl is offered and spots where another branch takes the press");
 // A monologue speaker and a walk-up speaker 3 apart (Anselm Crowe and
 // Irene in the Canal, Brother Amos Tally and Otis in Kelley Square):
 // between them the press starts the monologue, so the walk-up prompt
 // no longer names the walk-up speaker there.
 int monologueSpots=0;
 {
  struct Pair { AreaId area; float mx,mz; const char* walkup; const char* monologue; };
  const Pair pairs[]={{kCrazyNpcArea,kCrazyNpcX,kCrazyNpcZ,"Irene","Professor Anselm Crowe"},{kEggPreacherArea,kEggPreacherX,kEggPreacherZ,"Otis","Brother Amos Tally"}};
  for(const auto& pr:pairs) {
   int sp=-1;
   for(int k=0;k<kWalkupSpeakerCount;k++) if(kWalkupSpots[static_cast<std::size_t>(k)].area==pr.area && std::string(walkupName(k))==pr.walkup) sp=k;
   require(sp>=0,std::string(pr.walkup)+" is a walk-up speaker in the monologue's area");
   const auto& spot=kWalkupSpots[static_cast<std::size_t>(sp)];
   const float px=(spot.x+pr.mx)*0.5f,pz=(spot.z+pr.mz)*0.5f;
   HEAP_SESSION(s);
   exploreIn(s,pr.area,presence); s.progress.openingVictory=true;
   s.stuggle.present=false;
   s.world.walkers[0].x=px; s.world.walkers[0].z=pz;
   s.step(idle(),presence); s.step(idle(),presence);
   s.world.walkers[0].x=px; s.world.walkers[0].z=pz;
   if(s.world.nearGate(0)) continue;
   require(s.monologueClaimsPress(0),std::string(pr.monologue)+" is in reach between the two");
   require(!s.walkupWinsForPlayer(0),std::string(pr.walkup)+" does not win the press beside "+pr.monologue);
   require(s.walkupPromptLines(presence).find(pr.walkup)==std::string::npos,"no prompt to talk to "+std::string(pr.walkup)+" beside "+pr.monologue);
   const auto guide=s.explorationGuideText(presence);
   require(guide.find(std::string("talk to ")+pr.monologue)!=std::string::npos,"the guide offers "+std::string(pr.monologue));
   press(s,presence);
   require(s.ambientText.rfind(std::string(pr.walkup)+": ",0)!=0,"Confirm there does not talk to "+std::string(pr.walkup));
   monologueSpots++;
  }
 }
 require(monologueSpots==2,"both monologue overlaps were exercised");
 // Every speaker is still reachable from their own spot.
 for(int sp=0;sp<kWalkupSpeakerCount;sp++) {
  const auto& spot=kWalkupSpots[static_cast<std::size_t>(sp)];
  bool nearDoor=false;
  for(const auto& shop:kDistrictRamenShops) if(shop.area==spot.area && d2(spot.x,spot.z,shop.x,shop.z)<=16.f) nearDoor=true;
  if(!nearDoor) continue;
  HEAP_SESSION(s);
  exploreIn(s,spot.area,presence); defeatAll(s);
  s.stuggle.present=false;
  s.world.walkers[0].x=spot.x; s.world.walkers[0].z=spot.z;
  s.step(idle(),presence); s.step(idle(),presence);
  s.world.walkers[0].x=spot.x; s.world.walkers[0].z=spot.z;
  const std::string name=walkupName(sp);
  require(!s.atOpenShopDoor(0),name+" stands outside every door's reach");
  if(s.walkupBranchIndex(0)!=sp || !s.walkupWinsForPlayer(0)) continue; // another branch claims this spot already, unchanged by this fix
  press(s,presence);
  require(s.ambientText.find(name+": ")!=std::string::npos,name+" still talks from their own spot");
  reached++;
 }
 require(reached>=10,"the speakers by doors stay reachable ("+std::to_string(reached)+")");
 // The Stuggle Brother starts on The Peanut's door: the order wins there.
 for(std::size_t si=0;si<kDistrictRamenShops.size();si++) {
  const auto& shop=kDistrictRamenShops[si];
  if(shop.area!=AreaId::KelleySquare || std::string(shop.shopName)!="The Peanut") continue;
  HEAP_SESSION(s);
  exploreIn(s,AreaId::KelleySquare,presence); defeatAll(s);
  s.world.walkers[0].x=shop.x; s.world.walkers[0].z=shop.z;
  s.step(idle(),presence); s.step(idle(),presence);
  s.world.walkers[0].x=shop.x; s.world.walkers[0].z=shop.z;
  s.stuggle.present=true; s.stuggle.x=shop.x; s.stuggle.z=shop.z;
  require(s.stuggle.nearestPlayerDistance(s.world.walkers,presence)<=2.f,"the Stuggle Brother stands at The Peanut's door");
  const unsigned before=s.districtShopsTastedMask;
  press(s,presence);
  require((s.districtShopsTastedMask&(1u<<si))!=0 && (before&(1u<<si))==0,"Confirm at The Peanut orders, not Stuggle talk");
  // With the door still closed (its boss standing), he talks there as before.
  HEAP_SESSION(t);
  exploreIn(t,AreaId::KelleySquare,presence); defeatAll(t);
  t.bossProgress.bosses[static_cast<std::size_t>(shop.requiredBoss)].defeated=false;
  t.world.walkers[0].x=shop.x; t.world.walkers[0].z=shop.z;
  t.step(idle(),presence); t.step(idle(),presence);
  t.world.walkers[0].x=shop.x; t.world.walkers[0].z=shop.z;
  t.stuggle.present=true; t.stuggle.x=shop.x; t.stuggle.z=shop.z;
  require(!t.atOpenShopDoor(0),"The Peanut's door is closed while its boss stands");
  if(t.bossChallengeAt(0)==BossId::Count && t.talkCandidates(0).empty()) {
   press(t,presence);
   require(t.ambientText.find(t.stuggle.currentText())!=std::string::npos && !t.ambientText.empty(),"the Stuggle Brother still talks where no open door is");
   stuggleTalked=true;
  }
 }
 // First taste pays (applyRegionalShopFirstTaste: an ingredient for
 // every loadout, bonus tickets), but the door prompt promised only the
 // heal and the buff. In the campaign, the guide now states the first-
 // taste reward at an untasted door, and the press pays what it said.
 int tasteNotes=0;
 for(std::size_t si=0;si<kDistrictRamenShops.size();si++) {
  const auto& shop=kDistrictRamenShops[si];
  const auto& u=kRegionalShopUnlocks[si];
  HEAP_SESSION(s);
  exploreIn(s,shop.area,presence); defeatAll(s); s.completeGameMode=true;
  s.stuggle.present=false;
  s.world.walkers[0].x=shop.x; s.world.walkers[0].z=shop.z;
  s.step(idle(),presence); s.step(idle(),presence);
  s.world.walkers[0].x=shop.x; s.world.walkers[0].z=shop.z;
  if(s.world.nearGate(0) || s.bossChallengeAt(0)!=BossId::Count || !s.shopOrderWinsForPlayer(0)) continue;
  const int ing=ingredientIndex(u.ingredientId);
  require(ing>=0,std::string(shop.shopName)+": first-taste ingredient exists");
  s.loadouts[0].ownedIngredients&=~(1u<<static_cast<unsigned>(ing));
  const std::string note="First taste here: "+std::string(u.displayName)+" for the Bowl Builder and +"+std::to_string(u.bonusTickets)+" Noodle Tickets each.";
  const std::string guide=s.explorationGuideText(presence);
  require(guide.find(districtShopPrompt(shop))!=std::string::npos,std::string(shop.shopName)+": the guide offers the bowl");
  require(guide.find(note)!=std::string::npos,std::string(shop.shopName)+": the guide states the first-taste reward");
  const int ticketsBefore=s.meal.diners[0].tickets;
  press(s,presence);
  require((s.loadouts[0].ownedIngredients&(1u<<static_cast<unsigned>(ing)))!=0,std::string(shop.shopName)+": the press grants the named ingredient");
  require(s.meal.diners[0].tickets==std::min(kMaxTickets,ticketsBefore+u.bonusTickets),std::string(shop.shopName)+": the press pays the named tickets");
  require(s.ambientText.find("\nTaste all 18 district shops for the Master Chef Bowl, Double Soup and +5 Noodle Tickets: 17 shops to go.")!=std::string::npos,std::string(shop.shopName)+": a first taste names the all-shops goal");
  s.ambientText.clear(); s.ambientTextTicks=0;
  s.step(idle(),presence);
  s.world.walkers[0].x=shop.x; s.world.walkers[0].z=shop.z;
  require(s.explorationGuideText(presence).find("First taste here")==std::string::npos,std::string(shop.shopName)+": a tasted shop shows no first-taste line");
  tasteNotes++;
 }
 require(tasteNotes>=12,"first-taste lines checked at most doors ("+std::to_string(tasteNotes)+")");
 {
  // Owned already (a festival tasting can grant it): only the tickets are claimed.
  std::array<PlayerLoadout,12> lo{}; const int ing=ingredientIndex(kRegionalShopUnlocks[5].ingredientId);
  lo[0].ownedIngredients|=1u<<static_cast<unsigned>(ing);
  require(regionalShopFirstTasteNote(5,0u,1u,lo)=="First taste here: +2 Noodle Tickets each.","an owned ingredient is not claimed as a new unlock");
  require(regionalShopFirstTasteNote(5,1u<<5,1u,lo).empty(),"a tasted shop has no note");
  require(regionalShopFirstTasteNote(-1,0u,1u,lo).empty() && regionalShopFirstTasteNote(kDistrictShopCount,0u,1u,lo).empty(),"a corrupt shop index has no note");
 }
 {
  // The all-shops goal counts down, and the last stamp shows the reward instead.
  require(masterTasterGoalLine(0u)=="Taste all 18 district shops for the Master Chef Bowl, Double Soup and +5 Noodle Tickets: 18 shops to go.","the goal names all eighteen");
  require(masterTasterGoalLine((1u<<kDistrictShopCount)-1u-(1u<<4))=="Taste all 18 district shops for the Master Chef Bowl, Double Soup and +5 Noodle Tickets: 1 shop to go.","one shop left reads singular");
  require(masterTasterGoalLine((1u<<kDistrictShopCount)-1u).empty(),"no goal once every shop is tasted");
  const auto& shop=kDistrictRamenShops[1];
  HEAP_SESSION(s);
  exploreIn(s,shop.area,presence); defeatAll(s); s.completeGameMode=true;
  s.stuggle.present=false;
  s.districtShopsTastedMask=(1u<<kDistrictShopCount)-1u-(1u<<1);
  s.world.walkers[0].x=shop.x; s.world.walkers[0].z=shop.z;
  s.step(idle(),presence); s.step(idle(),presence);
  s.world.walkers[0].x=shop.x; s.world.walkers[0].z=shop.z;
  press(s,presence);
  require(s.ambientText.find("MASTER TASTER OF THE 508: Master Chef Bowl")!=std::string::npos,"the eighteenth taste pays the Master Chef Bowl");
  require(s.ambientText.find("Taste all 18")==std::string::npos,"the eighteenth taste shows no goal line");
 }
 {
  // Outside the campaign the first taste pays nothing extra, so nothing is promised.
  const auto& shop=kDistrictRamenShops[1];
  HEAP_SESSION(s);
  exploreIn(s,shop.area,presence); defeatAll(s); s.completeGameMode=false;
  s.stuggle.present=false;
  s.world.walkers[0].x=shop.x; s.world.walkers[0].z=shop.z;
  s.step(idle(),presence); s.step(idle(),presence);
  s.world.walkers[0].x=shop.x; s.world.walkers[0].z=shop.z;
  require(s.explorationGuideText(presence).find("First taste here")==std::string::npos,"no first-taste line outside the campaign");
 }
 std::cout<<"shop_door_confirm_tests: "<<checks<<" checks passed ("<<overlapped<<" overlap spots ordered, "<<reached<<" speakers reached, "<<offered<<" sweep spots offer the bowl, "<<withheld<<" withhold it, closed-door Stuggle talk "<<(stuggleTalked?"checked":"skipped: the boss trigger claims that spot")<<")\n";
}
