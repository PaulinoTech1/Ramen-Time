#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <iostream>
#include <cstdlib>
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"progression_integration assertion failed: "<<why<<'\n'; std::exit(1); } }
using namespace ramen;
std::array<Input,12> idle() { std::array<Input,12> in{}; in[0].connected=true; return in; }
CharacterLevel atLevel(int level) { CharacterLevel c; c.level=level; return c; }
int attrIndex(Attribute a) { return static_cast<int>(a); }
// Throw a fully charged egg from a fresh combat arena with the given build
// and return the thrown egg's damage. The charge is set directly (no
// 60-tick window for the boss to interrupt) and released in one step.
int chargedEggDamage(const CharacterLevel& level,const PlayerLoadout& loadout) {
 Arena a{true}; a.setPresence(1);
 a.build[0]=computePlayerBuild(level,loadout);
 a.players[0].chargeTicks=60; a.players[0].charging=true;
 std::array<Input,12> release{}; release[0].connected=true;
 a.step(release);
 for(const auto& e:a.eggs) if(e.active) return e.damage;
 return -1;
}
}
int main() {
 // --- The default Session is the level-1 baseline ---
 Session fresh;
 require(fresh.levels[0].level==1 && fresh.levels[0].xp==0,"a fresh Session starts at level 1");
 require(fresh.loadouts[0].bowl==bowlIndex("ordinary_ceramic") && fresh.loadouts[0].ingredients[0]==ingredientIndex("shoyu_tare") && fresh.loadouts[0].ingredients[1]==ingredientIndex("nori") && fresh.loadouts[0].techniques[0]==techniqueIndex("mise_en_place"),"a fresh Session has the starting loadout (Ordinary Ceramic, Shoyu Tare + Nori, Mise en Place)");
 fresh.applyBuilds();
 require(fresh.arena.build[0].maxHealth==100 && fresh.arena.build[0].eggDamagePercent==110,"the starting build is 100 max health and 110% egg damage (the starting Shoyu Tare)");
 // --- Session XP on victory, step-driven ---
 Session s; s.opening=MarketOpening::afterOrder();
 s.startHungryFight(1);
 require(s.arena.build[0].maxHealth==100 && s.arena.players[0].health==100,"a level-1 rematch starts at 100 HP with the baseline build");
 s.arena.targetHealth=0; s.arena.boss.phase=3; s.arena.poltriumphDefeated=true;
 s.step(idle(),1);
 require(s.progress.result==RunResult::Victory,"a step-driven victory is recorded");
 require(s.levels[0].level==2 && s.levels[0].xp==0 && s.levels[0].bossWins==1,"the first boss win grants 100 XP and levels player 0 to level 2");
 require(s.levels[1].level==1 && s.levels[1].bossWins==0,"a player who was not present does not level up");
 // The first win plays the domain show; dismiss it so the repeat fight can start.
 if(s.domainShowScene.active) {
  for(int t=0;t<600;t++) s.step(idle(),1);
  auto c=idle(); c[0].interact=true; s.step(c,1); s.step(idle(),1);
 }
 s.startHungryFight(1);
 s.arena.targetHealth=0; s.arena.boss.phase=3; s.arena.poltriumphDefeated=true;
 s.step(idle(),1);
 require(s.levels[0].level==2 && s.levels[0].xp==50 && s.levels[0].repeatWins==1,"a repeat win grants half XP (50)");
 s.step(idle(),1);
 require(s.levels[0].xp==50 && s.levels[0].bossWins==1 && s.levels[0].repeatWins==1,"XP is awarded exactly once per victory");
 // --- Build modifiers reach the arena: egg damage and walk speed ---
 Arena dmgArena{true}; dmgArena.setPresence(1); dmgArena.build[0].eggDamagePercent=200;
 std::array<Input,12> fire{}; fire[0].connected=true; fire[0].fire=true;
 dmgArena.step(fire);
 int eggDmg=-1; for(const auto& e:dmgArena.eggs) if(e.active) eggDmg=e.damage;
 require(eggDmg==20,"a 200% egg-damage build doubles a thrown egg's damage (10 -> 20)");
 Arena walkArena{true}; walkArena.setPresence(1); walkArena.build[0].walkPercent=200;
 std::array<Input,12> right{}; right[0].connected=true; right[0].x=1.f;
 const float x0=walkArena.players[0].x;
 walkArena.step(right);
 require(walkArena.players[0].x-x0>0.12f,"a 200% walk-speed build moves about twice as fast (baseline 4.0/60 = 0.067/tick)");
 // --- Max health scales the fight-start health ---
 Session h; h.opening=MarketOpening::afterOrder();
 h.levels[0]=atLevel(50); h.levels[0].attributes[attrIndex(Attribute::Vitality)]=20;
 h.startHungryFight(1);
 require(h.arena.build[0].maxHealth==180,"level-50 Vitality 20 gives 180 max health");
 require(h.arena.players[0].health==180,"the fight starts at full max health (Peckish tier gives 100)");
 // --- Boss balancing: a level-50 charged egg hits much harder than level 1 ---
 CharacterLevel one=atLevel(1);
 PlayerLoadout start=startingLoadout();
 CharacterLevel fifty=atLevel(50); fifty.attributes[attrIndex(Attribute::Strength)]=20;
 PlayerLoadout strong;
 grantBowl(strong,"imperial"); strong.bowl=bowlIndex("imperial");
 grantIngredient(strong,"shoyu_tare"); grantIngredient(strong,"kombu"); grantIngredient(strong,"double_soup"); grantIngredient(strong,"chashu");
 strong.ingredients[0]=ingredientIndex("shoyu_tare"); strong.ingredients[1]=ingredientIndex("kombu"); strong.ingredients[2]=ingredientIndex("double_soup"); strong.ingredients[3]=ingredientIndex("chashu");
 grantTechnique(strong,"tare_reduction"); grantTechnique(strong,"double_soup_tech"); grantTechnique(strong,"pressure_extraction");
 strong.techniques[0]=techniqueIndex("tare_reduction"); strong.techniques[1]=techniqueIndex("double_soup_tech"); strong.techniques[2]=techniqueIndex("pressure_extraction");
 require(validLoadout(fifty,strong),"the strong level-50 loadout is valid");
 const int d1=chargedEggDamage(one,start);
 const int d50=chargedEggDamage(fifty,strong);
 require(d1==33,"a level-1 fully charged egg deals 33 (110% egg damage from the starting Shoyu Tare)");
 require(d50==136,"a level-50 fully charged egg deals 136 (185% egg damage with Umami Concentration scaled at 200% synergy, Tare Reduction, Pressure Extraction)");
 require(d50>=2*d1,"the level-50 rematch is substantially easier: a charged egg deals at least twice the level-1 damage");
 // --- Four-player independence ---
 Session four; four.opening=MarketOpening::afterOrder();
 four.levels[0]=atLevel(1); four.levels[1]=atLevel(6); four.levels[2]=atLevel(11); four.levels[3]=atLevel(16);
 four.levels[1].attributes[attrIndex(Attribute::Vitality)]=5;
 four.levels[2].attributes[attrIndex(Attribute::Vitality)]=10;
 four.levels[3].attributes[attrIndex(Attribute::Vitality)]=15;
 four.applyBuilds();
 require(four.arena.build[0].maxHealth==100 && four.arena.build[1].maxHealth==120 && four.arena.build[2].maxHealth==140 && four.arena.build[3].maxHealth==160,"four players with different Vitality compute different max health");
 four.awardVictoryXp(1,false);
 require(four.levels[0].level==2 && four.levels[1].level==6 && four.levels[2].level==11 && four.levels[3].level==16,"XP with presence 1 levels only player 0");
 four.awardVictoryXp(15,true);
 require(four.levels[0].xp==50 && four.levels[1].xp==50 && four.levels[2].xp==50 && four.levels[3].xp==50,"a repeat win against the same boss grants half XP (50) to every present player, including players 1-3 who fight this boss for the first time: the repeat is a property of the boss fight, not the player");
 require(four.levels[1].bossWins==0 && four.levels[1].repeatWins==1,"a first-timer in a repeat fight banks a repeat win, not a first win");
 // --- Loadout save/load roundtrip, corruption, level gate ---
 Session l; l.opening=MarketOpening::afterOrder();
 l.levels[0]=atLevel(50);
 grantBowl(l.loadouts[0],"imperial"); grantIngredient(l.loadouts[0],"double_soup"); grantIngredient(l.loadouts[0],"kombu"); grantTechnique(l.loadouts[0],"ajitama_equilibrium");
 require(equipBowl(l.loadouts[0],bowlIndex("imperial")),"equip the Imperial bowl");
 require(equipIngredient(l.loadouts[0],ingredientIndex("double_soup"),0),"equip Double Soup");
 require(equipIngredient(l.loadouts[0],ingredientIndex("kombu"),1),"equip Kombu");
 require(equipTechnique(l.loadouts[0],techniqueIndex("ajitama_equilibrium"),0,l.levels[0]),"equip Ajitama Equilibrium at level 50");
 require(!equipTechnique(l.loadouts[0],techniqueIndex("ajitama_equilibrium"),1,atLevel(1)),"a level-50 technique cannot be equipped at level 1");
 const std::string savedLevels=saveLevels(l.levels);
 const std::string savedLoadouts=saveLoadouts(l.loadouts);
 Session restored; restored.opening=MarketOpening::afterOrder();
 require(restored.restoreLevels(savedLevels),"levels restore");
 require(restored.restoreLoadouts(savedLoadouts),"loadouts restore");
 require(restored.levels[0].level==50 && restored.loadouts[0].bowl==bowlIndex("imperial"),"roundtrip keeps the level and bowl");
 require(restored.loadouts[0].ingredients[0]==ingredientIndex("double_soup") && restored.loadouts[0].ingredients[1]==ingredientIndex("kombu"),"roundtrip keeps the ingredients");
 require(restored.loadouts[0].techniques[0]==techniqueIndex("ajitama_equilibrium"),"roundtrip keeps the technique");
 require(restored.arena.build[0].equilibrium,"the restored build has equilibrium");
 std::string corrupt=savedLoadouts; const auto nl=corrupt.find('\n'); corrupt[nl+1]=corrupt[nl+1]=='1'?'2':'1';
 Session sentinel; sentinel.opening=MarketOpening::afterOrder(); sentinel.levels[0]=atLevel(50);
 require(!sentinel.restoreLoadouts(corrupt),"a flipped loadout character is rejected");
 require(sentinel.loadouts[0].bowl==0,"a rejected loadout leaves the destination untouched");
 Session low; low.opening=MarketOpening::afterOrder(); low.levels[0]=atLevel(1);
 PlayerLoadout bad=startingLoadout(); grantTechnique(bad,"ajitama_equilibrium"); bad.techniques[0]=techniqueIndex("ajitama_equilibrium");
 std::array<PlayerLoadout,12> badParty{}; badParty[0]=bad;
 require(!low.restoreLoadouts(saveLoadouts(badParty)),"a level-50 technique on a level-1 player is rejected");
 // --- RTARENA v4 roundtrip, v3 migration, build re-apply after restore ---
 Session v; v.opening=MarketOpening::afterOrder();
 v.levels[0]=atLevel(50); v.levels[0].attributes[attrIndex(Attribute::Vitality)]=20;
 v.startHungryFight(1);
 require(v.arena.players[0].health==180,"v4: a leveled fight starts at 180 HP");
 const std::string v4=saveArenaState(v.arena);
 require(v4.rfind("RTARENA 7 ",0)==0,"the arena record is version 7");
 Arena v4restored; require(loadArenaState(v4,v4restored),"v4 roundtrip loads");
 require(v4restored.players[0].health==180,"v4 roundtrip keeps the 180 HP");
 Session v2; v2.opening=MarketOpening::afterOrder(); v2.levels[0]=atLevel(50); v2.levels[0].attributes[attrIndex(Attribute::Vitality)]=20;
 v2.arena=v4restored; v2.applyBuilds();
 require(v2.arena.build[0].maxHealth==180 && v2.arena.players[0].health==180,"re-applying the build after a restore restores the 180 max health");
 Arena legacy(true); StateWriter oldWriter; oldWriter.version=3; fields(oldWriter,legacy);
 const auto oldPayload=oldWriter.stream.str();
 Arena migrated; require(loadArenaState("RTARENA 3 "+std::to_string(stateHash(oldPayload))+"\n"+oldPayload,migrated),"a v3 record still loads");
 require(migrated.garlicMarkTicks==0 && migrated.burnTicks==0 && migrated.burnDamage==1,"v3 migration defaults the mark/burn fields");
 // --- Ricochet: an egg bounces once off a wall instead of deactivating ---
 Arena ric{true}; ric.setPresence(1); ric.build[0].ricochet=true;
 ric.eggs[0]={ric.projectileHalfWidth()-.1f,0.f,12.f,0.f,0.f,0,true,10}; ric.eggs[0].targetHeight=.65f; ric.eggs[0].travelTime=1.f;
 ric.step(idle());
 require(ric.eggs[0].active && ric.eggs[0].bounced && ric.eggs[0].vx<0,"a ricochet egg bounces off the wall and stays active with reversed velocity");
 Arena plain{true}; plain.setPresence(1);
 plain.eggs[0]={plain.projectileHalfWidth()-.1f,0.f,12.f,0.f,0.f,0,true,10}; plain.eggs[0].targetHeight=.65f; plain.eggs[0].travelTime=1.f;
 plain.step(idle());
 require(!plain.eggs[0].active,"without ricochet the same egg deactivates at the wall");
 // --- Garlic mark and chili burn at egg impact ---
 Arena mark{true}; mark.setPresence(1); mark.targetHealth=600; mark.phaseMaxHealth=600;
 mark.build[0].garlicMark=true; mark.build[0].chiliBurn=true; mark.build[0].smokedInferno=true;
 mark.eggs[0]={0.f,-2.f,0.f,0.f,0.f,0,true,10}; mark.eggs[0].targetHeight=.65f; mark.eggs[0].travelTime=1.f; mark.eggs[0].fullCharge=true;
 mark.step(idle());
 require(mark.targetHealth==590 && mark.garlicMarkTicks>0,"the first charged garlic-mark hit deals 10 and sets the mark (no +3 yet)");
 require(mark.burnTicks>0 && mark.burnDamage==2,"a chili-burn hit sets the burn, doubled by Smoked Inferno");
 const int afterFirst=mark.targetHealth;
 mark.eggs[0]={0.f,-2.f,0.f,0.f,0.f,0,true,10}; mark.eggs[0].targetHeight=.65f; mark.eggs[0].travelTime=1.f; mark.eggs[0].fullCharge=true;
 mark.step(idle());
 require(mark.targetHealth==afterFirst-13,"the second charged hit within 3s deals 10 + 3 garlic-mark bonus");
 const int afterSecond=mark.targetHealth;
 for(int t=0;t<30;t++) mark.step(idle());
 require(mark.targetHealth==afterSecond-2,"the burn deals 2 damage after 30 ticks");
 std::cout<<"progression_integration checks="<<checks<<" PASS\n";
 return 0;
}
