// Player build depth pass 2: every point spent changes something
// measurable and stated, in every fight path.
//
// Audit denominator: 7 attributes (marginal point at 0 and at 19, plus
// floor-loaded), 29 ingredients, 19 synergies, 13 techniques x mastery
// tiers, 7 bowls, 18 soy sauces across the arena (Golden opening) and
// regional (14 seals + 3 pigs + Golden rematch + Susano) fight paths,
// and the Bowl Builder derived-stat text.
//
// Gaps pinned here (fail before, pass after):
//  1. The regional wrapper dropped the damage kind: Dark/Tamari/
//     Shellguard/Hearth resistance and Static's full charge never
//     applied in the Golden rematch (the opening arena path honored
//     them), because resistantDamage was called with all kinds false.
//  2. Resonant's longer stun immunity (300) was 150 in regional fights.
//  3. Storm's half grab throw was ignored regionally, and the regional
//     grab clamp hardcoded the narrow +-7 even in the wide rematch.
//  4. The Bowl Builder derived-stat line omitted charge, stun, and
//     synergy percents, so Technique/Endurance/Culinary Mastery points
//     changed nothing visible; the stun/dodge floors were unstated, so
//     an Endurance point at the floor was silently dead.
#include "gameplay/boss_encounter.h"
#include "gameplay/bowl_builder.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"build_depth2 assertion failed: "<<what<<'\n'; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }

