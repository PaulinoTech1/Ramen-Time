// THE DOMAIN SHOW (Boss 2026-11-16, R2 decision: both unlock paths,
// unlock-once). The first opening victory plays a vision in which Geno,
// Tenka Manmen no Hasha · Ajitama Musō no Shinsen, draws his blade and
// the light wipes out every boss. The scene is depiction only: the
// wipe happens inside the cutscene and writes no boss, gate, seal, or
// objective state. The unlock itself lands at the scene's unlock beat
// (the Close beat): the Session calls unlockDomain there, and the
// duplicate refusal inside unlockDomain makes a second grant
// impossible, so a player who already unlocked at the Convergence sees
// the same scene as a reprise with no fresh grant. All scene state is
// transient: a save/reload mid-scene restarts cleanly at the boundary,
// and the scene never enters the replay hash (it is cinematic transient
// state, like the GenoScene lesson). The beats read by shape, motion,
// and text, never by color alone; the bright effect respects reduced
// motion (the light ring appears at full radius with no expansion, and
// the glow is capped), following the codebase rule that camera motion
// and hit flashes are gated while the farewell/scream visuals are not,
// with a safety margin on the bright effect.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "anime_kit.h"
#include "arena.h"
#include "boss_registry.h"
#include "mesh.h"
namespace ramen {
// Beat timeline, in 60 Hz ticks. The forced watch is 540 ticks (9 s),
// then a 30-tick neutral gate, then Confirm dismisses: the GenoScene
// shape (360+30) stretched to fit four beats.
inline constexpr int kDomainShowDrawEnd=150;
inline constexpr int kDomainShowLightEnd=270;
inline constexpr int kDomainShowWipeEnd=450;
inline constexpr int kDomainShowWatchEnd=540;
inline constexpr int kDomainShowNeutralTicks=30;
inline constexpr int kDomainShowFallTicks=30;
// The stage: Geno, Tenka Manmen no Hasha · Ajitama Musō no Shinsen,
// stands front-center; the blade pivots at his right hand; the boss
// figures stand in two rows behind him with a center gap framing him.
inline constexpr float kDomainShowGenoX=0.f;
inline constexpr float kDomainShowGenoZ=3.6f;
inline constexpr float kDomainShowBladeX=0.55f;
inline constexpr float kDomainShowBladeY=1.05f;
inline constexpr float kDomainShowBladeZ=3.6f;
inline constexpr float kDomainShowBladeLength=1.5f;
inline constexpr float kDomainShowLightRadius=12.f;
enum class DomainShowBeat { Draw, Light, Wipe, Close };
inline DomainShowBeat domainShowBeatAt(int ticks) {
 if(ticks<kDomainShowDrawEnd) return DomainShowBeat::Draw;
 if(ticks<kDomainShowLightEnd) return DomainShowBeat::Light;
 if(ticks<kDomainShowWipeEnd) return DomainShowBeat::Wipe;
 return DomainShowBeat::Close;
}
// One short line per beat, spoken through the ambient-text + TTS path.
// The Wipe line states the vision nature explicitly so the player does
// not expect gates to stand open. The Close line announces the grant
// only when this run granted it; the reprise line claims no fresh grant.
inline const char* domainShowBeatLine(DomainShowBeat beat,bool granted) {
 switch(beat) {
  case DomainShowBeat::Draw: return "Watch. This is what the Domain does.";
  case DomainShowBeat::Light: return "One cut. The light does the rest.";
  case DomainShowBeat::Wipe: return "A vision, nothing more. The world outside is unchanged.";
  case DomainShowBeat::Close:
   return granted ? "The Domain is yours now. One charge each day."
                  : "The Domain is already awake. One charge each day.";
 }
 return "";
}
// Everything the renderer needs for one frame, derived purely from the
// beat timer: blade extension (0..1) and tilt (radians, rest to raised),
// the expanding light radius, the whitening glow (0..1), and each boss
// figure's fall (0..1, staggered across the Wipe beat).
struct DomainShowVisual {
 float bladeDraw{};
 float bladeAngle{};
 float lightFront{};
 float lightGlow{};
 std::array<float,static_cast<std::size_t>(kBossCount)> bossFall{};
};
inline DomainShowVisual domainShowVisual(int ticks,bool reducedMotion) {
 DomainShowVisual v;
 const float t=static_cast<float>(std::max(0,ticks));
 v.bladeDraw=std::clamp(t/90.f,0.f,1.f);
 v.bladeAngle=0.25f+0.75f*std::clamp((t-90.f)/60.f,0.f,1.f);
 if(reducedMotion) {
  v.lightFront=t<static_cast<float>(kDomainShowDrawEnd)?0.f:kDomainShowLightRadius;
 } else {
  v.lightFront=t<static_cast<float>(kDomainShowDrawEnd)
   ? 0.f
   : std::clamp((t-150.f)/300.f,0.f,1.f)*kDomainShowLightRadius;
 }
 float glow=0.f;
 if(t>=150.f && t<210.f) glow=(t-150.f)/60.f;
 else if(t>=210.f && t<450.f) glow=1.f;
 else if(t>=450.f) glow=1.f-0.65f*std::clamp((t-450.f)/90.f,0.f,1.f);
 if(reducedMotion) glow=std::min(glow,0.55f);
 v.lightGlow=glow;
 for(int i=0;i<kBossCount;i++) {
  const float start=static_cast<float>(kDomainShowLightEnd)+
   (static_cast<float>(i)*150.f)/static_cast<float>(kBossCount);
  v.bossFall[static_cast<std::size_t>(i)]=
   std::clamp((t-start)/static_cast<float>(kDomainShowFallTicks),0.f,1.f);
 }
 return v;
}
// Boss figure slots, in registry order: a front row of ten at z=0.2
// (five per side, a center gap framing Geno, Tenka Manmen no Hasha ·
// Ajitama Musō no Shinsen) and a back row at z=-1.8.
struct DomainShowSlot { float x{}, z{}; };
inline DomainShowSlot domainShowSlot(int index) {
 index=std::clamp(index,0,kBossCount-1); // corrupt index stages on-arena, never off it
 if(index<10) {
  const int side=index<5?-1:1;
  const int k=index<5?index:index-5;
  return {static_cast<float>(side)*(0.95f+0.9f*static_cast<float>(k)),0.2f};
 }
 return {-3.6f+0.9f*static_cast<float>(index-10),-1.8f};
}
// Geno's blade, built engine-side (no Forge integration: integration is
// owner-gated). The blade is a lathe tapering to a point, flattened in
// z, the Susano sheath-blade approach; the draw parameter extends it
// from a sheathed stub (0.15) to full length, and the angle tilts the
// tip toward +X. Guard and hilt ride the same tilt. Built at the given
// anchor in world space.
inline Model buildDomainBladeModel(float x,float y,float z,float draw,float angle) {
 if(!std::isfinite(x)) x=0.f;
 if(!std::isfinite(y)) y=0.f;
 if(!std::isfinite(z)) z=0.f;
 if(!std::isfinite(draw)) draw=0.f;
 if(!std::isfinite(angle)) angle=0.f;
 const float len=0.15f+1.35f*std::clamp(draw,0.f,1.f);
 Mesh blade=latheMesh({{0.f,0.10f},{0.75f,0.085f},{1.35f,0.045f},{1.5f,0.0f}},6,1.f,0.28f);
 blade=scaleMesh(blade,1.f,len/kDomainShowBladeLength,1.f);
 blade=rotateMeshZ(blade,-angle);
 Mesh guard=rotateMeshZ(transformMesh(boxMesh(0.16f,0.03f,0.05f),0.f,0.02f,0.f,0.f),-angle);
 Mesh hilt=rotateMeshZ(transformMesh(boxMesh(0.04f,0.14f,0.04f),0.f,-0.09f,0.f,0.f),-angle);
 Model m;
 m.parts.push_back({transformMesh(blade,x,y,z,0.f),0.88f,0.92f,0.98f,0.25f,0.9f});
 m.parts.push_back({transformMesh(guard,x,y,z,0.f),0.85f,0.68f,0.25f,0.4f,0.7f});
 m.parts.push_back({transformMesh(hilt,x,y,z,0.f),0.15f,0.10f,0.08f});
 return m;
}
// Tip a boss figure backward around its ground anchor as the light
// passes: the top swings toward the camera and the base edge pivots,
// clamped so no vertex sinks below the anchor ground. Normals rotate
// with the vertices, and the light bleaches the figure as it falls.
inline Model tipDomainShowModel(Model m,float fall) {
 const float f=std::isfinite(fall)?std::clamp(fall,0.f,1.f):0.f;
 if(f<=0.f) return m;
 bool any=false;
 float minY=0.f,minZ=0.f,maxZ=0.f;
 for(const auto& part:m.parts) for(const auto& v:part.mesh.vertices) {
  if(!any) { minY=v.y; minZ=maxZ=v.z; any=true; continue; }
  minY=std::min(minY,v.y);
  minZ=std::min(minZ,v.z); maxZ=std::max(maxZ,v.z);
 }
 if(!any) return m;
 const float az=0.5f*(minZ+maxZ), gy=minY;
 const float ang=f*1.35f, c=std::cos(ang), s=std::sin(ang);
 for(auto& part:m.parts) {
  for(auto& v:part.mesh.vertices) {
   const float dy=v.y-gy, dz=v.z-az;
   float ny=dy*c-dz*s;
   if(ny<0.f) ny=0.f;
   const float nz=dy*s+dz*c;
   v.y=gy+ny; v.z=az+nz;
   const float nny=v.ny*c-v.nz*s, nnz=v.ny*s+v.nz*c;
   v.ny=nny; v.nz=nnz;
  }
  part.r+=(1.f-part.r)*0.35f*f;
  part.g+=(1.f-part.g)*0.35f*f;
  part.b+=(1.f-part.b)*0.35f*f;
 }
 return m;
}
// The transient scene runner: a beat timer with a forced watch, a
// neutral gate, and a Confirm dismiss, mirroring the GenoScene lesson.
// Disconnect suspends the scene (no beat advances, no dismiss) while
// every present player is disconnected, the QTE suspension rule; pause
// freezes it by construction (Session::step is not called while paused).
struct DomainShowScene {
 bool active{};
 bool armed{};
 int ticks{};
 int neutralTicks{};
 void begin() { active=true; armed=false; ticks=0; neutralTicks=0; }
 DomainShowBeat beat() const { return domainShowBeatAt(ticks); }
 bool step(const std::array<Input,12>& in,unsigned presence) {
  if(!active) return false;
  // The neutral/confirm computation mirrors the GenoScene lesson
  // exactly (same buttons, same 0.2 stick threshold, connected players
  // only). The one difference is suspension: when no present player
  // is connected, the beat timer freezes instead of advancing.
  bool anyConnected=false, neutral=true, confirm=false;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i)) && in[i].connected) {
   anyConnected=true;
   const auto& p=in[i];
   neutral=neutral && !p.fire && !p.interact && !p.collect && !p.charge && !p.dodge && !p.guard && !p.cancel && std::abs(p.x)<.2f && std::abs(p.z)<.2f;
   confirm=confirm || (!p.cancel && (p.interact || p.fire));
  }
  if(!anyConnected) return false;
  if(ticks<0) ticks=0; // corrupt timer restarts the watch, never runs negative
  if(ticks<kDomainShowWatchEnd) ++ticks;
  if(ticks<kDomainShowWatchEnd) { neutralTicks=0; return false; }
  if(!armed) {
   neutralTicks=!neutral?0:(neutralTicks<0?1:std::min(kDomainShowNeutralTicks,neutralTicks>=kDomainShowNeutralTicks?kDomainShowNeutralTicks:neutralTicks+1));
   if(neutralTicks>=kDomainShowNeutralTicks) armed=true;
   return false;
  }
  if(confirm) { active=false; return true; }
  return false;
 }
};
} // namespace ramen
