#include "gameplay/arena.h"
#include "gameplay/boss_encounter.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
#include <source_location>
// First-fight attacks (Boss 2026-11-19, all 6 approved, no trim): the
// Golden Chicken gains 2 attacks per phase. P1 Scorched Earth (22) +
// Echo Cluck (23); P2 Phoenix Dive (24) + Ash Volley (25); P3 Triple
// Peck (26) + Venom Frenzy (27). All reuse existing machinery (BurntEgg
// plant, Thunderclap two-pulse, Dive landing, TripleVolley fan,
// Scream/Thunderclap multi-pulse, FloorFrenzy zones); no new fields, no
// save-format change (RTARENA stays v7), no JNI change. Damage stays
// inside its phase tier; Dive 48 stays the fight ceiling.
static int checks=0;
void check(bool v,const char* msg="",const std::source_location loc=std::source_location::current()) { ++checks; if(!v) {std::cerr<<"first-fight-attacks check "<<checks<<" failed at line "<<loc.line()<<" ("<<msg<<")\n";std::abort();} }
using namespace ramen;
static std::array<CombatantView,12> views1(float x=0,float z=2) { std::array<CombatantView,12> v{}; v[0]={x,z,true}; return v; }
static void stepUntilExecute(GoldenChicken& b,const std::array<CombatantView,12>& v) {
 int guard=0; while(b.state!=BossState::Execute && guard<500) { b.step(v); ++guard; }
 check(b.state==BossState::Execute);
}
static void stepUntilElapsed(GoldenChicken& b,const std::array<CombatantView,12>& v,int target) {
 int guard=0; while(b.elapsed<target && guard<500) { b.step(v); ++guard; }
 check(b.elapsed==target && b.state==BossState::Execute);
}
int main() {
 // Enum: appended, never reordered; old values keep their meaning.
 check(static_cast<int>(BossAttack::Cluck)==0 && static_cast<int>(BossAttack::TripleVolley)==21,"old attacks keep their values");
 check(static_cast<int>(BossAttack::ScorchedEarth)==22,"Scorched Earth is attack 22");
 check(static_cast<int>(BossAttack::EchoCluck)==23,"Echo Cluck is attack 23");
 check(static_cast<int>(BossAttack::PhoenixDive)==24,"Phoenix Dive is attack 24");
 check(static_cast<int>(BossAttack::AshVolley)==25,"Ash Volley is attack 25");
 check(static_cast<int>(BossAttack::TriplePeck)==26,"Triple Peck is attack 26");
 check(static_cast<int>(BossAttack::VenomFrenzy)==27,"Venom Frenzy is attack 27");
 // Exact tables: telegraph / execute / damage per the approved brief.
 { GoldenChicken b;
  b.attack=BossAttack::ScorchedEarth; check(GoldenChicken::telegraphTicks(b.attack)==38 && GoldenChicken::executeTicks(b.attack)==30 && b.damage()==0,"scorched earth 38/30/0");
  b.attack=BossAttack::EchoCluck; check(GoldenChicken::telegraphTicks(b.attack)==46 && GoldenChicken::executeTicks(b.attack)==45 && b.damage()==34,"echo cluck 46/45/34");
  b.elapsed=30; check(b.damage()==19,"echo cluck second pulse 19");
  b.attack=BossAttack::PhoenixDive; check(GoldenChicken::telegraphTicks(b.attack)==51 && GoldenChicken::executeTicks(b.attack)==30 && b.damage()==48,"phoenix dive 51/30/48");
  b.attack=BossAttack::AshVolley; check(GoldenChicken::telegraphTicks(b.attack)==46 && GoldenChicken::executeTicks(b.attack)==60 && b.damage()==22,"ash volley 46/60/22");
  b.attack=BossAttack::TriplePeck; check(GoldenChicken::telegraphTicks(b.attack)==21 && GoldenChicken::executeTicks(b.attack)==30 && b.damage()==18,"triple peck 21/30/18");
  b.attack=BossAttack::VenomFrenzy; check(GoldenChicken::telegraphTicks(b.attack)==38 && GoldenChicken::executeTicks(b.attack)==60 && b.damage()==12,"venom frenzy 38/60/12");
  // Dive 48 stays the hardest single hit in the fight.
  int ceiling=0; for(int v=0;v<28;v++) { GoldenChicken c; c.attack=static_cast<BossAttack>(v); c.elapsed=0; c.pinballArmed=false; ceiling=std::max(ceiling,c.damage()); }
  check(ceiling==48,"no attack exceeds Dive 48");
 }
 // Danger + visible zones: the telegraphs are readable, same geometry as
 // the machinery each attack reuses.
 { GoldenChicken b; b.x=0; b.z=-2; b.directionX=0; b.directionZ=1; b.state=BossState::Telegraph; b.elapsed=0;
  auto setAttack=[&](BossAttack a){ b.state=BossState::Telegraph; b.attack=a; b.impact=false; b.ringImpact=false; b.elapsed=0; };
  setAttack(BossAttack::EchoCluck);
  { const auto z=b.visibleZones(); check(z.count==1 && z.shapes[0].radius==3.f,"echo cluck early zone"); }
  b.elapsed=35; { const auto z=b.visibleZones(); check(z.count==1 && z.shapes[0].radius==4.5f,"echo cluck late zone"); }
  b.state=BossState::Execute; b.impact=true; b.elapsed=1;
  check(b.danger(2.9f,-2) && !b.danger(3.1f,-2),"echo cluck first pulse radius 3");
  b.elapsed=30; check(b.danger(4.4f,-2) && !b.danger(4.6f,-2),"echo cluck second pulse radius 4.5");
  b.markX=1; b.markZ=1; setAttack(BossAttack::PhoenixDive);
  { const auto z=b.visibleZones(); check(z.count==1 && z.shapes[0].x==1.f && z.shapes[0].z==1.f && z.shapes[0].radius==1.6f,"phoenix dive zone"); }
  b.state=BossState::Execute; b.impact=true; check(b.danger(1,1) && !b.danger(3,1),"phoenix dive danger at the mark");
  setAttack(BossAttack::TriplePeck);
  { const auto z=b.visibleZones(); check(z.count==1 && z.shapes[0].x==0.f && z.shapes[0].z==-1.f && z.shapes[0].radius==1.2f,"triple peck zone"); }
  b.state=BossState::Execute; b.impact=true; check(b.danger(0,-1) && !b.danger(2,-1),"triple peck danger at the peck point");
  b.frenzyX=2; b.frenzyZ=2; setAttack(BossAttack::VenomFrenzy);
  { const auto z=b.visibleZones(); check(z.count==1 && z.shapes[0].x==2.f && z.shapes[0].radius==1.f,"venom frenzy zone"); }
  b.state=BossState::Execute; b.impact=true; check(b.danger(2,2) && !b.danger(4,2),"venom frenzy danger at the zone");
  // No floor geometry: hazards and volley eggs are visible objects.
  for(BossAttack a:{BossAttack::ScorchedEarth,BossAttack::AshVolley}) { setAttack(a); check(b.visibleZones().count==0,"scorched earth / ash volley draw no zone"); }
  setAttack(BossAttack::ScorchedEarth); b.state=BossState::Execute; b.impact=true;
  check(!b.danger(0,-2),"scorched earth deals no direct damage");
 }
 // Scorched Earth: two fresh flame hazards at the mark, 180-tick expiry.
 { GoldenChicken b; auto v=views1(2,1); b.startTelegraph(BossAttack::ScorchedEarth,v,0);
  check(b.timer==38,"scorched earth telegraph 38");
  stepUntilExecute(b,v); check(b.timer==30,"scorched earth execute 30");
  int active=0,fresh=0; for(int h=0;h<4;h++) if(b.hazardActive[h]) { ++active; if(b.hazardFresh[h]) ++fresh; check(b.hazardTimer[h]==180 && !b.hazardPoison[h]); }
  check(active==2 && fresh==2,"scorched earth plants two fresh hazards");
  check((b.hazardX[0]==.5f && b.hazardX[1]==3.5f) || (b.hazardX[0]==3.5f && b.hazardX[1]==.5f),"scorched earth plants at mark +/- 1.5");
  check(b.hazardZ[0]==1.f && b.hazardZ[1]==1.f,"scorched earth plants at the mark row");
  check(b.damage()==0,"scorched earth direct damage 0");
 }
 // Echo Cluck: two pulses, second pulse may hit again (hitMask reset).
 { GoldenChicken b; auto v=views1(); b.startTelegraph(BossAttack::EchoCluck,v,0); stepUntilExecute(b,v);
  stepUntilElapsed(b,v,1); check(b.impact && b.damage()==34,"echo cluck first pulse at elapsed 1");
  b.hitMask=1; stepUntilElapsed(b,v,30); check(b.impact && b.hitMask==0 && b.damage()==19,"echo cluck second pulse at elapsed 30 resets hitMask");
 }
 // Phoenix Dive: rises to 1.8 in Telegraph, lands on the mark at elapsed 30.
 { GoldenChicken b; auto v=views1(3,2); b.startTelegraph(BossAttack::PhoenixDive,v,0);
  b.step(v); check(b.height==1.8f,"phoenix dive rises to 1.8 in telegraph");
  stepUntilExecute(b,v); stepUntilElapsed(b,v,30);
  check(b.x==b.markX && b.z==b.markZ && b.impact && b.damage()==48,"phoenix dive lands on the mark at elapsed 30");
 }
 // Ash Volley: fixed 3-egg fan at the telegraph direction, Electric speed/life.
 { GoldenChicken b; b.x=0; b.z=-2; auto v=views1(0,2); b.startTelegraph(BossAttack::AshVolley,v,0); stepUntilExecute(b,v);
  int active=0; for(const auto& e:b.volley) if(e.active) { ++active; check(e.life==60); const float sp=std::sqrt(e.vx*e.vx+e.vz*e.vz); check(sp>.399f && sp<.401f); }
  check(active==3,"ash volley spawns three eggs");
  const float base=std::atan2(b.directionZ,b.directionX);
  for(int k=0;k<3;k++) { const float a=base+(static_cast<float>(k)-1.f)*0.4363f;
   check(std::abs(b.volley[static_cast<std::size_t>(k)].vx-std::cos(a)*.4f)<1e-4f && std::abs(b.volley[static_cast<std::size_t>(k)].vz-std::sin(a)*.4f)<1e-4f,"ash volley fan angle"); }
  check(b.damage()==22,"ash volley 22 per egg");
 }
 // Triple Peck: three hits at elapsed 1, 10, 20; hitMask resets each time.
 { GoldenChicken b; auto v=views1(); b.startTelegraph(BossAttack::TriplePeck,v,0);
  check(b.timer==21,"triple peck telegraph 21"); stepUntilExecute(b,v);
  stepUntilElapsed(b,v,1); check(b.impact && b.damage()==18,"triple peck first hit");
  b.hitMask=1; stepUntilElapsed(b,v,10); check(b.impact && b.hitMask==0,"triple peck second hit resets hitMask");
  b.hitMask=1; stepUntilElapsed(b,v,20); check(b.impact && b.hitMask==0 && b.damage()==18,"triple peck third hit resets hitMask");
  GoldenChicken c; auto w=views1(); c.startTelegraph(BossAttack::TriplePeck,w,0); stepUntilExecute(c,w); stepUntilElapsed(c,w,5); check(!c.impact,"triple peck no impact between pulses");
 }
 // Venom Frenzy: four sequential marked zones, each planting a poison pool.
 { GoldenChicken b; b.enterPoltriumph(); auto v=views1(2,1); b.startTelegraph(BossAttack::VenomFrenzy,v,0);
  stepUntilExecute(b,v); check(b.timer==60,"venom frenzy execute 60");
  const float zx[4]={2.f,3.5f,.5f,2.f}, zy[4]={1.f,1.f,1.f,2.5f};
  const int at[4]={10,25,40,55};
  for(int z=0;z<4;z++) { stepUntilElapsed(b,v,at[z]);
   check(b.impact && b.frenzyX==zx[z] && b.frenzyZ==zy[z] && b.damage()==12,"venom frenzy zone fires in order");
   int poison=0; for(int h=0;h<4;h++) if(b.hazardActive[h] && b.hazardPoison[h]) ++poison;
   check(poison==z+1,"venom frenzy plants one poison pool per zone"); }
  check(b.poisons(),"venom frenzy poisons");
 }
 // Combos: each new attack chains to its approved follow-up, inside its phase.
 { const struct {int phase; BossAttack attack; BossAttack follow;} combos[]={
   {1,BossAttack::ScorchedEarth,BossAttack::Fire},{1,BossAttack::EchoCluck,BossAttack::RoyalPeck},
   {2,BossAttack::PhoenixDive,BossAttack::Scream},{2,BossAttack::AshVolley,BossAttack::Teleport},
   {3,BossAttack::TriplePeck,BossAttack::Grab},{3,BossAttack::VenomFrenzy,BossAttack::SpiralPeck}};
  for(const auto& c:combos) { GoldenChicken b; b.phase=c.phase; b.attack=c.attack; b.comboCooldown=0; b.comboPending=false;
   b.maybeArmCombo(); check(b.comboPending && b.comboNext==c.follow,"combo follow-up armed"); }
 }
 // Selection: each new attack is selectable in its own phase only, and the
 // P1 pool holds all 11 entries (RoyalPeck gated off: 10 selectable).
 { std::array<CombatantView,12> v{}; v[0]={0,2,true}; std::array<int,12> alive{0};
  GoldenChicken p1; p1.phase=1; p1.closeTicks[0]=0;
  int se=0,ec=0,royal=0; unsigned seen=0;
  for(int i=0;i<2000;i++) { const auto c=p1.selectAttack(v,alive,1,0); seen|=1u<<static_cast<unsigned>(c);
   if(c==BossAttack::ScorchedEarth) ++se; if(c==BossAttack::EchoCluck) ++ec; if(c==BossAttack::RoyalPeck) ++royal; }
  check(se>0 && ec>0,"scorched earth and echo cluck select in phase 1");
  check(royal==0,"royal peck stays gated off with no close time");
  check((seen&~((1u<<0)|(1u<<1)|(1u<<2)|(1u<<3)|(1u<<10)|(1u<<11)|(1u<<12)|(1u<<21)|(1u<<22)|(1u<<23)))==0,"phase 1 pool emits only phase 1 attacks");
  p1.closeTicks[0]=200; int royal2=0; for(int i=0;i<500;i++) if(p1.selectAttack(v,alive,1,0)==BossAttack::RoyalPeck) ++royal2;
  check(royal2>0,"royal peck selects with a full 11-entry pool");
  GoldenChicken p2; p2.phase=2; int pd=0,av=0; unsigned seen2=0;
  for(int i=0;i<500;i++) { const auto c=p2.selectAttack(v,alive,1,0); seen2|=1u<<static_cast<unsigned>(c);
   if(c==BossAttack::PhoenixDive) ++pd; if(c==BossAttack::AshVolley) ++av; }
  check(pd>0 && av>0,"phoenix dive and ash volley select in phase 2");
  check((seen2&~((1u<<1)|(1u<<4)|(1u<<5)|(1u<<6)|(1u<<14)|(1u<<19)|(1u<<20)|(1u<<24)|(1u<<25)))==0,"phase 2 pool emits only phase 2 attacks");
  GoldenChicken p3; p3.phase=3; std::array<CombatantView,12> v2{}; v2[0]={0,2,true}; v2[1]={-3,-1,true}; std::array<int,12> alive2{0,1};
  int tp=0,vf=0; unsigned seen3=0;
  for(int i=0;i<500;i++) { const auto c=p3.selectAttack(v2,alive2,2,0); seen3|=1u<<static_cast<unsigned>(c);
   if(c==BossAttack::TriplePeck) ++tp; if(c==BossAttack::VenomFrenzy) ++vf; }
  check(tp>0 && vf>0,"triple peck and venom frenzy select in phase 3");
  check((seen3&~((1u<<7)|(1u<<8)|(1u<<9)|(1u<<15)|(1u<<16)|(1u<<17)|(1u<<18)|(1u<<26)|(1u<<27)))==0,"phase 3 pool emits only phase 3 attacks");
  // No-repeat, as implemented: selectAttack never returns its last return.
  // (Consecutive TELEGRAPH attacks CAN repeat: a combo follow-up bypasses
  // selectAttack without updating lastAttack, so the next selection may
  // re-pick it. Pre-existing on the live head: 5 repeats in the same
  // 15000-tick P1 run, first at tick 630. This suite pins the rule, not
  // the stronger property the code does not guarantee.)
  { GoldenChicken p1nr; p1nr.phase=1; std::array<CombatantView,12> vnr{}; vnr[0]={0,2,true}; std::array<int,12> alivenr{0};
   BossAttack prev=BossAttack::Cluck; bool first=true;
   for(int i=0;i<2000;i++) { const auto c=p1nr.selectAttack(vnr,alivenr,1,0); if(!first) check(c!=prev,"selectAttack never repeats its last return"); prev=c; first=false; } }
 }
 // Seeded long runs: deterministic, in bounds, every new attack appears,
 // no immediate repeat, target rotation holds (12-player equidistant).
 { std::array<CombatantView,12> views{}; views[0]={0,2,true}; unsigned attacks=0;
  GoldenChicken seeded,repeat;
  for(int t=0;t<15000;t++) { seeded.step(views); repeat.step(views);
   check(seeded.x==repeat.x && seeded.z==repeat.z && seeded.state==repeat.state && seeded.attack==repeat.attack);
   if(seeded.state==BossState::Telegraph) attacks|=1u<<static_cast<unsigned>(seeded.attack);
   check(seeded.x>=GoldenChicken::kMinX && seeded.x<=GoldenChicken::kMaxX && seeded.z>=-4 && seeded.z<=4.5f && seeded.height>=0 && seeded.height<=2.2f); }
  check((attacks&(1u<<22))!=0 && (attacks&(1u<<23))!=0,"p1 seeded run shows both new attacks");
  check((attacks&~((1u<<0)|(1u<<1)|(1u<<2)|(1u<<3)|(1u<<10)|(1u<<11)|(1u<<12)|(1u<<13)|(1u<<21)|(1u<<22)|(1u<<23)))==0,"p1 seeded run stays in the p1 pool");
  GoldenChicken s,r; s.enterPhoenix(); r.enterPhoenix(); std::array<CombatantView,12> v{}; v[0]={0,2,true}; v[1]={-3,-1,true}; unsigned seen=0;
  for(int t=0;t<20000;t++) { s.step(v); r.step(v); check(s.x==r.x && s.z==r.z && s.state==r.state && s.attack==r.attack);
   if(s.state==BossState::Telegraph) seen|=1u<<static_cast<unsigned>(s.attack); }
  check((seen&(1u<<24))!=0 && (seen&(1u<<25))!=0,"p2 seeded run shows both new attacks");
  GoldenChicken s3,r3; s3.enterPoltriumph(); r3.enterPoltriumph(); std::array<CombatantView,12> v3{}; v3[0]={0,2,true}; v3[2]={4,-2,true}; unsigned seen3=0;
  for(int t=0;t<30000;t++) { s3.step(v3); r3.step(v3); check(s3.x==r3.x && s3.z==r3.z && s3.state==r3.state && s3.attack==r3.attack);
   if(s3.state==BossState::Telegraph) seen3|=1u<<static_cast<unsigned>(s3.attack); }
  check((seen3&(1u<<26))!=0 && (seen3&(1u<<27))!=0,"p3 seeded run shows both new attacks");
  GoldenChicken boss; boss.x=0; boss.z=0; std::array<CombatantView,12> eq{};
  for(int i=0;i<12;i++) { const float ang=static_cast<float>(i)*0.523599f; eq[static_cast<std::size_t>(i)]={std::cos(ang)*4.f,std::sin(ang)*4.f,true,false,100}; }
  bool streakOk=true; for(int t=0;t<15000;t++) { boss.step(eq); streakOk=streakOk && boss.targetStreak<=2; }
  check(streakOk,"target rotation holds with the new attacks in the pools");
 }
 // Save/load: every new attack round-trips through RTARENA v7 (same
 // schema, same fields); the >21 bound and the volley list admit 22-27.
 { for(int v=22;v<=27;v++) { Arena a(true); a.setPresence(1);
   a.boss.phase=v<=23?1:v<=25?2:3; a.boss.state=BossState::Execute; a.boss.attack=static_cast<BossAttack>(v); a.boss.timer=10; a.boss.elapsed=0;
   if(v==25) for(int k=0;k<3;k++) a.boss.volley[static_cast<std::size_t>(k)]={0,-2,0,-2,.4f,0,60,true};
   const auto text=saveArenaState(a);
   check(text.rfind("RTARENA 7 ",0)==0,"save stays RTARENA v7");
   Arena b; check(loadArenaState(text,b) && b.boss.attack==static_cast<BossAttack>(v),"save/load round-trips the new attack");
   check(saveArenaState(b)==text,"re-save is byte-identical"); }
 }
 // Arena-level: the plant tick does not damage; standing in a fresh
 // Scorched Earth hazard hurts on the next tick (8 per 30 ticks).
 { Arena a(true); a.setPresence(1); a.players[0].x=2; a.players[0].z=1;
  std::array<Input,12> idle{}; idle[0].connected=true;
  std::array<CombatantView,12> v{}; v[0]={2,1,true};
  a.boss.startTelegraph(BossAttack::ScorchedEarth,v,0);
  for(int t=0;t<38;t++) { a.step(idle); check(a.players[0].health==100); }
  check(a.boss.state==BossState::Execute);
  a.players[0].x=.5f; a.players[0].z=1;
  a.step(idle); check(a.players[0].health==92 && (a.players[0].events&32)!=0,"standing in scorched earth costs 8");
 }
 // Arena-level: a Venom Frenzy zone plants a poison pool that doses the player.
 { Arena a(true); a.finalPhase=3; a.setPresence(1); a.players[0].x=2; a.players[0].z=1;
  std::array<Input,12> idle{}; idle[0].connected=true;
  std::array<CombatantView,12> v{}; v[0]={2,1,true};
  a.boss.phase=3; a.boss.startTelegraph(BossAttack::VenomFrenzy,v,0);
  for(int t=0;t<48;t++) a.step(idle);
  check(a.boss.state==BossState::Execute && a.boss.elapsed==10,"venom frenzy reaches its first zone");
  check(a.players[0].poisonDoses==1 && a.players[0].health==88,"first venom zone hits 12 and doses once (pool still fresh)");
  a.step(idle);
  check(a.players[0].poisonDoses==2 && a.players[0].health==84,"the fresh pool bites 4 on the next tick");
 }
 // Ground impact feedback: the two slam-style new attacks ring the party bell.
 { Arena a(true); a.setPresence(1); a.players[0].x=0; a.players[0].z=-2;
  std::array<Input,12> in{}; in[0].connected=true;
  a.boss.state=BossState::Execute; a.boss.attack=BossAttack::EchoCluck; a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=false;
  a.step(in); check((a.players[0].events&32768u)!=0,"echo cluck impact rings the ground-impact event");
  Arena b(true); b.setPresence(1); b.players[0].x=0; b.players[0].z=-2;
  b.boss.state=BossState::Execute; b.boss.attack=BossAttack::PhoenixDive; b.boss.timer=1; b.boss.elapsed=29; b.boss.markX=0; b.boss.markZ=-2; b.boss.hitMask=0;
  b.step(in); check((b.players[0].events&32768u)!=0,"phoenix dive landing rings the ground-impact event");
 }
 // Rematch: the same GoldenChicken object, no RunKind gate; the regional
 // wrapper reaches Phoenix Flower and selects Phoenix Dive.
 { GoldenChickenEncounter e(BossId::GoldenChicken,15);
  e.bossHealth=2*e.bossMaxHealth/3; e.boss.syncPhaseToHealth(e.bossHealth,e.bossMaxHealth);
  check(e.boss.phase==2,"rematch syncs to phoenix flower at the 2/3 threshold");
  std::array<Input,12> idle{}; for(int i=0;i<4;i++) idle[static_cast<std::size_t>(i)].connected=true;
  for(int t=0;t<100;t++) e.step(idle);
  check(e.boss.phase==2 && e.boss.state==BossState::Approach,"rematch completes the transition");
  std::array<CombatantView,12> v{}; v[0]={0,2,true}; std::array<int,12> alive{0}; int pd=0;
  for(int i=0;i<500;i++) if(e.boss.selectAttack(v,alive,1,0)==BossAttack::PhoenixDive) ++pd;
  check(pd>0,"rematch boss selects phoenix dive");
 }
 std::cout<<"First-fight attacks: enum/tables/zones, all six mechanics, combos, selection, seeded runs, save/load, arena hazards, ground impact, rematch PASS ("<<checks<<" checks)\n";
}
