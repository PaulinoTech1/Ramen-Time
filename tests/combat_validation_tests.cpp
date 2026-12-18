// Combat validation tests: dedicated arena integration tests for the
// modifiers the progression report identified as verified only by pure
// calculation and code review. Defense, stun, charged damage, charge
// shield, garlic mark, chili burn, and synergy combinations are all
// exercised through the real arena step, not just computeBuild.
#include <iostream>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int failures=0;
static void require(bool ok,const std::string& msg) { if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static CharacterLevel atLevel(int level) { CharacterLevel c; c.level=level; return c; }
static PlayerLoadout withIngs(std::vector<std::string> ids) {
 PlayerLoadout l=startingLoadout();
 for(const auto& id:ids) grantIngredient(l,id.c_str());
 int slot=0;
 for(const auto& id:ids) { l.ingredients[static_cast<std::size_t>(slot++)]=ingredientIndex(id.c_str()); }
 return l;
}
static PlayerLoadout withTechs(std::vector<std::string> ids) {
 PlayerLoadout l=startingLoadout();
 for(const auto& id:ids) grantTechnique(l,id.c_str());
 int slot=0;
 for(const auto& id:ids) { l.techniques[static_cast<std::size_t>(slot++)]=techniqueIndex(id.c_str()); }
 return l;
}
// Set up a combat arena with P1 at (0,-2) in the Cluck danger zone, and
// force a Cluck hit. Returns the damage P1 took.
static int cluckHit(const BuildModifiers& build) {
 Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
 a.players[0].connected=true; a.players[0].present=true;
 a.players[0].x=0; a.players[0].z=-2; a.players[0].health=100;
 a.build[0]=build;
 a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Cluck;
 a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=true;
 std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
 a.step(in);
 return 100-a.players[0].health;
}
// Force a Scream hit (the stunning attack). Returns the stun ticks.
static int screamStun(const BuildModifiers& build) {
 Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
 a.players[0].connected=true; a.players[0].present=true;
 a.players[0].x=0; a.players[0].z=-2; a.players[0].health=100;
 a.build[0]=build;
 a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Scream;
 a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=true;
 std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
 a.step(in);
 return a.players[0].stunTicks;
}
// Throw a fully charged egg and return its damage field.
static int throwChargedEgg(const BuildModifiers& build) {
 Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
 a.players[0].connected=true; a.players[0].present=true;
 a.players[0].x=0; a.players[0].z=0; a.players[0].inventory=12;
 a.boss.x=0; a.boss.z=-2; a.boss.height=0;
 a.build[0]=build;
 std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
 in[0].charge=true; in[0].aimX=0; in[0].aimZ=-1;
 for(int t=0;t<70;t++) a.step(in);
 in[0].charge=false; in[0].fire=true; in[0].aimX=0; in[0].aimZ=-1;
 a.step(in);
 int dmg=0;
 for(const auto& e:a.eggs) if(e.active) dmg=e.damage;
 return dmg;
}
int main() {
 CharacterLevel lvl=atLevel(1);
 // --- Physical defense (Cluck base damage is 41) ---
 require(cluckHit(computePlayerBuild(lvl,startingLoadout()))==41,"baseline Cluck deals 41");
 require(cluckHit(computePlayerBuild(lvl,withIngs({"chashu"})))==36,"Chashu reduces Cluck to 36 (41 * 90%)");
 {
  PlayerLoadout forged=startingLoadout();
  grantBowl(forged,"forged_iron"); forged.bowl=bowlIndex("forged_iron");
  require(cluckHit(computePlayerBuild(lvl,forged))==36,"Forged Iron Bowl reduces Cluck to 36");
 }
 {
  // Chashu + Forged Iron + Chashu Braise: 100 - 10 - 10 - 15 = 65%.
  PlayerLoadout fort=startingLoadout();
  grantBowl(fort,"forged_iron"); fort.bowl=bowlIndex("forged_iron");
  grantIngredient(fort,"chashu"); fort.ingredients[0]=ingredientIndex("chashu");
  grantTechnique(fort,"chashu_braise"); fort.techniques[0]=techniqueIndex("chashu_braise");
  auto b=computePlayerBuild(lvl,fort);
  require(b.bossDamagePercent==65,"combined defense is 65%");
  require(cluckHit(b)==26,"combined defense reduces Cluck to 26 (41 * 65%)");
 }
 {
  // Defense floor: bossDamagePercent never goes below 30.
  CharacterLevel maxed=atLevel(50);
  PlayerLoadout fortress=startingLoadout();
  grantBowl(fortress,"forged_iron"); fortress.bowl=bowlIndex("forged_iron");
  grantIngredient(fortress,"chashu"); fortress.ingredients[0]=ingredientIndex("chashu");
  grantIngredient(fortress,"menma"); fortress.ingredients[1]=ingredientIndex("menma");
  grantIngredient(fortress,"miso_tare"); fortress.ingredients[2]=ingredientIndex("miso_tare");
  grantTechnique(fortress,"chashu_braise"); fortress.techniques[0]=techniqueIndex("chashu_braise");
  auto b=computePlayerBuild(maxed,fortress);
  require(b.bossDamagePercent>=30,"boss damage never goes below the 30% floor");
  require(cluckHit(b)==41*b.bossDamagePercent/100,"the floored defense applies in the arena");
 }
 // --- Stun resistance (Scream base stun is 45 ticks) ---
 require(screamStun(computePlayerBuild(lvl,startingLoadout()))==45,"baseline Scream stuns for 45 ticks");
 {
  CharacterLevel end=atLevel(1); end.attributes[4]=10; // Endurance 10
  require(screamStun(computePlayerBuild(end,startingLoadout()))==36,"Endurance 10 reduces the stun to 36 ticks (45 * 80%)");
 }
 require(screamStun(computePlayerBuild(lvl,withIngs({"miso_tare"})))==40,"Miso Tare reduces the stun to 40 ticks (45 * 90%)");
 {
  // Stun floor: stunPercent never goes below 50 (22 ticks).
  CharacterLevel maxed=atLevel(50); maxed.attributes[4]=20;
  PlayerLoadout fort=startingLoadout();
  grantIngredient(fort,"miso_tare"); fort.ingredients[0]=ingredientIndex("miso_tare");
  grantIngredient(fort,"sesame_oil"); fort.ingredients[1]=ingredientIndex("sesame_oil");
  grantIngredient(fort,"menma"); fort.ingredients[2]=ingredientIndex("menma");
  auto b=computePlayerBuild(maxed,fort);
  require(b.stunPercent==50,"stun never goes below the 50% floor");
  require(screamStun(b)==22,"the floored stun is 22 ticks (45 * 50%)");
 }
 // --- Charged egg damage (the starting loadout's Shoyu Tare gives +10%
 // egg damage, so a fully charged egg is 30 * 110% = 33, not 30) ---
 require(throwChargedEgg(computePlayerBuild(lvl,startingLoadout()))==33,"baseline fully charged egg deals 33 (30 * 110% Shoyu Tare)");
 {
  CharacterLevel str=atLevel(1); str.attributes[1]=10; // Strength 10
  require(throwChargedEgg(computePlayerBuild(str,startingLoadout()))==39,"Strength 10 raises the charged egg to 39 (30 * 130%)");
 }
 require(throwChargedEgg(computePlayerBuild(lvl,withTechs({"tare_reduction"})))==41,"Tare Reduction raises the charged egg to 41 (33 * 125%)");
 require(throwChargedEgg(computePlayerBuild(lvl,withTechs({"pressure_extraction"})))==66,"Pressure Extraction doubles the charged egg to 66 (33 * 2)");
 {
  // Dark Tare synergy (Shoyu Tare + Black Garlic Mayu): +15% charged.
  PlayerLoadout dark=startingLoadout();
  grantIngredient(dark,"black_garlic_mayu"); dark.ingredients[1]=ingredientIndex("black_garlic_mayu");
  require(throwChargedEgg(computePlayerBuild(lvl,dark))==37,"Dark Tare raises the charged egg to 37 (33 * 115%)");
 }
 // --- Charge shield (Broth Emulsification: -25% while charging) ---
 {
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  a.players[0].x=0; a.players[0].z=-2; a.players[0].health=100;
  a.build[0]=computePlayerBuild(lvl,withTechs({"broth_emulsification"}));
  a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Cluck;
  a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=true;
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  in[0].charge=true; // charging when the hit lands
  a.step(in);
  require(a.players[0].health==100-30,"the charge shield reduces Cluck to 30 while charging (41 * 75%)");
  // The shield ends when the charge ends: release, then take another hit.
  a.boss.hitMask=0; a.boss.timer=1; a.boss.elapsed=0;
  in[0].charge=false;
  a.step(in);
  require(a.players[0].health==100-30-41,"after the charge ends the next Cluck deals the full 41");
 }
 {
  // Without the technique, charging gives no shield.
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  a.players[0].x=0; a.players[0].z=-2; a.players[0].health=100;
  a.build[0]=computePlayerBuild(lvl,startingLoadout());
  a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Cluck;
  a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=true;
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  in[0].charge=true;
  a.step(in);
  require(a.players[0].health==100-41,"charging without Broth Emulsification gives no shield");
 }
 // --- Black Garlic Mayu: mark, follow-up bonus, expiry ---
 {
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  a.build[0]=computePlayerBuild(lvl,withIngs({"black_garlic_mayu"}));
  // This fixture tests mark expiry, independently of flight-height changes.
  a.boss.state=BossState::Recovery; a.boss.timer=1000; a.boss.height=0;
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  // First charged hit: 10 damage + sets the mark.
  a.eggs[0]={0.f,-2.f,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f; a.eggs[0].fullCharge=true;
  a.step(in);
  require(a.targetHealth==590 && a.garlicMarkTicks>0,"the first charged garlic hit deals 10 and sets the mark");
  // An uncharged egg does not refresh the mark.
  const int markAfterFirst=a.garlicMarkTicks;
  a.eggs[0]={0.f,-2.f,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f; a.eggs[0].fullCharge=false;
  a.step(in);
  require(a.garlicMarkTicks==markAfterFirst-1,"an uncharged egg does not refresh the mark (it only ticks down)");
  require(a.targetHealth==580,"an uncharged hit on a marked boss gets no +3 (the text says another fully charged hit)");
  require(std::string(ingredientById("black_garlic_mayu")->effect).find("another fully charged hit")!=std::string::npos,"Black Garlic Mayu says the follow-up must be fully charged");
  // Second charged hit while marked: 10 + 3 bonus.
  const int before=a.targetHealth;
  a.eggs[0]={0.f,-2.f,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f; a.eggs[0].fullCharge=true;
  a.step(in);
  require(a.targetHealth==before-13,"the second charged hit while marked deals 10 + 3");
  // The mark expires after 180 ticks: wait it out, then a charged hit is plain 10.
  for(int t=0;t<200;t++) a.step(in);
  require(a.garlicMarkTicks==0,"the garlic mark expires after 180 ticks");
  const int beforeExpired=a.targetHealth;
  a.eggs[0]={a.boss.x,a.boss.z,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f; a.eggs[0].fullCharge=true;
  a.step(in);
  require(a.targetHealth==beforeExpired-10,"after expiry a charged hit deals only 10 (no +3)");
 }
 // --- Chili Oil: burn starts, ticks every 30, expires after 180 ---
 {
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  a.build[0]=computePlayerBuild(lvl,withIngs({"chili_oil"}));
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  a.eggs[0]={0.f,-2.f,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f;
  a.step(in);
  require(a.targetHealth==590 && a.burnTicks>0,"the chili hit deals 10 and starts the burn");
  const int afterHit=a.targetHealth;
  // The impact step itself counts as burn tick 1, so 28 more steps reach
  // tick 29 (no damage yet) and the 29th reaches tick 30 (1 damage).
  for(int t=0;t<28;t++) a.step(in);
  require(a.targetHealth==afterHit,"no burn damage before 30 ticks");
  a.step(in);
  require(a.targetHealth==afterHit-1,"the burn deals 1 damage at 30 ticks");
  for(int t=0;t<150;t++) a.step(in);
  require(a.targetHealth==afterHit-6,"the burn deals 6 total damage over 180 ticks (1 per 30 ticks)");
  require(a.burnTicks==0,"the burn expires after 180 ticks");
  // The burn does not scale with frame rate: 60 ticks of stepping is 1 second
  // of game time regardless of how fast the host runs the loop.
  const int afterBurn=a.targetHealth;
  for(int t=0;t<60;t++) a.step(in);
  require(a.targetHealth==afterBurn,"no burn damage after expiry");
 }
 // --- Chili Oil: rapid hits keep the burn ticking (2026-12-18) ---
 // The throw cooldown is 12 ticks, so a player who keeps landing eggs hits
 // faster than the 30-tick burn rhythm. A re-hit used to reset burnTick to
 // 0, which starved the burn: no burn damage at all while hitting. Now a
 // re-hit refreshes the 3 s duration and keeps the rhythm.
 {
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  a.build[0]=computePlayerBuild(lvl,withIngs({"chili_oil"}));
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  int burnHits=0,eggHits=0;
  for(int t=0;t<120;t++) {
   if(t%12==0) { a.eggs[0]={a.boss.x,a.boss.z,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f; }
   const int before=a.targetHealth; const bool hitNow=(t%12==0);
   a.step(in);
   if(!hitNow && a.targetHealth==before-1) ++burnHits;
   if(hitNow && a.targetHealth<=before-10) ++eggHits;
  }
  require(a.burnTicks>0,"the burn is still active after two seconds of rapid hits");
  require(burnHits==4,"rapid hits every 12 ticks still let the burn tick 4 times in 2 s");
  require(eggHits>=5,"most of the rapid eggs land (the boss moves, so not all ten)");
  require(a.burnTick>=0 && a.burnTick<30,"burnTick stays in its checkpoint range");
 }
 // --- Chili Oil: a hit after the burn has expired starts a fresh rhythm ---
 {
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  a.build[0]=computePlayerBuild(lvl,withIngs({"chili_oil"}));
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  a.burnTicks=0; a.burnTick=17; // stale phase left from an earlier burn
  a.eggs[0]={0.f,-2.f,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f;
  a.step(in);
  const int afterHit=a.targetHealth;
  for(int t=0;t<28;t++) a.step(in);
  require(a.targetHealth==afterHit,"a fresh burn waits the full half second, not a stale remainder");
  a.step(in);
  require(a.targetHealth==afterHit-1,"a fresh burn's first tick lands at 30 ticks");
 }
 // --- Smoked Inferno: +1 per burn hit, +2 at the synergy cap (matches its text) ---
 {
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  PlayerLoadout inf=withIngs({"black_garlic_mayu","chili_oil"}); inf.bowl=1; inf.ownedBowls|=2u; // Reinforced Street Bowl: capacity 5 fits both 2-cost oils
  a.build[0]=computePlayerBuild(lvl,inf); a.build[0].synergyPercent=100;
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  a.eggs[0]={a.boss.x,a.boss.z,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f;
  a.step(in);
  require(a.build[0].smokedInferno && a.burnDamage==2,"Smoked Inferno burns for 2 at normal synergy strength");
  a.build[0].synergyPercent=200;
  a.eggs[0]={a.boss.x,a.boss.z,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f;
  a.step(in);
  require(a.burnDamage==3,"Smoked Inferno burns for 3 at the 200% synergy cap");
 }
 // --- Grand Emulsion: a fully charged egg gets +25%; arena.h applies it on every
 // charged throw from the build flag, with no one-shot "next egg" state ---
 {
  BuildModifiers plain=computePlayerBuild(lvl,startingLoadout());
  BuildModifiers grand=plain; grand.grandEmulsion=true;
  const int base=throwChargedEgg(plain), first=throwChargedEgg(grand);
  require(base>0 && first==base*(100+grand.synergyBonus(25))/100,"Grand Emulsion adds +25% to a fully charged egg");
  const auto* ge=synergyById("grand_emulsion");
  require(ge && std::string(ge->effect).find("every fully charged egg")!=std::string::npos && std::string(ge->effect).find("next")==std::string::npos,"Grand Emulsion's text says every fully charged egg");
 }
 // --- Player-facing text names seconds, not engine ticks ---
 {
  const auto* chili=ingredientById("chili_oil");
  require(chili && std::string(chili->effect).find("tick")==std::string::npos && std::string(chili->effect).find("half second")!=std::string::npos,"Chili Oil's effect reads in seconds");
  const auto* inferno=synergyById("smoked_inferno");
  require(inferno && std::string(inferno->effect).find("tick")==std::string::npos && std::string(inferno->effect).find("garlic")==std::string::npos && std::string(inferno->effect).find("2 at the synergy cap")!=std::string::npos,"Smoked Inferno promises only what it does");
 }
 // --- Synergy combinations: requirements, duplicates, removal, save/restore ---
 {
  // Requirements: Dark Tare needs both Shoyu Tare and Black Garlic Mayu.
  PlayerLoadout onlyShoyu=startingLoadout();
  auto b1=computePlayerBuild(lvl,onlyShoyu);
  require(!b1.darkTare,"Dark Tare is off with only Shoyu Tare");
  // Black Garlic Mayu goes in the free slot (replacing Nori), keeping
  // Shoyu Tare in slot 0 so the synergy can activate.
  PlayerLoadout both=startingLoadout();
  grantIngredient(both,"black_garlic_mayu"); both.ingredients[1]=ingredientIndex("black_garlic_mayu");
  auto b2=computePlayerBuild(lvl,both);
  require(b2.darkTare,"Dark Tare is on with both ingredients");
  // Duplicates do not activate a synergy twice (Reinforced Street bowl,
  // 3 slots: Shoyu Tare, Black Garlic Mayu, Black Garlic Mayu).
  PlayerLoadout dup=startingLoadout();
  grantBowl(dup,"reinforced_street"); dup.bowl=bowlIndex("reinforced_street");
  grantIngredient(dup,"black_garlic_mayu");
  dup.ingredients[0]=ingredientIndex("shoyu_tare");
  dup.ingredients[1]=ingredientIndex("black_garlic_mayu");
  dup.ingredients[2]=ingredientIndex("black_garlic_mayu");
  auto b3=computePlayerBuild(lvl,dup);
  require(b3.darkTare && b3.eggDamagePercent==b2.eggDamagePercent,"a duplicate ingredient does not double the synergy");
  // Removing the equipment deactivates the synergy.
  Session s;
  s.loadouts[0]=both; s.applyBuilds();
  require(s.arena.build[0].darkTare,"the synergy is active while equipped");
  s.loadouts[0]=startingLoadout(); s.applyBuilds();
  require(!s.arena.build[0].darkTare,"removing the ingredient deactivates the synergy");
  // Save/restore keeps the synergy state consistent.
  Session s2;
  s2.loadouts[0]=both; s2.applyBuilds();
  const std::string saved=saveLoadouts(s2.loadouts);
  Session s3;
  require(s3.restoreLoadouts(saved),"the loadout restores");
  require(s3.arena.build[0].darkTare,"the synergy is active after save/restore");
 }
 if(failures==0) std::cout<<"combat validation checks=0 PASS; defense, stun, charged damage, charge shield, garlic mark, chili burn, synergy combinations\n";
 else std::cout<<"combat validation checks FAILED: "<<failures<<" failures\n";
 return failures==0?0:1;
}
