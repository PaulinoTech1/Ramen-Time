#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace ramen {
struct CombatantView { float x{},z{}; bool active{}; };
enum class BossState { Approach,Telegraph,Execute,Recovery,Defeated,Flight };
enum class BossAttack { Cluck,Fire,Electric,Dive,Teleport,Scream,BurntEgg,Peck,Grab,Charge };
struct GoldenChicken {
 BossState state{BossState::Flight}; BossAttack attack{BossAttack::Cluck};
 float x{},z{-2},directionX{},directionZ{1},markX{},markZ{},height{};
 float flightX{3},flightZ{-1};
 float orbX{},orbZ{},orbVX{},orbVZ{},orbPreviousX{},orbPreviousZ{};
 bool orbActive{},impact{};
 int timer{120},elapsed{},target{},orbLife{},phase{1}; unsigned hitMask{}; bool selfStunned{},ordinary{};
 std::uint32_t seed{0x52414d45u};
 std::uint32_t random() { seed=seed*1664525u+1013904223u; return seed; }
 static float distance2(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return dx*dx+dz*dz; }
 // Phase II (Phoenix Flower): grounded, black-flame teleport replaces flight.
 void enterPhoenix() { phase=2; state=BossState::Approach; timer=90; height=0; orbActive=false; impact=false; hitMask=0; }
 // Phase III (Poltriumph): green, erratic, no elemental attacks; peck/grab/charge only.
 void enterPoltriumph() { phase=3; state=BossState::Approach; timer=60; height=0; orbActive=false; impact=false; hitMask=0; }
 bool stuns() const { return attack==BossAttack::Scream; }
 bool poisons() const { return attack==BossAttack::Peck; }
 bool grabs() const { return attack==BossAttack::Grab; }
 void defeat() { if(phase==3) ordinary=true; selfStunned=false; state=BossState::Defeated; orbActive=false; impact=false; height=0; }
 bool danger(float px,float pz) const {
  if(state!=BossState::Execute) return false;
  if(attack==BossAttack::Cluck) return impact && distance2(px,pz,x,z)<=9;
  if(attack==BossAttack::Dive || attack==BossAttack::Teleport) return impact && distance2(px,pz,markX,markZ)<=2.56f;
  if(attack==BossAttack::Scream) return impact && distance2(px,pz,x,z)<=16;
  if(attack==BossAttack::Peck) return impact && distance2(px,pz,x+directionX,z+directionZ)<=1.44f;
  if(attack==BossAttack::Grab) return impact && distance2(px,pz,x+directionX,z+directionZ)<=2.25f;
  if(attack==BossAttack::Charge) return impact && distance2(px,pz,x,z)<=.81f;
  if(attack==BossAttack::Fire) {
   float dx=px-x,dz=pz-z,d2=dx*dx+dz*dz,dot=dx*directionX+dz*directionZ;
   return d2<=25 && dot>=0 && dot*dot>=.68f*d2;
  }
  if(!orbActive) return false;
  float dx=orbX-orbPreviousX,dz=orbZ-orbPreviousZ,den=dx*dx+dz*dz;
  float t=den>0?std::clamp(((px-orbPreviousX)*dx+(pz-orbPreviousZ)*dz)/den,0.f,1.f):0;
  return distance2(px,pz,orbPreviousX+dx*t,orbPreviousZ+dz*t)<=.36f;
 }
 int damage() const { switch(attack) { case BossAttack::Cluck: return 34; case BossAttack::Fire: return 25; case BossAttack::Dive: return 40; case BossAttack::Electric: return 22; case BossAttack::Teleport: return 30; case BossAttack::Scream: return 20; case BossAttack::BurntEgg: return 18; case BossAttack::Peck: return 15; case BossAttack::Grab: return 20; case BossAttack::Charge: return 25; } return 0; }
 void step(const std::array<CombatantView,4>& players) {
  impact=false;
  if(state==BossState::Defeated) return;
  std::array<int,4> alive{}; int count=0;
  for(int i=0;i<4;++i) if(players[i].active) alive[count++]=i;
  if(count==0) { orbActive=false; return; }
  if(phase==3 && state==BossState::Approach && (random()>>16)%5u==0) { // erratic wandering
   float a=static_cast<float>((random()>>16)%628u)/100.f; x=std::clamp(x+std::cos(a)*.12f,-6.f,6.f); z=std::clamp(z+std::sin(a)*.12f,-4.f,4.5f);
  }
  if(state==BossState::Flight) {
   height=std::min(2.2f,height+.04f);
   float dx=flightX-x,dz=flightZ-z,d=std::sqrt(dx*dx+dz*dz);
   if(d>.05f) { x=std::clamp(x+dx/d*.05f,-6.f,6.f); z=std::clamp(z+dz/d*.05f,-4.f,4.5f); }
   if(--timer<=0) { state=BossState::Approach; timer=90; }
  } else if(state==BossState::Approach) {
   height=std::max(0.f,height-.05f);
   int nearest=alive[0]; for(int i=1;i<count;i++) if(distance2(x,z,players[alive[i]].x,players[alive[i]].z)<distance2(x,z,players[nearest].x,players[nearest].z)) nearest=alive[i];
   float dx=players[nearest].x-x,dz=players[nearest].z-z,d=std::sqrt(dx*dx+dz*dz);
   if(d>2.5f) { x=std::clamp(x+dx/d*.03f,-6.f,6.f); z=std::clamp(z+dz/d*.03f,-4.f,4.5f); }
   if(--timer<=0) {
    target=alive[random()%static_cast<unsigned>(count)]; if(phase==1) attack=static_cast<BossAttack>((random()>>16)%4u); else { constexpr BossAttack phoenix[4]={BossAttack::Fire,BossAttack::Teleport,BossAttack::Scream,BossAttack::BurntEgg}; attack=phoenix[(random()>>16)%4u]; }
    if(phase==3) { constexpr BossAttack polt[3]={BossAttack::Peck,BossAttack::Grab,BossAttack::Charge}; attack=polt[(random()>>16)%3u]; }
    markX=std::clamp(players[target].x,-6.5f,6.5f); markZ=std::clamp(players[target].z,-4.f,4.5f);
    dx=markX-x; dz=markZ-z; d=std::sqrt(dx*dx+dz*dz);
    if(phase==3 && attack==BossAttack::Peck && (random()>>16)%3u==0) { float a=static_cast<float>((random()>>16)%628u)/100.f; dx=std::cos(a); dz=std::sin(a); d=1; } // pecks empty space
    directionX=d>.001f?dx/d:0; directionZ=d>.001f?dz/d:1;
    hitMask=0; state=BossState::Telegraph; elapsed=0; timer=attack==BossAttack::Dive?90:attack==BossAttack::Teleport?75:attack==BossAttack::Scream?60:attack==BossAttack::Peck?30:attack==BossAttack::Grab?40:attack==BossAttack::Charge?45:72;
   }
  } else if(state==BossState::Telegraph) {
   if(attack==BossAttack::Dive) height=1.8f;
   if(--timer<=0) {
    state=BossState::Execute; elapsed=0; timer=attack==BossAttack::Electric?90:attack==BossAttack::BurntEgg?110:(attack==BossAttack::Cluck||attack==BossAttack::Scream||attack==BossAttack::Teleport||attack==BossAttack::Peck||attack==BossAttack::Grab)?1:attack==BossAttack::Charge?60:30;
    if(attack==BossAttack::BurntEgg) { orbActive=true; orbLife=110; orbX=orbPreviousX=x; orbZ=orbPreviousZ=z; orbVX=directionX*.08f; orbVZ=directionZ*.08f; }
    if(attack==BossAttack::Electric) { orbActive=true; orbLife=90; orbX=orbPreviousX=x; orbZ=orbPreviousZ=z; orbVX=directionX*.1f; orbVZ=directionZ*.1f; }
   }
  } else if(state==BossState::Execute) {
   ++elapsed;
   if(attack==BossAttack::Cluck || attack==BossAttack::Scream || attack==BossAttack::Peck || attack==BossAttack::Grab) impact=elapsed==1;
   if(attack==BossAttack::Charge) {
    impact=true; float nx=x+directionX*.15f,nz=z+directionZ*.15f;
    if(nx<-6 || nx>6 || nz<-4 || nz>4.5f) { x=std::clamp(nx,-6.f,6.f); z=std::clamp(nz,-4.f,4.5f); impact=false; selfStunned=true; state=BossState::Recovery; timer=150; return; }
    x=nx; z=nz;
   }
   if(attack==BossAttack::Teleport && elapsed==1) { x=markX; z=markZ; impact=true; }
   if(attack==BossAttack::Dive) { x+=(markX-x)*.2f; z+=(markZ-z)*.2f; height=1.8f*(1-static_cast<float>(elapsed)/30); if(elapsed==30) { x=markX; z=markZ; impact=true; } }
   if((attack==BossAttack::Electric || attack==BossAttack::BurntEgg) && orbActive) {
    orbPreviousX=orbX; orbPreviousZ=orbZ; orbX+=orbVX; orbZ+=orbVZ;
    if(--orbLife<=0 || std::abs(orbX)>8 || std::abs(orbZ)>6) orbActive=false;
   }
   // Keep the final execution tick visible to damage resolution.
   if(--timer<0) { state=BossState::Recovery; timer=90; height=0; orbActive=false; }
  } else {
   height=std::max(0.f,height-.05f);
   if(timer==1) selfStunned=false;
   if(--timer<=0 && phase>=2) { state=BossState::Approach; timer=60; }
   else if(timer<=0) {
    constexpr float waypoints[8][2]={{-5,-3},{0,-3},{5,-3},{5,1},{3,3.5f},{-3,3.5f},{-5,1},{0,0}};
    unsigned waypoint=(random()>>16)%8u; flightX=waypoints[waypoint][0]; flightZ=waypoints[waypoint][1];
    state=BossState::Flight; timer=120;
   }
  }
 }
};
}
