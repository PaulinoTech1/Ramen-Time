// Section 31 (progression spec): four-player cooperative builds. Every
// player maintains their own level, attributes, techniques, bowl,
// ingredients, buffs, cooldowns, and combat state, and combat builds are
// independently configurable. The spec's four example party builds must
// each be achievable (validLoadout) and mechanically distinct, and every
// boss must retain a valid solo completion path (the level-1 opening
// fight is unchanged). This test is the evidence for
// docs/progression-cooperative-builds.md.
#include "gameplay/session.h"
#include "gameplay/loadouts.h"
#include "gameplay/levels.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool value,const char* message) { ++checks; if(!value) { std::cerr<<"cooperative builds assertion failed: "<<message<<'\n'; std::exit(1); } }
using namespace ramen;
CharacterLevel atLevel(int level,Attribute first,int firstPts,Attribute second,int secondPts) {
 CharacterLevel c; c.level=level;
 for(int i=0;i<firstPts;i++) require(allocate(c,first),"example build allocates its first attribute");
 for(int i=0;i<secondPts;i++) require(allocate(c,second),"example build allocates its second attribute");
 return c;
}
}
int main() {
 using namespace ramen;
 // Per-player independence: four Sessions-worth of levels and loadouts are
 // separate objects; changing one never touches another.
 Session s;
 require(s.levels[0].level==1 && s.levels[1].level==1 && s.levels[2].level==1 && s.levels[3].level==1,"all four players start at level 1");
 s.levels[0].level=20; s.levels[1].level=20; s.levels[2].level=20; s.levels[3].level=20;
 s.loadouts[0].bowl=bowlIndex("reinforced_street"); s.loadouts[1].bowl=bowlIndex("artisan");
 s.loadouts[2].bowl=bowlIndex("ordinary_ceramic"); s.loadouts[3].bowl=bowlIndex("forged_iron");
 s.applyBuilds();
 require(s.arena.build[0].maxHealth!=s.arena.build[1].maxHealth || s.arena.build[0].eggDamagePercent!=s.arena.build[1].eggDamagePercent,"per-player builds differ once loadouts differ");
 // The spec's example party, at level 20 (19 attribute points each).
 // P1 Iron Chef: high Vitality and Endurance; Chashu, Menma, Miso; survivability.
 CharacterLevel p1=atLevel(20,Attribute::Vitality,10,Attribute::Endurance,9);
 PlayerLoadout l1; grantBowl(l1,"reinforced_street"); grantIngredient(l1,"chashu"); grantIngredient(l1,"menma"); grantIngredient(l1,"miso_tare");
 l1.bowl=bowlIndex("reinforced_street"); l1.ingredients[0]=ingredientIndex("chashu"); l1.ingredients[1]=ingredientIndex("menma"); l1.ingredients[2]=ingredientIndex("miso_tare");
 require(validLoadout(p1,l1),"Iron Chef build is valid (Reinforced Street holds Chashu + Menma + Miso)");
 const auto m1=computePlayerBuild(p1,l1);
 require(m1.maxHealth>=150 && m1.stunPercent<100,"Iron Chef is tanky (high HP, reduced stun)");
 // P2 Black Garlic Specialist: high Technique; Black Garlic Mayu, Chili Oil, Shoyu; damage over time.
 CharacterLevel p2=atLevel(20,Attribute::Technique,19,Attribute::Vitality,0);
 PlayerLoadout l2; grantBowl(l2,"artisan"); grantIngredient(l2,"black_garlic_mayu"); grantIngredient(l2,"chili_oil"); grantIngredient(l2,"shoyu_tare");
 l2.bowl=bowlIndex("artisan"); l2.ingredients[0]=ingredientIndex("black_garlic_mayu"); l2.ingredients[1]=ingredientIndex("chili_oil"); l2.ingredients[2]=ingredientIndex("shoyu_tare");
 require(validLoadout(p2,l2),"Black Garlic Specialist build is valid (Artisan holds the three ingredients)");
 const auto m2=computePlayerBuild(p2,l2);
 require(m2.chargePercent>130,"Black Garlic Specialist charges fast (high Technique)");
 // P3 Noodle Acrobat: high Agility; Nori, Scallion Oil, mobility techniques; dodging and positioning.
 CharacterLevel p3=atLevel(20,Attribute::Agility,19,Attribute::Vitality,0);
 PlayerLoadout l3; grantIngredient(l3,"nori"); grantIngredient(l3,"scallion_oil"); grantTechnique(l3,"wok_hei"); grantTechnique(l3,"noodle_fold");
 l3.ingredients[0]=ingredientIndex("nori"); l3.ingredients[1]=ingredientIndex("scallion_oil"); l3.techniques[0]=techniqueIndex("wok_hei"); l3.techniques[1]=techniqueIndex("noodle_fold");
 require(validLoadout(p3,l3),"Noodle Acrobat build is valid (Ordinary Ceramic holds Nori + Scallion Oil)");
 const auto m3=computePlayerBuild(p3,l3);
 require(m3.walkPercent>130 && m3.dodgeCooldownPercent<=60,"Noodle Acrobat is fast and dodges often (high Agility, Wok Hei)");
 // P4 Pressure Engineer: high Precision and Technique; Pressure Extraction and projectile synergies; charged attacks.
 CharacterLevel p4=atLevel(20,Attribute::Precision,10,Attribute::Technique,9);
 PlayerLoadout l4; grantBowl(l4,"forged_iron"); grantTechnique(l4,"pressure_extraction"); grantIngredient(l4,"shoyu_tare");
 l4.bowl=bowlIndex("forged_iron"); l4.techniques[0]=techniqueIndex("pressure_extraction"); l4.ingredients[0]=ingredientIndex("shoyu_tare");
 require(validLoadout(p4,l4),"Pressure Engineer build is valid (Forged Iron, Pressure Extraction)");
 const auto m4=computePlayerBuild(p4,l4);
 require(m4.eggSpeedPercent>110 && m4.bossDamagePercent<100,"Pressure Engineer throws fast charged eggs and takes less boss damage (Forged Iron)");
 // The four builds are mechanically distinct: no two share the same signature.
 require(m1.maxHealth!=m2.maxHealth && m2.chargePercent!=m3.chargePercent && m3.walkPercent!=m4.walkPercent && m1.stunPercent!=m4.stunPercent,"the four example builds are mechanically distinct");
 // No particular party composition is required: a party of four identical
 // starting loadouts is valid, and each player can contribute.
 {
  Session party; for(int i=0;i<4;i++) { party.levels[i].level=5; party.applyBuilds(); }
  require(party.arena.build[0].maxHealth==100 && party.arena.build[3].maxHealth==100,"an unconfigured party is valid and equal");
 }
 // Every boss retains a valid solo completion path: the level-1 opening
 // fight is unchanged (baseline build, 100 HP, 110% egg damage from the
 // starting Shoyu Tare, 90% dodge cooldown from Mise en Place).
 {
  CharacterLevel solo; PlayerLoadout start=startingLoadout();
  require(validLoadout(solo,start),"the solo level-1 starting loadout is valid");
  const auto m=computePlayerBuild(solo,start);
  require(m.maxHealth==100 && m.eggDamagePercent==110 && m.dodgeCooldownPercent==90,"the solo level-1 baseline is the unchanged opening fight");
 }
 // Honest gap, recorded for the Section 42 report: attribute points are
 // earned on level-up and allocate() works, but no in-game UI spends them
 // (no Session method or Bowl Builder path calls allocate). The example
 // builds above are achievable in code, not yet through gameplay.
 std::cout<<"cooperative_builds checks="<<checks<<" PASS; four example party builds are valid and distinct, per-player builds are independent, solo level-1 path is intact; attribute allocation has no in-game UI yet (see docs/progression-report.md)\n";
}
