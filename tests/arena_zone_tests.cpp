#include "gameplay/boss_encounter.h"
#include <cstdlib>
#include <iostream>
#include <cmath>
#include <set>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"arena_zone assertion failed: "<<why<<"\n"; std::exit(1); } }

// Zone membership, replicating zone_shape.h semantics. The wedge test is
// epsilon-shrunk (a subset of the true safe sector) so float disagreement
// between the atan2 sector test in Tonkotsu danger() and this dot-product
// test can never produce a false violation.
bool inZone(const ZoneShape& s,float px,float pz) {
 switch(s.kind) {
  case ZoneKind::Circle: { const float dx=px-s.x,dz=pz-s.z; return dx*dx+dz*dz<=s.radius*s.radius; }
  case ZoneKind::BarX: return std::abs(px-s.x)<=s.radius;
  case ZoneKind::BarZ: return std::abs(pz-s.z)<=s.radius;
  case ZoneKind::Segment: {
   const float dx=s.x2-s.x,dz=s.z2-s.z,len2=dx*dx+dz*dz;
   if(len2<=0.0001f) { const float ddx=px-s.x,ddz=pz-s.z; return ddx*ddx+ddz*ddz<=s.radius*s.radius; }
   float t=((px-s.x)*dx+(pz-s.z)*dz)/len2; t=std::clamp(t,0.f,1.f);
   const float cx=s.x+dx*t,cz=s.z+dz*t,ddx=px-cx,ddz=pz-cz;
   return ddx*ddx+ddz*ddz<=s.radius*s.radius;
  }
  case ZoneKind::Cone: {
   const float dx=px-s.x,dz=pz-s.z,d2=dx*dx+dz*dz,dot=dx*s.x2+dz*s.z2;
   return d2<=s.radius*s.radius && dot>=0 && dot*dot>=s.param*d2;
  }
  case ZoneKind::Wedge: {
   const float dx=px-s.x,dz=pz-s.z,d2=dx*dx+dz*dz;
   if(d2<=0.25f+1e-4f) return false; // apex exclusion, epsilon-shrunk
   if(d2>s.radius*s.radius) return false;
   const float dot=dx*s.x2+dz*s.z2;
   return dot>=(s.param+1e-4f)*std::sqrt(d2);
  }
 }
 return false;
}

// The contract: danger(p) implies p is inside a danger zone and outside
// every safe zone. When a boss shows ONLY safe zones (an inverted attack:
// Chimney flue, Rail corridors), danger(p) implies p is outside every
// safe zone. Empty zones cover nothing: the caller requires count>0.
bool zonesCover(const VisibleZones& z,float px,float pz) {
 bool inDanger=false,inSafe=false,anyDanger=false;
 for(int i=0;i<z.count;i++) {
  const auto& s=z.shapes[static_cast<std::size_t>(i)];
  if(s.safe) { if(inZone(s,px,pz)) inSafe=true; }
  else { anyDanger=true; if(inZone(s,px,pz)) inDanger=true; }
 }
 if(inSafe) return false;
 return anyDanger?inDanger:true;
}

void sanityZones(const VisibleZones& z) {
 require(z.count>=0 && z.count<=12,"zone count in range");
 for(int i=0;i<z.count;i++) {
  const auto& s=z.shapes[static_cast<std::size_t>(i)];
  require(s.radius>0,"zone radius positive");
  require(std::isfinite(s.x) && std::isfinite(s.z) && std::isfinite(s.x2) && std::isfinite(s.z2),"zone coords finite");
  if(s.kind==ZoneKind::Cone || s.kind==ZoneKind::Wedge) require(s.param>0 && s.param<1,"cone/wedge param in (0,1)");
 }
}

std::array<CombatantView,12> soloPlayer() {
 std::array<CombatantView,12> players{};
 players[0]={0.f,3.f,true,false,100};
 return players;
}

template<typename Boss>
void gridCheck(const Boss& boss,const VisibleZones& z,const char* name) {
 for(float px=-7.f;px<=7.01f;px+=0.5f)
  for(float pz=-4.5f;pz<=5.01f;pz+=0.5f)
   if(boss.danger(px,pz)) require(z.count>0 && zonesCover(z,px,pz),name);
}

