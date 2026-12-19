#pragma once
#include "arena.h"
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <type_traits>
namespace ramen {
// Explicit versioned fields, never a dump of ABI-dependent object memory.
template<class Archive> void fields(Archive& ar, Player& p) {
 ar(p.x,p.z,p.facingX,p.facingZ,p.vx,p.vz,p.health,p.stunTicks,p.inventory,p.chargeTicks,p.refillTicks,p.reviveTicks,p.reviveTarget,p.reviveProtectionTicks,p.pickupCooldown,p.throwCooldown,p.chargeTime,p.dodgeTime,p.dodgeCooldown,p.dodgeX,p.dodgeZ,p.charging,p.chargeBlocked,p.present,p.connected,p.evading,p.events);
 if(ar.version>=2) ar(p.poisonDoses,p.poisonTicks);
 if(ar.version>=3) ar(p.stunImmuneTicks);
}
template<class Archive> void fields(Archive& ar, ArenaEgg& e) { ar(e.x,e.z,e.vx,e.vz,e.age,e.owner,e.active,e.damage,e.targetHeight,e.travelTime); if(ar.version>=4) ar(e.bounced); }
template<class Archive> void fields(Archive& ar, GoldenChicken& b) {
 if(ar.version>=5) {
  ar(b.blackHoleActive,b.blackHoleX,b.blackHoleZ,b.poisonPoolPlanted);
  for(int i=0;i<4;i++) ar(b.hazardPoison[i],b.hazardFresh[i]);
  for(auto& f:b.fireballs) ar(f.x,f.z,f.previousX,f.previousZ,f.vx,f.vz,f.target,f.age,f.turns,f.life,f.active);
  ar(b.volleyTargets); for(auto& e:b.volley) ar(e.x,e.z,e.previousX,e.previousZ,e.vx,e.vz,e.life,e.active); }
 ar(b.state,b.attack,b.x,b.z,b.directionX,b.directionZ,b.markX,b.markZ,b.height,b.flightX,b.flightZ,b.orbX,b.orbZ,b.orbVX,b.orbVZ,b.orbPreviousX,b.orbPreviousZ,b.orbActive,b.impact,b.timer,b.elapsed,b.target,b.orbLife,b.phase,b.hitMask,b.seed);
 if(ar.version>=2) ar(b.selfStunned,b.ordinary);
 if(ar.version>=3) {
  ar(b.transitionTo,b.velX,b.velZ,b.rebounds,b.wallCooldown,b.lastTarget,b.targetStreak,b.comboCooldown,b.chainCount,b.telegraphBonus);
  if(ar.version>=6) ar(b.timesTargeted[0],b.timesTargeted[1],b.timesTargeted[2],b.timesTargeted[3],b.timesTargeted[4],b.timesTargeted[5],b.timesTargeted[6],b.timesTargeted[7],b.timesTargeted[8],b.timesTargeted[9],b.timesTargeted[10],b.timesTargeted[11],b.closeTicks[0],b.closeTicks[1],b.closeTicks[2],b.closeTicks[3],b.closeTicks[4],b.closeTicks[5],b.closeTicks[6],b.closeTicks[7],b.closeTicks[8],b.closeTicks[9],b.closeTicks[10],b.closeTicks[11]); else ar(b.timesTargeted[0],b.timesTargeted[1],b.timesTargeted[2],b.timesTargeted[3],b.closeTicks[0],b.closeTicks[1],b.closeTicks[2],b.closeTicks[3]);
  if(ar.version>=6) ar(b.dodgedLast[0],b.dodgedLast[1],b.dodgedLast[2],b.dodgedLast[3],b.dodgedLast[4],b.dodgedLast[5],b.dodgedLast[6],b.dodgedLast[7],b.dodgedLast[8],b.dodgedLast[9],b.dodgedLast[10],b.dodgedLast[11],b.comboNext,b.comboPending,b.lastAttack,b.enraged,b.screamSecond); else ar(b.dodgedLast[0],b.dodgedLast[1],b.dodgedLast[2],b.dodgedLast[3],b.comboNext,b.comboPending,b.lastAttack,b.enraged,b.screamSecond);
  ar(b.orbitAngle[0],b.orbitAngle[1],b.orbitAngle[2],b.orbitAngle[3],b.orbitTimer);
  if(ar.version>=6) ar(b.mark2X[0],b.mark2X[1],b.mark2X[2],b.mark2X[3],b.mark2X[4],b.mark2X[5],b.mark2X[6],b.mark2X[7],b.mark2X[8],b.mark2X[9],b.mark2X[10],b.mark2X[11],b.mark2Z[0],b.mark2Z[1],b.mark2Z[2],b.mark2Z[3],b.mark2Z[4],b.mark2Z[5],b.mark2Z[6],b.mark2Z[7],b.mark2Z[8],b.mark2Z[9],b.mark2Z[10],b.mark2Z[11],b.markCount); else ar(b.mark2X[0],b.mark2X[1],b.mark2X[2],b.mark2X[3],b.mark2Z[0],b.mark2Z[1],b.mark2Z[2],b.mark2Z[3],b.markCount);
  ar(b.hazardX[0],b.hazardX[1],b.hazardX[2],b.hazardX[3],b.hazardZ[0],b.hazardZ[1],b.hazardZ[2],b.hazardZ[3]);
  ar(b.hazardTimer[0],b.hazardTimer[1],b.hazardTimer[2],b.hazardTimer[3],b.hazardActive[0],b.hazardActive[1],b.hazardActive[2],b.hazardActive[3]);
  ar(b.feintX[0],b.feintX[1],b.feintZ[0],b.feintZ[1],b.frenzyX,b.frenzyZ,b.frenzyIndex);
  ar(b.spiralCX,b.spiralCZ,b.spiralAngle,b.spiralPX,b.spiralPZ,b.pinballArmed,b.pinballRebounds);
 }
}
// Living Arena (RTARENA 7): the Market props. Older saves carry none; their
// default ArenaProps (layoutPhase 0) lays the arena out for the boss phase on
// the next step. interactLatch is transient and never stored.
template<class Archive> void fields(Archive& ar, ArenaProps& p) {
 ar(p.layoutPhase,p.hitStop,p.bossPinTicks,p.bossSlowTicks,p.bossProp,p.bossPropCooldown);
 for(auto& prop:p.props) ar(prop.kind,prop.state,prop.x,prop.z,prop.vx,prop.vz,prop.tx,prop.tz,prop.timer,prop.user);
 for(int i=0;i<12;++i) ar(p.moveProp[static_cast<std::size_t>(i)],p.moveTicks[static_cast<std::size_t>(i)]);
}
template<class Archive> void fields(Archive& ar, Arena& a) {
 ar(a.targetHealth,a.combat,a.finalPhase,a.ticks);
 if(ar.version>=2) ar(a.poltriumphDefeated,a.defeatTick);
 if(ar.version>=3) { ar(a.phaseMaxHealth,a.scalingLatched); if(ar.version>=6) ar(a.hazardCooldown[0],a.hazardCooldown[1],a.hazardCooldown[2],a.hazardCooldown[3],a.hazardCooldown[4],a.hazardCooldown[5],a.hazardCooldown[6],a.hazardCooldown[7],a.hazardCooldown[8],a.hazardCooldown[9],a.hazardCooldown[10],a.hazardCooldown[11]); else ar(a.hazardCooldown[0],a.hazardCooldown[1],a.hazardCooldown[2],a.hazardCooldown[3]); }
 if(ar.version>=4) ar(a.garlicMarkTicks,a.garlicMarkCutsDamage,a.burnTicks,a.burnTick,a.burnDamage); // build modifiers are NOT stored here: they are derived from RTLEVEL/RTLOADOUT
 if(ar.version>=5) ar(a.wideArena,a.encounterPartySize);
 fields(ar,a.boss);
 if(ar.version>=6) { for(auto& p:a.players) fields(ar,p); } else { for(int i=0;i<4;i++) fields(ar,a.players[static_cast<std::size_t>(i)]); }
 for(auto& e:a.eggs) fields(ar,e);
 if(ar.version>=7) fields(ar,a.props);
}
struct StateWriter {
 int version{7}; std::ostringstream stream;
 StateWriter() { stream.imbue(std::locale::classic()); stream<<std::setprecision(std::numeric_limits<float>::max_digits10); }
 template<class T> void one(T& v) { if constexpr(std::is_enum_v<T>) stream<<static_cast<int>(v)<<' '; else stream<<v<<' '; }
 template<class... T> void operator()(T&... v) { (one(v),...); }
};
struct StateReader {
 std::istringstream stream; bool valid{true}; int version;
 explicit StateReader(const std::string& text,int schema):stream(text),version(schema) { stream.imbue(std::locale::classic()); }
 template<class T> void one(T& v) {
  if constexpr(std::is_enum_v<T> || std::is_same_v<T,bool>) { int n{}; if(!(stream>>n)) valid=false; if constexpr(std::is_same_v<T,bool>) { if(n!=0 && n!=1) valid=false; } v=static_cast<T>(n); }
  else { if(!(stream>>v)) valid=false; if constexpr(std::is_floating_point_v<T>) if(!std::isfinite(v)) valid=false; }
 }
 template<class... T> void operator()(T&... v) { (one(v),...); }
};
inline std::uint32_t stateHash(const std::string& text) { std::uint32_t hash=2166136261u; for(unsigned char c:text) { hash^=c; hash*=16777619u; } return hash; }
inline bool validState(const Arena& a) {
 const auto& b=a.boss;
 if(a.encounterPartySize<1 || a.encounterPartySize>12) return false;
 if(!std::isfinite(b.blackHoleX) || !std::isfinite(b.blackHoleZ) || std::abs(b.blackHoleX)>11 || std::abs(b.blackHoleZ)>6) return false;
 if(b.blackHoleActive && (b.phase!=2 || b.state!=BossState::Execute || b.attack!=BossAttack::BlackHole)) return false;
 for(const auto& f:b.fireballs) {
  if(f.target<0 || f.target>11 || f.age<0 || f.age>120 || f.turns<0 || f.turns>2 || f.life<0 || f.life>120) return false;
  if(!std::isfinite(f.x) || !std::isfinite(f.z) || !std::isfinite(f.previousX) || !std::isfinite(f.previousZ) || !std::isfinite(f.vx) || !std::isfinite(f.vz) || std::abs(f.x)>12 || std::abs(f.z)>7 || std::abs(f.previousX)>12 || std::abs(f.previousZ)>7 || std::abs(f.vx)>.13f || std::abs(f.vz)>.13f) return false;
  if(f.active && (f.life==0 || b.phase!=1 || b.state==BossState::Transition || b.state==BossState::Defeated)) return false;
 }
 if(b.volleyTargets>4095) return false;
 for(const auto& e:b.volley) {
  if(e.life<0 || e.life>60 || !std::isfinite(e.x) || !std::isfinite(e.z) || !std::isfinite(e.vx) || !std::isfinite(e.vz) || std::abs(e.x)>100 || std::abs(e.z)>100 || std::abs(e.vx)>.5f || std::abs(e.vz)>.5f) return false;
  if(e.active && (e.life==0 || b.state!=BossState::Execute || (b.attack!=BossAttack::Electric && b.attack!=BossAttack::BurntEgg && b.attack!=BossAttack::TripleVolley && b.attack!=BossAttack::AshVolley))) return false;
 }
 if(a.targetHealth<0 || a.targetHealth>a.phaseMaxHealth || a.phaseMaxHealth<600 || a.phaseMaxHealth>5550 || a.finalPhase<1 || a.finalPhase>3 || b.phase<1 || b.phase>3 || static_cast<int>(b.state)<0 || static_cast<int>(b.state)>6 || static_cast<int>(b.attack)<0 || static_cast<int>(b.attack)>29 || /* 22-27 appended for the first-fight attacks (Boss 2026-11-19); 28 WingSweep, 29 ArenaCluck appended for the hardened opening fight (Boss 2026-12-08); same schema, same fields, RTARENA stays v7 */ b.target<0 || b.target>11 || b.height<0 || b.height>2.2f || b.hitMask>4095 || b.timer< -1 || b.timer>100000 || b.elapsed<0 || b.elapsed>100000) return false;
 if(b.transitionTo<0 || b.transitionTo>3 || !std::isfinite(b.velX) || !std::isfinite(b.velZ) || std::abs(b.velX)>.5f || std::abs(b.velZ)>.5f || b.rebounds<0 || b.rebounds>10 || b.wallCooldown<0 || b.wallCooldown>100 || b.lastTarget<-1 || b.lastTarget>11 || b.targetStreak<0 || b.targetStreak>1000 || b.comboCooldown<0 || b.comboCooldown>10 || b.chainCount<0 || b.chainCount>2 || b.telegraphBonus<0 || b.telegraphBonus>60 || b.orbitTimer<0 || b.orbitTimer>1000 || b.markCount<0 || b.markCount>4 || b.frenzyIndex<0 || b.frenzyIndex>3 || b.pinballRebounds<0 || b.pinballRebounds>10) return false;
 for(int i=0;i<12;++i) if(b.timesTargeted[i]<0 || b.timesTargeted[i]>10000 || b.closeTicks[i]<0 || b.closeTicks[i]>1000 || a.hazardCooldown[i]<0 || a.hazardCooldown[i]>1000) return false; for(int h=0;h<4;++h) if(b.hazardTimer[h]<0 || b.hazardTimer[h]>1000) return false;
 if(!std::isfinite(b.x) || !std::isfinite(b.z) || !std::isfinite(b.height) || std::abs(b.x)>a.projectileHalfWidth() || std::abs(b.z)>6) return false;
 if(a.garlicMarkTicks<0 || a.garlicMarkTicks>180 || a.burnTicks<0 || a.burnTicks>180 || a.burnTick<0 || a.burnTick>=30 || a.burnDamage<1 || a.burnDamage>2) return false;
 for(const auto& p:a.players) if(!std::isfinite(p.x) || !std::isfinite(p.z) || p.x< -a.playerHalfWidth() || p.x>a.playerHalfWidth() || p.z< -4.5f || p.z>5 || p.health<0 || p.health>440 || p.inventory<0 || p.inventory>(a.combat?24:8) || p.chargeTicks<0 || p.chargeTicks>60 || p.refillTicks<0 || p.refillTicks>60 || p.reviveTicks<0 || p.reviveTicks>=90 || p.reviveTarget<-1 || p.reviveTarget>11 || p.poisonDoses<0 || p.poisonDoses>2 || p.poisonTicks<0 || p.poisonTicks>=30 || p.stunTicks<0 || p.stunTicks>1000 || p.reviveProtectionTicks<0 || p.reviveProtectionTicks>1000 || p.stunImmuneTicks<0 || p.stunImmuneTicks>1000) return false;
 for(const auto& e:a.eggs) if(e.owner<0 || e.owner>11 || e.age<0 || e.age>3 || e.damage<0 || e.damage>kMaxEggDamage || !std::isfinite(e.travelTime) || e.travelTime<=0 || e.travelTime>2 || !std::isfinite(e.x) || !std::isfinite(e.z) || !std::isfinite(e.vx) || !std::isfinite(e.vz) || !std::isfinite(e.targetHeight) || std::abs(e.x)>100 || std::abs(e.z)>100 || std::abs(e.vx)>100 || std::abs(e.vz)>100 || e.targetHeight<0 || e.targetHeight>10) return false;
 { // Living Arena props (RTARENA 7)
  const auto& pr=a.props;
  if(pr.layoutPhase<0 || pr.layoutPhase>3 || pr.hitStop<0 || pr.hitStop>kPropHitStopTicks || pr.bossPinTicks<0 || pr.bossPinTicks>kAwningPinTicks || pr.bossSlowTicks<0 || pr.bossSlowTicks>kStockpotSlowTicks) return false;
  if(pr.bossProp< -1 || pr.bossProp>=kArenaPropMax || pr.bossPropCooldown<0 || pr.bossPropCooldown>1000) return false;
  for(const auto& q:pr.props) {
   if(static_cast<int>(q.kind)<0 || static_cast<int>(q.kind)>=kPropKinds || static_cast<int>(q.state)<0 || static_cast<int>(q.state)>=kPropStates) return false;
   if(!std::isfinite(q.x) || !std::isfinite(q.z) || !std::isfinite(q.vx) || !std::isfinite(q.vz) || !std::isfinite(q.tx) || !std::isfinite(q.tz)) return false;
   if(std::abs(q.x)>13 || std::abs(q.z)>8 || std::abs(q.vx)>1 || std::abs(q.vz)>1 || std::abs(q.tx)>13 || std::abs(q.tz)>8 || q.timer<0 || q.timer>2000 || q.user< -1 || q.user>11) return false;
  }
  if(pr.bossProp>=0) { const auto st=pr.props[static_cast<std::size_t>(pr.bossProp)].state; if(st!=PropState::BossReach && st!=PropState::BossFlight) return false; }
  for(int i=0;i<12;++i) {
   const int m=pr.moveProp[static_cast<std::size_t>(i)], t=pr.moveTicks[static_cast<std::size_t>(i)];
   if(m< -1 || m>=kArenaPropMax || t<0 || t>60) return false;
   if(m>=0) { const auto& q=pr.props[static_cast<std::size_t>(m)]; if(q.user!=i || (q.state!=PropState::InMove && q.state!=PropState::Rolling && q.state!=PropState::Flying && q.state!=PropState::Broken)) return false; }
  }
 }
 return true;
}
inline std::string saveArenaState(const Arena& arena) {
 Arena copy=arena; StateWriter writer; fields(writer,copy); const auto payload=writer.stream.str();
 return "RTARENA 7 "+std::to_string(stateHash(payload))+"\n"+payload;
}
inline bool loadArenaState(const std::string& text,Arena& destination) {
 if(text.size()>65536) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream header(text.substr(0,newline)); header.imbue(std::locale::classic()); std::string magic; int version{}; std::uint32_t hash{};
 if(!(header>>magic>>version>>hash) || magic!="RTARENA" || version<1 || version>7) return false;
 header>>std::ws; if(!header.eof()) return false;
 const auto payload=text.substr(newline+1); if(stateHash(payload)!=hash) return false;
 Arena candidate; StateReader reader(payload,version); fields(reader,candidate); reader.stream>>std::ws;
 if(version<5) {
  // First validate the old coordinate contract, then migrate the room size.
  if(std::abs(candidate.boss.x)>8.f) return false;
  for(const auto& p:candidate.players) if(std::abs(p.x)>7.f) return false;
  candidate.wideArena=candidate.combat;
  candidate.encounterPartySize=std::clamp(1+(candidate.phaseMaxHealth-600)/450,1,12);
 }
 if(!reader.valid || !reader.stream.eof() || !validState(candidate)) return false;
 destination=candidate; return true;
}
}