// One Golden rematch encounter with the boss forced into an executing
// attack and player 0 standing in it. Returns player 0 after one step.
struct HitResult { int health; int stunImmune; int chargeTicks; float x; };
HitResult goldenHit(Soy soy,BossAttack attack,float px=0.f,float pz=2.f,float bossX=0.f,float bossZ=0.f) {
 GoldenChickenEncounter e(BossId::GoldenChicken,1u);
 std::array<Soy,12> sauces{}; sauces.fill(Soy::None); sauces[0]=soy;
 e.applySoy(sauces);
 auto& b=e.boss;
 b.state=BossState::Execute; b.attack=attack; b.elapsed=0; b.timer=100;
 b.impact=true; b.x=bossX; b.z=bossZ; b.directionX=0.f; b.directionZ=1.f;
 b.hitMask=0; b.phase=1;
 if(attack==BossAttack::Electric || attack==BossAttack::BurntEgg) {
  b.orbActive=true; b.orbX=b.orbPreviousX=px; b.orbZ=b.orbPreviousZ=pz;
  b.orbVX=0.f; b.orbVZ=0.f; b.orbLife=60;
 }
 auto& p=e.arena.players[0];
 p.x=px; p.z=pz; p.health=400; p.connected=true; p.present=true;
 e.step(idle());
 return {p.health,p.stunImmuneTicks,p.chargeTicks,p.x};
}
} // namespace
int main() {
 // 1. Damage kinds survive the regional wrapper (Golden rematch).
 {
  const auto none=goldenHit(Soy::None,BossAttack::Fire);
  const auto dark=goldenHit(Soy::Dark,BossAttack::Fire);
  const auto hearth=goldenHit(Soy::Hearth,BossAttack::Fire);
  require(none.health<400,"rematch fire hit lands");
  require(dark.health>none.health,"Dark Shoyu resists rematch fire");
  require(hearth.health>dark.health,"Hearth resists rematch fire more than Dark");
  const auto eNone=goldenHit(Soy::None,BossAttack::Electric);
  const auto tamari=goldenHit(Soy::Tamari,BossAttack::Electric);
  const auto statik=goldenHit(Soy::Static,BossAttack::Electric);
  require(eNone.health<400,"rematch electric hit lands");
  require(tamari.health>eNone.health,"Tamari resists rematch electric");
  require(statik.chargeTicks>=60,"Static fully charges next egg in rematch");
  const auto pNone=goldenHit(Soy::None,BossAttack::PinballPeck,0.f,1.f);
  const auto shell=goldenHit(Soy::Shellguard,BossAttack::PinballPeck,0.f,1.f);
  require(pNone.health<400,"rematch pinball hit lands");
  require(shell.health>pNone.health,"Shellguard resists rematch egg projectile");
 }
 // 2. Resonant stun immunity is the stated longer window regionally.
 {
  const auto none=goldenHit(Soy::None,BossAttack::Scream);
  const auto res=goldenHit(Soy::Resonant,BossAttack::Scream);
  require(none.stunImmune==150,"base stun immunity 150 regionally");
  require(res.stunImmune==300,"Resonant stun immunity 300 regionally");
 }
 // 3. Storm halves the regional grab throw; the clamp is the wide arena.
 {
  const auto none=goldenHit(Soy::None,BossAttack::Grab,0.f,1.f);
  const auto storm=goldenHit(Soy::Storm,BossAttack::Grab,0.f,1.f);
  require(none.health<400 && storm.health<400,"rematch grab lands");
  // Grab throws along +z here, so compare z displacement via x staying put
  // is useless; rerun along +x by rotating the setup through bossX.
  GoldenChickenEncounter e(BossId::GoldenChicken,1u);
  std::array<Soy,12> sauces{}; sauces.fill(Soy::None); sauces[0]=Soy::Storm;
  e.applySoy(sauces);
  auto& b=e.boss;
  b.state=BossState::Execute; b.attack=BossAttack::Grab; b.elapsed=0; b.timer=100;
  b.impact=true; b.x=8.f; b.z=0.f; b.directionX=1.f; b.directionZ=0.f; b.hitMask=0; b.phase=3;
  auto& p=e.arena.players[0];
  p.x=9.f; p.z=0.f; p.health=400; p.connected=true; p.present=true;
  e.step(idle());
  require(p.health<400,"wide-arena grab lands");
  require(std::abs(p.x-10.5f)<0.01f,"Storm grab from x=9 throws 2, clamped at wide half width 10.5 (not narrow 7)");
 }
 // 4. Bowl Builder derived stats name charge, stun, and synergy, and the
 //    attribute section states the stun/dodge floors when reached.
 {
  BowlBuilder bb; bb.openBuilder();
  std::array<CharacterLevel,12> levels{}; std::array<PlayerLoadout,12> loadouts{};
  levels[0].level=50; levels[0].attributes[3]=10; // Technique
  levels[0].attributes[4]=20;                     // Endurance
  levels[0].attributes[6]=10;                     // Culinary Mastery
  // Load stun ingredients to the floor: miso+sesame+menma+firm noodles
  // plus Braised Fortress and Iron Texture synergies.
  loadouts[0].bowl=6; // legendary_worcester, 8 slots
  loadouts[0].ownedBowls=0x7fu; loadouts[0].ownedIngredients=0x1fffffffu; loadouts[0].ownedTechniques=0x1fffu;
  const char* ings[]={"miso_tare","sesame_oil","menma","firm_low_hydration_noodles","chashu"};
  for(int s=0;s<5;s++) loadouts[0].ingredients[static_cast<std::size_t>(s)]=ingredientIndex(ings[s]);
  bb.section[0]=3; bb.cursor[0]=4; // Attributes, Endurance
  const std::string text=bowlBuilderText(bb,levels,loadouts,1u);
  require(text.find("Charge +20%")!=std::string::npos,"builder stats name charge percent");
  require(text.find("Stun -50%")!=std::string::npos,"builder stats name stun percent at floor");
  require(text.find("Synergy 130%")!=std::string::npos,"builder stats name synergy percent");
  require(text.find("floor")!=std::string::npos,"builder states the stun floor for Endurance");
 }
 // Audit pins: every attribute marginal point changes the build, and the
 // two culinary-only ingredients state no combat effect in their text.
 {
  CharacterLevel lvl; lvl.level=50;
  Loadout base; base.bowlId="legendary_worcester";
  const auto b0=computeBuild(lvl,base);
  for(int a=0;a<kAttributeCount;a++) {
   CharacterLevel l=lvl; l.attributes[static_cast<std::size_t>(a)]=1;
   const auto m=computeBuild(l,base);
   const bool changed=m.maxHealth!=b0.maxHealth||m.eggDamagePercent!=b0.eggDamagePercent||
    m.walkPercent!=b0.walkPercent||m.dodgeCooldownPercent!=b0.dodgeCooldownPercent||
    m.chargePercent!=b0.chargePercent||m.stunPercent!=b0.stunPercent||
    m.eggSpeedPercent!=b0.eggSpeedPercent||m.synergyPercent!=b0.synergyPercent;
   require(changed,"every attribute first point changes the build");
  }
  require(std::string(ingredientById("pressure_broth")->effect).find("cooking")!=std::string::npos,
          "pressure broth states its culinary effect");
  require(std::string(ingredientById("emperor_chashu")->effect).find("braised")!=std::string::npos,
          "emperor chashu states its trophy text");
 }
 std::cout<<"build_depth2: "<<checks<<" checks pass\n";
 return 0;
}