// Step-driven contract for the 15 three-attack regional bosses (all but
// Bellringer/Truffle, which keep bespoke drawing, and Susano/Golden,
// which have their own drivers below). Every impact tick must be covered
// by the zones shown at that tick, and every cycle that lands an impact
// must have shown a zone before the impact tick.
template<typename Boss>
void driveRegional(const char* name) {
 Boss boss;
 const auto players=soloPlayer();
 std::set<int> attacks;
 bool prevInCycle=false,sawZone=false,impactSeen=false;
 int cycles=0;
 for(int tick=0;tick<30000 && cycles<40;++tick) {
  boss.step(players);
  const bool inCycle=boss.state==BossState::Telegraph || boss.state==BossState::Execute;
  if(inCycle && !prevInCycle) { sawZone=false; impactSeen=false; }
  if(inCycle) {
   const auto z=boss.visibleZones();
   sanityZones(z);
   if(!impactSeen && z.count>0) sawZone=true;
   attacks.insert(static_cast<int>(boss.attack));
   if(boss.impact) {
    if(!impactSeen) { require(sawZone,name); impactSeen=true; }
    gridCheck(boss,z,name);
   }
  }
  if(prevInCycle && !inCycle) ++cycles;
  prevInCycle=inCycle;
 }
 require(cycles>=10,name);
 require(attacks.size()>=3,name);
}

// Susano: attack is a pointer, and the undamaged driver never leaves stage
// 1, so the driver pins the grid property over stage-1 attacks while the
// direct checks below pin both zone branches.
void driveSusano() {
 SusanoChicken boss;
 const auto players=soloPlayer();
 std::set<const AttackDef*> attacks;
 bool prevInCycle=false,sawZone=false,impactSeen=false;
 int cycles=0;
 for(int tick=0;tick<30000 && cycles<40;++tick) {
  boss.step(players);
  const bool inCycle=boss.state==BossState::Telegraph || boss.state==BossState::Execute;
  if(inCycle && !prevInCycle) { sawZone=false; impactSeen=false; }
  if(inCycle) {
   const auto z=boss.visibleZones();
   sanityZones(z);
   if(!impactSeen && z.count>0) sawZone=true;
   if(boss.attack!=nullptr) attacks.insert(boss.attack);
   if(boss.impact) {
    if(!impactSeen) { require(sawZone,"susano warning before impact"); impactSeen=true; }
    gridCheck(boss,z,"susano grid");
   }
  }
  if(prevInCycle && !inCycle) ++cycles;
  prevInCycle=inCycle;
 }
 require(cycles>=10,"susano cycles");
 require(attacks.size()>=4,"susano stage-1 attacks observed");
}

void susanoDirect() {
 const AttackDef* sweep=nullptr;
 const AttackDef* circ=nullptr;
 for(int st=1;st<=5;st++) {
  for(const auto* a:SusanoChicken::stageAttacks(st)) {
   if(a==nullptr) continue;
   if(SusanoChicken::isSweep(a)) sweep=a; else circ=a;
  }
 }
 require(sweep!=nullptr && circ!=nullptr,"susano has sweep and circle attacks");
 SusanoChicken b;
 b.attack=sweep; b.sweepAttack=true; b.sweepZ=1.f; b.state=BossState::Telegraph;
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].kind==ZoneKind::BarZ && z.shapes[0].z==1.f && z.shapes[0].radius==1.f,"susano sweep zone"); }
 b.attack=circ; b.sweepAttack=false; b.markX=2.f; b.markZ=-1.f; b.markR=2.f;
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].kind==ZoneKind::Circle && z.shapes[0].x==2.f && z.shapes[0].z==-1.f && z.shapes[0].radius==2.f,"susano circle zone"); }
 b.state=BossState::Approach;
 require(b.visibleZones().count==0,"susano no zones in approach");
}

void railDirect() {
 RailConductor b;
 b.attack=RailAttack::PlatformTransfer;
 b.corridorX[0]=-4.5f; b.corridorX[1]=4.5f;
 b.corridorTargetX[0]=-1.5f; b.corridorTargetX[1]=1.5f;
 b.state=BossState::Telegraph;
 { const auto z=b.visibleZones(); require(z.count==2 && z.shapes[0].safe && z.shapes[0].x==-1.5f && z.shapes[1].x==1.5f,"rail telegraph marks corridor targets"); }
 b.state=BossState::Execute;
 { const auto z=b.visibleZones(); require(z.count==2 && z.shapes[0].safe && z.shapes[0].x==-4.5f && z.shapes[1].x==4.5f,"rail execute shows live corridors"); }
}

void kettleDirect() {
 KettleWarden b;
 b.attack=KettleAttack::VacuumSnap; b.x=0.f; b.z=-2.f;
 b.burstFired=false; b.burstDirX=1.f; b.burstDirZ=0.f; // stale direction from a previous burst
 b.state=BossState::Telegraph;
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].kind==ZoneKind::Circle && z.shapes[0].radius==6.f,"kettle pre-burst bounding disc, stale direction never drawn"); }
 b.burstFired=true; b.state=BossState::Execute;
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].kind==ZoneKind::Cone && z.shapes[0].radius==6.f && z.shapes[0].param==.68f,"kettle burst cone"); }
}

