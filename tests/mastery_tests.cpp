// Technique mastery tests: five tiers (Apprentice to Master) earned by
// USING a technique, never by leveling. Mastery XP comes from validated
// arena events, is bounded (0-150), is gated by a 5-second per-technique
// cooldown, and persists in RTMASTERY 1. Mastery bonuses feed computeBuild
// and the arena; no mastery removes a cooldown, grants invulnerability, or
// creates an infinite loop.
#include <iostream>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int failures=0;
static void require(bool ok,const std::string& msg) { if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static CharacterLevel atLevel(int level) { CharacterLevel c; c.level=level; return c; }
static PlayerLoadout withTech(const char* id) { PlayerLoadout l=startingLoadout(); grantTechnique(l,id); l.techniques[0]=techniqueIndex(id); return l; }
int main() {
 // --- Tier thresholds and names ---
 require(masteryTier(0)==0 && masteryTier(9)==0,"Apprentice below 10 XP");
 require(masteryTier(10)==1 && masteryTier(29)==1,"Competent at 10-29 XP");
 require(masteryTier(30)==2 && masteryTier(69)==2,"Skilled at 30-69 XP");
 require(masteryTier(70)==3 && masteryTier(149)==3,"Expert at 70-149 XP");
 require(masteryTier(150)==4 && masteryTier(999)==4,"Master at 150+ XP");
 require(masteryTier(-5)==0,"negative XP clamps to Apprentice");
 require(std::string(masteryName(0))=="Apprentice" && std::string(masteryName(4))=="Master","tier names");
 // --- grantMasteryXp: clamping and tier-up reporting ---
 {
  TechniqueMastery m;
  require(!grantMasteryXp(m,kTechPressureExtraction,9),"9 XP does not tier up");
  require(masteryTier(m.xp[kTechPressureExtraction])==0,"9 XP is Apprentice");
  require(grantMasteryXp(m,kTechPressureExtraction,1),"the 10th XP tiers up to Competent");
  require(grantMasteryXp(m,kTechPressureExtraction,1000),"XP clamps at 150 (Master)");
  require(m.xp[kTechPressureExtraction]==150,"XP clamped to 150");
  require(!grantMasteryXp(m,kTechPressureExtraction,0),"zero XP is a no-op");
  require(!grantMasteryXp(m,-1,5) && !grantMasteryXp(m,13,5),"out-of-range technique index rejected");
  require(!grantMasteryXp(m,kTechPressureExtraction,-5),"negative XP rejected");
 }
 // --- Mastery bonuses feed computeBuild (Master vs Apprentice) ---
 {
  CharacterLevel lvl=atLevel(20);
  // Pressure Extraction: charge speed +5% per tier.
  auto p0=computePlayerBuild(lvl,withTech("pressure_extraction"),nullptr);
  TechniqueMastery master{}; master.xp[kTechPressureExtraction]=150;
  auto p1=computePlayerBuild(lvl,withTech("pressure_extraction"),&master);
  require(p1.chargePercent==p0.chargePercent+20,"Master Pressure Extraction charges 20% faster");
  // Tare Reduction: fully charged egg damage +5% per tier.
  TechniqueMastery tm{}; tm.xp[kTechTareReduction]=150;
  auto t1=computePlayerBuild(lvl,withTech("tare_reduction"),&tm);
  require(t1.masteryChargedDamage==20,"Master Tare Reduction adds +20% charged damage");
  // Broth Emulsification: charge shield 25% -> 45% at Master.
  TechniqueMastery bm{}; bm.xp[kTechBrothEmulsification]=150;
  auto b1=computePlayerBuild(lvl,withTech("broth_emulsification"),&bm);
  require(b1.chargeShieldPercent==45,"Master Broth Emulsification shield is 45%");
  // Chintan Clarification: egg speed +2% per tier.
  TechniqueMastery cm{}; cm.xp[kTechChintanClarification]=150;
  auto c1=computePlayerBuild(lvl,withTech("chintan_clarification"),&cm);
  require(c1.eggSpeedPercent==computePlayerBuild(lvl,withTech("chintan_clarification"),nullptr).eggSpeedPercent+8,"Master Chintan adds +8% egg speed");
  // Wok Hei: dodge speed +5% per tier.
  TechniqueMastery wm{}; wm.xp[kTechWokHei]=150;
  auto w1=computePlayerBuild(lvl,withTech("wok_hei"),&wm);
  require(w1.masteryDodgeSpeed==20,"Master Wok Hei adds +20% dodge speed");
  // Noodle Fold: ricochet damage +5% per tier.
  TechniqueMastery nm{}; nm.xp[kTechNoodleFold]=150;
  auto n1=computePlayerBuild(lvl,withTech("noodle_fold"),&nm);
  require(n1.masteryRicochetDamage==20,"Master Noodle Fold adds +20% ricochet damage");
  // Chashu Braise: boss damage -3% per tier.
  TechniqueMastery cb{}; cb.xp[kTechChashuBraise]=150;
  auto ch1=computePlayerBuild(lvl,withTech("chashu_braise"),&cb);
  require(ch1.bossDamagePercent==computePlayerBuild(lvl,withTech("chashu_braise"),nullptr).bossDamagePercent-12,"Master Chashu Braise cuts 12% more boss damage");
  // Blanch and Shock: poison immunity +60 ticks per tier.
  TechniqueMastery bl{}; bl.xp[kTechBlanchAndShock]=150;
  auto bl1=computePlayerBuild(lvl,withTech("blanch_and_shock"),&bl);
  require(bl1.masteryPoisonImmunity==240,"Master Blanch and Shock grants 240 ticks of poison immunity");
  // Double Soup: synergy +5% per tier.
  TechniqueMastery ds{}; ds.xp[kTechDoubleSoup]=150;
  auto d1=computePlayerBuild(lvl,withTech("double_soup_tech"),&ds);
  require(d1.synergyPercent==computePlayerBuild(lvl,withTech("double_soup_tech"),nullptr).synergyPercent+20,"Master Double Soup adds +20% synergy");
  // Kaedama: +1 egg at Skilled, +2 at Master.
  TechniqueMastery km{}; km.xp[kTechKaedama]=30;
  auto k1=computePlayerBuild(lvl,withTech("kaedama"),&km);
  require(k1.pickupBonus==2,"Skilled Kaedama picks up +2 eggs");
  km.xp[kTechKaedama]=150;
  auto k2=computePlayerBuild(lvl,withTech("kaedama"),&km);
  require(k2.pickupBonus==3,"Master Kaedama picks up +3 eggs");
  // Noodle Hydration: dodge cooldown -3% per tier.
  TechniqueMastery nh{}; nh.xp[kTechNoodleHydration]=150;
  auto nh1=computePlayerBuild(lvl,withTech("noodle_hydration"),&nh);
  require(nh1.dodgeCooldownPercent==computePlayerBuild(lvl,withTech("noodle_hydration"),nullptr).dodgeCooldownPercent-12,"Master Noodle Hydration cuts 12% more dodge cooldown");
  // Ajitama Equilibrium: synergy +5% per tier.
  TechniqueMastery aj{}; aj.xp[kTechAjitamaEquilibrium]=150;
  CharacterLevel fifty=atLevel(50);
  auto a1=computePlayerBuild(fifty,withTech("ajitama_equilibrium"),&aj);
  require(a1.synergyPercent==computePlayerBuild(fifty,withTech("ajitama_equilibrium"),nullptr).synergyPercent+20,"Master Ajitama Equilibrium adds +20% synergy");
  // Mise en Place: pickup cooldown -5% per tier.
  TechniqueMastery mp{}; mp.xp[kTechMiseEnPlace]=150;
  auto m1=computePlayerBuild(lvl,withTech("mise_en_place"),&mp);
  require(m1.masteryPickupCooldown==20,"Master Mise en Place cuts 20% more pickup cooldown");
  // No mastery record (nullptr) is the Apprentice baseline.
  auto base=computePlayerBuild(lvl,withTech("pressure_extraction"),nullptr);
  require(base.masteryChargedDamage==0 && base.chargePercent==100+2*atLevel(20).attributes[3],"nullptr mastery is the Apprentice baseline");
  // validBuild accepts the Master build.
  require(validBuild(p1) && validBuild(b1) && validBuild(k2),"Master builds are valid");
 }
 // --- RTMASTERY save/load: roundtrip, corrupt rejection, old-save default ---
 {
  std::array<TechniqueMastery,12> party{};
  party[0].xp[kTechPressureExtraction]=150; party[0].xp[kTechTareReduction]=10;
  party[1].xp[kTechWokHei]=30; party[3].xp[kTechNoodleFold]=70;
  const std::string saved=saveMastery(party);
  std::array<TechniqueMastery,12> restored{};
  require(loadMastery(saved,restored),"RTMASTERY roundtrip loads");
  require(restored[0].xp[kTechPressureExtraction]==150 && restored[0].xp[kTechTareReduction]==10,"P1 mastery survives the roundtrip");
  require(restored[1].xp[kTechWokHei]==30 && restored[3].xp[kTechNoodleFold]==70,"P2/P4 mastery survives the roundtrip");
  require(masteryTier(restored[0].xp[kTechPressureExtraction])==4 && masteryTier(restored[1].xp[kTechWokHei])==2,"tiers survive the roundtrip");
  std::string corrupt=saved; corrupt[corrupt.size()-1]='X';
  std::array<TechniqueMastery,12> bad{};
  require(!loadMastery(corrupt,bad),"corrupt RTMASTERY is rejected");
  require(bad[0].xp[kTechPressureExtraction]==0,"rejected load leaves the output untouched");
  require(!loadMastery("RTLEVEL 1\n",bad),"a record without RTMASTERY is rejected (caller keeps the Apprentice default)");
  std::string over=saved; over.replace(over.find("150"),3,"151");
  require(!loadMastery(over,bad),"XP above 150 is rejected");
 }
 // --- Arena mastery XP: validated hits, cooldown, misses earn nothing ---
 {
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  // Equip Pressure Extraction + Tare Reduction + Noodle Fold.
  CharacterLevel lvl=atLevel(20);
  PlayerLoadout l=startingLoadout();
  grantTechnique(l,"pressure_extraction"); l.techniques[0]=techniqueIndex("pressure_extraction");
  grantTechnique(l,"tare_reduction"); l.techniques[1]=techniqueIndex("tare_reduction");
  grantTechnique(l,"noodle_fold"); l.techniques[2]=techniqueIndex("noodle_fold");
  a.build[0]=computePlayerBuild(lvl,l,nullptr);
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  // A fully charged bounced egg on the boss: pressure + tare + fold.
  a.eggs[0]={0.f,-2.f,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f; a.eggs[0].fullCharge=true; a.eggs[0].bounced=true;
  a.step(in);
  require(a.targetHealth<600,"the charged egg hit the boss");
  require(a.masteryXp[0][kTechPressureExtraction]==1,"a charged hit trains Pressure Extraction");
  require(a.masteryXp[0][kTechTareReduction]==1,"a charged hit trains Tare Reduction");
  require(a.masteryXp[0][kTechNoodleFold]==1,"a bounced hit trains Noodle Fold");
  require(a.masteryXp[0][kTechChintanClarification]==0,"an unequipped technique earns nothing");
  // An immediate second hit is blocked by the 5-second cooldown.
  a.eggs[0]={a.boss.x,a.boss.z,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f; a.eggs[0].fullCharge=true;
  a.step(in);
  require(a.masteryXp[0][kTechPressureExtraction]==1,"the cooldown blocks a second grant within 5 seconds");
  // After the cooldown expires, a hit grants again (aim at the boss's current position).
  a.boss.state=BossState::Recovery;a.boss.timer=10000; // Isolate XP cooldown from the harder projectile attack pattern.
  for(int t=0;t<300;t++) a.step(in);
  require(a.players[0].health>0,"mastery cooldown fixture remains alive");
  a.eggs[0]={a.boss.x,a.boss.z,0.f,0.f,0.f,0,true,10}; a.eggs[0].targetHeight=.65f; a.eggs[0].travelTime=1.f; a.eggs[0].fullCharge=true;
  a.step(in);
  require(a.masteryXp[0][kTechPressureExtraction]==2,"a hit after the cooldown grants again");
  // A missed egg (no impact) earns nothing.
  Arena b{true}; b.setPresence(1); b.targetHealth=600; b.phaseMaxHealth=600;
  b.players[0].connected=true; b.players[0].present=true; b.build[0]=a.build[0];
  b.eggs[0]={7.f,4.f,0.f,0.f,0.f,0,true,10}; b.eggs[0].targetHeight=.65f; b.eggs[0].travelTime=1.f; b.eggs[0].fullCharge=true;
  b.step(in);
  require(b.masteryXp[0][kTechPressureExtraction]==0,"charging against empty space earns nothing");
 }
 // --- Session: drainMasteryXp moves arena grants into the Session ---
 {
  Session s;
  s.levels[0].level=20;
  PlayerLoadout l=startingLoadout();
  grantTechnique(l,"pressure_extraction"); l.techniques[0]=techniqueIndex("pressure_extraction");
  s.loadouts[0]=l; s.applyBuilds();
  s.arena.masteryXp[0][kTechPressureExtraction]=10;
  s.drainMasteryXp();
  require(s.mastery[0].xp[kTechPressureExtraction]==10,"drain moves arena XP into the Session");
  require(masteryTier(s.mastery[0].xp[kTechPressureExtraction])==1,"10 XP is Competent");
  require(s.arena.masteryXp[0][kTechPressureExtraction]==0,"drain empties the arena accumulator");
  require(s.arena.build[0].chargePercent==100+2*0+5,"a tier-up re-applies builds (charge +5% at Competent)");
 }
 // --- Multiplayer independence: P1 Master, P2 Apprentice ---
 {
  Session s;
  s.levels[0].level=20; s.levels[1].level=20;
  PlayerLoadout l=startingLoadout();
  grantTechnique(l,"pressure_extraction"); l.techniques[0]=techniqueIndex("pressure_extraction");
  s.loadouts[0]=l; s.loadouts[1]=l;
  s.mastery[0].xp[kTechPressureExtraction]=150;
  s.applyBuilds();
  require(s.arena.build[0].chargePercent==s.arena.build[1].chargePercent+20,"P1 Master charges 20% faster than P2 Apprentice");
  require(s.arena.build[1].chargePercent==100,"P2 Apprentice is the baseline");
 }
 // --- Session RTMASTERY restore: old save keeps Apprentice, new save loads ---
 {
  Session s;
  s.levels[0].level=20;
  PlayerLoadout l=startingLoadout();
  grantTechnique(l,"pressure_extraction"); l.techniques[0]=techniqueIndex("pressure_extraction");
  s.loadouts[0]=l;
  s.mastery[0].xp[kTechPressureExtraction]=150; s.applyBuilds();
  require(s.arena.build[0].chargePercent==120,"Master before restore");
  std::array<TechniqueMastery,12> party{};
  party[0].xp[kTechPressureExtraction]=10;
  require(s.restoreMastery(saveMastery(party)),"RTMASTERY restores");
  require(s.mastery[0].xp[kTechPressureExtraction]==10,"restored XP is 10");
  require(s.arena.build[0].chargePercent==105,"a tier change re-applies builds (Competent +5%)");
  require(!s.restoreMastery("RTMASTERY 1\n999 0 0 0 0 0 0 0 0 0 0 0 0\n"),"an out-of-range record is rejected");
  require(s.mastery[0].xp[kTechPressureExtraction]==10,"a rejected restore leaves mastery untouched");
 }
 if(failures==0) std::cout<<"mastery checks="<<0<<" PASS; five tiers, validated XP events, 5s anti-farm cooldown, RTMASTERY 1 persistence, per-player independence\n";
 else std::cout<<"mastery checks FAILED: "<<failures<<" failures\n";
 return failures==0?0:1;
}
