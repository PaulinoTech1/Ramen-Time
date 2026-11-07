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
}
template<class Archive> void fields(Archive& ar, ArenaEgg& e) { ar(e.x,e.z,e.vx,e.vz,e.age,e.owner,e.active,e.damage,e.targetHeight,e.travelTime); }
template<class Archive> void fields(Archive& ar, GoldenChicken& b) {
 ar(b.state,b.attack,b.x,b.z,b.directionX,b.directionZ,b.markX,b.markZ,b.height,b.flightX,b.flightZ,b.orbX,b.orbZ,b.orbVX,b.orbVZ,b.orbPreviousX,b.orbPreviousZ,b.orbActive,b.impact,b.timer,b.elapsed,b.target,b.orbLife,b.phase,b.hitMask,b.seed);
 if(ar.version>=2) ar(b.selfStunned,b.ordinary);
}
template<class Archive> void fields(Archive& ar, Arena& a) {
 ar(a.targetHealth,a.combat,a.finalPhase,a.ticks);
 if(ar.version>=2) ar(a.poltriumphDefeated,a.defeatTick);
 fields(ar,a.boss);
 for(auto& p:a.players) fields(ar,p);
 for(auto& e:a.eggs) fields(ar,e);
}
struct StateWriter {
 int version{2}; std::ostringstream stream;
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
 if(a.targetHealth<0 || a.targetHealth>600 || a.finalPhase<1 || a.finalPhase>3 || b.phase<1 || b.phase>3 || static_cast<int>(b.state)<0 || static_cast<int>(b.state)>5 || static_cast<int>(b.attack)<0 || static_cast<int>(b.attack)>9 || b.target<0 || b.target>3 || b.height<0 || b.height>2.2f || b.hitMask>15 || b.timer< -1 || b.timer>100000 || b.elapsed<0 || b.elapsed>100000) return false;
 if(std::abs(b.x)>8 || std::abs(b.z)>6) return false;
 for(const auto& p:a.players) if(p.x< -7 || p.x>7 || p.z< -4.5f || p.z>5 || p.health<0 || p.health>100 || p.inventory<0 || p.inventory>(a.combat?24:8) || p.chargeTicks<0 || p.chargeTicks>60 || p.refillTicks<0 || p.refillTicks>60 || p.reviveTicks<0 || p.reviveTicks>=90 || p.reviveTarget< -1 || p.reviveTarget>3 || p.poisonDoses<0 || p.poisonDoses>2 || p.poisonTicks<0 || p.poisonTicks>=30 || p.stunTicks<0 || p.stunTicks>1000 || p.reviveProtectionTicks<0 || p.reviveProtectionTicks>1000) return false;
 for(const auto& e:a.eggs) if(e.owner<0 || e.owner>3 || e.age<0 || e.age>3 || e.damage<0 || e.damage>kMaxEggDamage || e.travelTime<=0 || e.travelTime>2 || std::abs(e.x)>100 || std::abs(e.z)>100 || std::abs(e.vx)>100 || std::abs(e.vz)>100 || e.targetHeight<0 || e.targetHeight>10) return false;
 return true;
}
inline std::string saveArenaState(const Arena& arena) {
 Arena copy=arena; StateWriter writer; fields(writer,copy); const auto payload=writer.stream.str();
 return "RTARENA 2 "+std::to_string(stateHash(payload))+"\n"+payload;
}
inline bool loadArenaState(const std::string& text,Arena& destination) {
 if(text.size()>65536) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream header(text.substr(0,newline)); std::string magic; int version{}; std::uint32_t hash{};
 if(!(header>>magic>>version>>hash) || magic!="RTARENA" || (version!=1 && version!=2)) return false;
 header>>std::ws; if(!header.eof()) return false;
 const auto payload=text.substr(newline+1); if(stateHash(payload)!=hash) return false;
 Arena candidate; StateReader reader(payload,version); fields(reader,candidate); reader.stream>>std::ws;
 if(!reader.valid || !reader.stream.eof() || !validState(candidate)) return false;
 destination=candidate; return true;
}
}