void chimneyDirect() {
 ChimneyRooster b;
 b.attack=ChimneyAttack::FlueReversal; b.flueX=1.f; b.flueZ=1.f;
 b.state=BossState::Telegraph;
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].safe && z.shapes[0].kind==ZoneKind::Circle,"chimney flue is a safe zone"); }
}

void tonkotsuDirect() {
 TonkotsuTitan b;
 b.attack=TonkotsuAttack::CollagenCage; b.cageActive=true;
 b.cageX=0.f; b.cageZ=0.f; b.cageWeakAngle=90;
 b.state=BossState::Telegraph;
 { const auto z=b.visibleZones();
   require(z.count==2,"tonkotsu cage circle plus wedge");
   require(!z.shapes[0].safe && z.shapes[0].kind==ZoneKind::Circle,"tonkotsu cage circle");
   require(z.shapes[1].safe && z.shapes[1].kind==ZoneKind::Wedge,"tonkotsu weak wedge is safe");
   require(std::abs(z.shapes[1].x2)<1e-5f && std::abs(z.shapes[1].z2-1.f)<1e-5f,"tonkotsu wedge points at the weak angle"); }
}

// Golden: projectiles are visible objects, not floor zones, so projectile
// danger excuses the zone implication. The swept-segment test below copies
// GoldenChicken::danger() exactly.
bool nearProjectile(const GoldenChicken& b,float px,float pz) {
 for(const auto& egg:b.volley) if(egg.active) {
  const float vx=egg.x-egg.previousX,vz=egg.z-egg.previousZ,den=vx*vx+vz*vz;
  const float t=den>0?std::clamp(((px-egg.previousX)*vx+(pz-egg.previousZ)*vz)/den,0.f,1.f):0.f;
  const float dx=px-(egg.previousX+vx*t),dz=pz-(egg.previousZ+vz*t);
  if(dx*dx+dz*dz<=.36f) return true;
 }
 if(!b.orbActive) return false;
 const float dx=b.orbX-b.orbPreviousX,dz=b.orbZ-b.orbPreviousZ,den=dx*dx+dz*dz;
 const float t=den>0?std::clamp(((px-b.orbPreviousX)*dx+(pz-b.orbPreviousZ)*dz)/den,0.f,1.f):0.f;
 const float ox=px-(b.orbPreviousX+dx*t),oz=pz-(b.orbPreviousZ+dz*t);
 return ox*ox+oz*oz<=.36f;
}

void goldenGridCheck(const GoldenChicken& boss,const VisibleZones& z) {
 for(float px=-7.f;px<=7.01f;px+=0.5f)
  for(float pz=-4.5f;pz<=5.01f;pz+=0.5f)
   if(boss.danger(px,pz)) require((z.count>0 && zonesCover(z,px,pz)) || nearProjectile(boss,px,pz),"golden grid");
}

void driveGolden() {
 GoldenChicken boss;
 const auto players=soloPlayer();
 for(int tick=0;tick<20000;++tick) {
  boss.step(players);
  const auto z=boss.visibleZones();
  sanityZones(z);
  if(boss.impact || boss.ringImpact) goldenGridCheck(boss,z);
 }
}

void goldenDirect() {
 GoldenChicken b;
 b.x=0.f; b.z=-2.f; b.directionX=0.f; b.directionZ=1.f;
 auto setAttack=[&](BossAttack a){ b.state=BossState::Telegraph; b.attack=a; b.impact=false; b.ringImpact=false; b.elapsed=0; };
 auto gridAtImpact=[&]() { b.state=BossState::Execute; b.impact=true; goldenGridCheck(b,b.visibleZones()); };
 setAttack(BossAttack::Cluck);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==3.f,"golden cluck"); }
 gridAtImpact();
 setAttack(BossAttack::Thunderclap);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==3.f,"golden thunderclap early"); }
 b.elapsed=35;
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==4.5f,"golden thunderclap late"); }
 gridAtImpact();
 b.markX=1.f; b.markZ=1.f;
 setAttack(BossAttack::Dive);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].x==1.f && z.shapes[0].z==1.f && z.shapes[0].radius==1.6f,"golden dive"); }
 gridAtImpact();
 setAttack(BossAttack::Teleport);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==1.6f,"golden teleport"); }
 gridAtImpact();
 setAttack(BossAttack::Scream);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==4.f,"golden scream"); }
 gridAtImpact();
 setAttack(BossAttack::Peck);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].x==0.f && z.shapes[0].z==-1.f && z.shapes[0].radius==1.2f,"golden peck"); }
 gridAtImpact();
 setAttack(BossAttack::RoyalPeck);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].z==-0.6f && z.shapes[0].radius==1.8f,"golden royal peck"); }
 gridAtImpact();
 setAttack(BossAttack::Grab);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==1.5f,"golden grab"); }
 gridAtImpact();
 setAttack(BossAttack::Charge);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==.9f,"golden charge"); }
 gridAtImpact();
 setAttack(BossAttack::TerribleGeometry);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==.9f,"golden terrible geometry"); }
 gridAtImpact();
 b.pinballArmed=true;
 setAttack(BossAttack::PinballPeck);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==1.2f,"golden pinball armed"); }
 b.pinballArmed=false;
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==.9f,"golden pinball unarmed"); }
 gridAtImpact();
 b.markCount=4;
 for(int i=0;i<4;i++) { b.mark2X[i]=-3.f+2.f*static_cast<float>(i); b.mark2Z[i]=0.f; }
 setAttack(BossAttack::Scramble);
 { const auto z=b.visibleZones(); require(z.count==4,"golden scramble marks"); }
 gridAtImpact();
 b.frenzyX=2.f; b.frenzyZ=2.f;
 setAttack(BossAttack::FloorFrenzy);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].x==2.f && z.shapes[0].radius==1.f,"golden floor frenzy"); }
 gridAtImpact();
 b.spiralPX=-2.f; b.spiralPZ=2.f;
 setAttack(BossAttack::SpiralPeck);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].x==-2.f && z.shapes[0].radius==1.f,"golden spiral peck"); }
 gridAtImpact();
 setAttack(BossAttack::EchoCluck);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==3.f,"golden echo cluck early"); }
 b.elapsed=35;
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==4.5f,"golden echo cluck late"); }
 gridAtImpact();
 b.markX=1.f; b.markZ=1.f;
 setAttack(BossAttack::PhoenixDive);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].x==1.f && z.shapes[0].z==1.f && z.shapes[0].radius==1.6f,"golden phoenix dive"); }
 gridAtImpact();
 setAttack(BossAttack::TriplePeck);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].x==0.f && z.shapes[0].z==-1.f && z.shapes[0].radius==1.2f,"golden triple peck"); }
 gridAtImpact();
 b.frenzyX=2.f; b.frenzyZ=2.f;
 setAttack(BossAttack::VenomFrenzy);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].x==2.f && z.shapes[0].radius==1.f,"golden venom frenzy"); }
 gridAtImpact();
 setAttack(BossAttack::Fire);
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].kind==ZoneKind::Cone && z.shapes[0].radius==5.f && z.shapes[0].param==.68f,"golden fire cone"); }
 gridAtImpact();
 // Attacks with no floor geometry draw nothing: projectiles are visible
 // objects, BlackHole is suction only, Feint deals no damage. Scorched
 // Earth hazards and Ash Volley eggs are visible objects too.
 for(BossAttack a:{BossAttack::Electric,BossAttack::BurntEgg,BossAttack::Orbit,BossAttack::TripleVolley,BossAttack::BlackHole,BossAttack::Feint,BossAttack::EmberRing,BossAttack::ScorchedEarth,BossAttack::AshVolley}) {
  setAttack(a);
  require(b.visibleZones().count==0,"golden non-floor attack draws no zone");
 }
 b.ringImpact=true;
 { const auto z=b.visibleZones(); require(z.count==1 && z.shapes[0].radius==3.f,"golden transition ring"); }
 goldenGridCheck(b,b.visibleZones());
 b.state=BossState::Approach; b.ringImpact=false;
 require(b.visibleZones().count==0,"golden no zones in approach");
}
} // namespace

int main() {
 driveRegional<KettleWarden>("kettle");
 driveRegional<CensusHen>("census");
 driveRegional<Glassbeak>("glassbeak");
 driveRegional<RailConductor>("rail");
 driveRegional<BrineMatriarch>("brine");
 driveRegional<ChalkComb>("chalk");
 driveRegional<LatticeBantam>("lattice");
 driveRegional<BlizzardBroody>("blizzard");
 driveRegional<OrchardHen>("orchard");
 driveRegional<ChimneyRooster>("chimney");
 driveRegional<ArchivistChick>("archivist");
 driveRegional<BrothBroker>("broker");
 driveRegional<LanternFowl>("lantern");
 driveRegional<ChashuEmperor>("chashu");
 driveRegional<TonkotsuTitan>("tonkotsu");
 driveSusano();
 susanoDirect();
 railDirect();
 kettleDirect();
 chimneyDirect();
 tonkotsuDirect();
 driveGolden();
 goldenDirect();
 std::cout<<"arena_zone: "<<checks<<" checks passed\n";
 return 0;
}
