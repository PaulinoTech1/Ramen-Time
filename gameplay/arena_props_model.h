#pragma once
// Living Arena presentation: where each prop is drawn this frame (its pose),
// and its model. Pure functions of the authoritative Arena state, so they are
// safe on JobPool workers and never feed back into gameplay. The pose turns a
// prop's state and timers into its signature animation: the stockpot heaved
// overhead and slammed, the awning ripped down, the barrel kicked rolling, the
// lantern swung in an arc, the debris flipped up and launched, and the Golden
// Chicken's shaking reach and arcing throw.
#include <algorithm>
#include <cmath>
#include "arena.h"
#include "arena_props.h"
#include "mesh.h"
namespace ramen {
struct PropPose {
 bool visible{};
 float x{},y{},z{};      // world position of the model origin (its base)
 float rotY{};           // heading (transformMesh convention: +z turns to (sin,cos))
 float tilt{};           // rotation about the model's own x axis (forward pitch), radians
 float glow{};           // 0..1: red danger tint (the Chicken's reach)
 float flame{};          // 0..1: flicker phase for burning stalls and lit lanterns
 float scale{1.f};
 float gold{};           // 0..1: the "usable" gold tint (the wake-up wave, the gleam, the invitation)
};
inline float propSmooth(float t) { t=std::clamp(t,0.f,1.f); return t*t*(3.f-2.f*t); }
inline float headingOf(float fx,float fz) { return std::atan2(fx,fz); }

inline PropPose propPose(const Arena& a,int index) {
 const auto& prop=a.props.props[static_cast<std::size_t>(index)];
 PropPose pose; pose.x=prop.x; pose.z=prop.z;
 const float t=static_cast<float>(a.ticks);
 switch(prop.state) {
  case PropState::Broken: return pose;
  case PropState::Idle: pose.visible=true; pose.flame=prop.kind==PropKind::Lantern?.5f+.5f*std::sin(t*.21f+static_cast<float>(index)):0.f; return pose;
  case PropState::Burning: pose.visible=true; pose.flame=.5f+.5f*std::sin(t*.37f+static_cast<float>(index)*1.7f); return pose;
  case PropState::BossReach: {
   pose.visible=true;
   const float f=static_cast<float>(prop.timer)/static_cast<float>(kBossReachTicks);
   const float shake=.03f+.09f*f; // it rattles harder the closer the throw is
   pose.x+=std::sin(t*1.9f)*shake; pose.z+=std::cos(t*2.3f)*shake*.6f;
   pose.tilt=std::sin(t*1.3f)*.18f*f; pose.y=.25f*propSmooth((f-.6f)/.4f); // lifts off the floor at the end
   pose.glow=.35f+.65f*f;
   return pose; }
  case PropState::BossFlight: {
   pose.visible=true;
   const float f=std::clamp(static_cast<float>(prop.timer)/static_cast<float>(kBossFlightTicks),0.f,1.f);
   pose.x=prop.x+(prop.tx-prop.x)*f; pose.z=prop.z+(prop.tz-prop.z)*f;
   pose.y=1.6f+3.2f*std::sin(3.14159265f*f)-1.6f*f;
   pose.rotY=t*.25f; pose.tilt=f*6.f; pose.glow=1.f;
   return pose; }
  case PropState::Rolling: {
   pose.visible=true; pose.rotY=headingOf(prop.vx,prop.vz); pose.tilt=static_cast<float>(prop.timer)*.55f; pose.y=.35f;
   return pose; }
  case PropState::Flying: {
   pose.visible=true; pose.rotY=static_cast<float>(prop.timer)*.4f; pose.tilt=static_cast<float>(prop.timer)*.3f;
   pose.y=1.5f+.25f*std::sin(static_cast<float>(prop.timer)*.2f);
   return pose; }
  case PropState::InMove: break;
 }
 // A player's signature move: the prop follows the player through the animation.
 pose.visible=true;
 const int user=std::clamp(prop.user,0,11);
 const auto& p=a.players[static_cast<std::size_t>(user)];
 const auto& spec=kPropMoves[static_cast<std::size_t>(prop.kind)];
 const float f=std::clamp(static_cast<float>(a.props.moveTicks[static_cast<std::size_t>(user)])/static_cast<float>(spec.impactTick),0.f,1.f);
 const float fx=p.facingX,fz=p.facingZ,heading=headingOf(fx,fz);
 pose.rotY=heading;
 switch(prop.kind) {
  case PropKind::Stockpot: { // heave overhead (0..0.75), then slam forward to the splash point
   const float up=propSmooth(f/.75f), slam=propSmooth((f-.75f)/.25f);
   const float reach=.3f+(kStockpotSplashOffset-.3f)*slam;
   pose.x=p.x+fx*reach; pose.z=p.z+fz*reach;
   pose.y=1.75f*up*(1.f-slam); pose.tilt=-.5f*up+1.6f*slam;
   break; }
  case PropKind::Awning: { // torn loose and pulled over toward the boss
   const float fall=propSmooth(f);
   pose.x=prop.x+fx*1.4f*fall; pose.z=prop.z+fz*1.4f*fall;
   pose.tilt=1.45f*fall; pose.y=.15f*std::sin(3.14159265f*f);
   break; }
  case PropKind::SoyBarrel: { // planted, rocked back, then kicked
   pose.x=p.x+fx*.8f; pose.z=p.z+fz*.8f;
   pose.tilt=f<.7f?-.35f*propSmooth(f/.7f):-.35f+1.9f*propSmooth((f-.7f)/.3f); // stands, then tips over into the roll
   pose.y=0.f;
   break; }
  case PropKind::Lantern: { // a wide swinging arc around the player into the boss
   const float sweep=-1.7f+3.4f*propSmooth(f);
   const float ang=heading+sweep;
   pose.x=p.x+std::sin(ang)*1.25f; pose.z=p.z+std::cos(ang)*1.25f;
   pose.y=-.5f+.45f*std::sin(3.14159265f*f); pose.rotY=ang; pose.flame=1.f;
   break; }
  case PropKind::Debris: { // flipped up, spun overhead, launched
   const float lift=propSmooth(f/.6f);
   pose.x=p.x+fx*.4f; pose.z=p.z+fz*.4f;
   pose.y=1.6f*lift; pose.tilt=f*7.f; pose.rotY=heading+f*3.f;
   break; }
 }
 return pose;
}

// Rotates a mesh about the x axis (pitch), before the heading is applied.
inline Mesh pitchMesh(const Mesh& m,float angle) {
 if(angle==0.f) return m;
 Mesh out=m; const float c=std::cos(angle),s=std::sin(angle);
 for(auto& v:out.vertices) {
  const float y=v.y*c-v.z*s,z=v.y*s+v.z*c; v.y=y; v.z=z;
  const float ny=v.ny*c-v.nz*s,nz=v.ny*s+v.nz*c; v.ny=ny; v.nz=nz;
 }
 return out;
}
inline void propPart(Model& m,const Mesh& local,const PropPose& pose,float r,float g,float b,float pivotY=0.f,float rough=.8f,float metal=0.f) {
 // Pitch about the pivot height, then heading, then place in the world.
 Mesh mesh=local;
 if(pose.tilt!=0.f) { for(auto& v:mesh.vertices) v.y-=pivotY; mesh=pitchMesh(mesh,pose.tilt); for(auto& v:mesh.vertices) v.y+=pivotY; }
 mesh=transformMesh(mesh,pose.x,pose.y,pose.z,pose.rotY,pose.scale);
 const float k=pose.glow; // the danger tint pulls every color toward hot red
 r=r+(1.f-r)*k*.85f; g*=1.f-k*.75f; b*=1.f-k*.8f;
 const float u=pose.gold*.7f; // the usable tint pulls toward warm gold
 r+=(1.f-r)*u; g+=(.84f-g)*u; b+=(.3f-b)*u;
 m.parts.push_back(ModelPart{std::move(mesh),r,g,b,rough,metal});
}
inline Mesh at(const Mesh& m,float x,float y,float z,float rotY=0.f) { return transformMesh(m,x,y,z,rotY); }

// The prop's model at its pose. Units: world units, base at y=0.
inline Model buildPropModel(PropKind kind,PropState state,const PropPose& pose) {
 Model m;
 if(!pose.visible) return m;
 if(state==PropState::Burning) { // a collapsed, burning stall: charred canopy, broken posts, live flames
  PropPose flat=pose; flat.tilt=0;
  propPart(m,at(boxMesh(.8f,.06f,.55f),0,.12f,0,.35f),flat,.12f,.07f,.05f);
  propPart(m,at(boxMesh(.07f,.35f,.07f),-.55f,.3f,.2f,.6f),flat,.16f,.1f,.06f);
  propPart(m,at(boxMesh(.07f,.25f,.07f),.5f,.2f,-.25f,-.4f),flat,.16f,.1f,.06f);
  for(int i=0;i<4;++i) {
   const float h=.45f+.35f*std::fabs(std::sin(pose.flame*6.283f+static_cast<float>(i)*1.9f));
   const float ox=-.45f+.3f*static_cast<float>(i), oz=(i%2?.18f:-.15f);
   propPart(m,at(coneMesh(.17f,h,8),ox,.18f+h/2,oz),flat,1.f,.42f+.2f*pose.flame,.08f,.9f);
   propPart(m,at(coneMesh(.08f,h*.6f,6),ox,.18f+h*.3f,oz),flat,1.f,.86f,.35f,.9f);
  }
  return m;
 }
 switch(kind) {
  case PropKind::Stockpot:
   propPart(m,at(cylinderMesh(.42f,.55f,14),0,.275f,0),pose,.58f,.6f,.64f,.3f,.35f,.8f);
   propPart(m,at(cylinderMesh(.46f,.05f,14),0,.55f,0),pose,.7f,.72f,.76f,.3f,.3f,.85f);
   propPart(m,at(cylinderMesh(.39f,.02f,12),0,.53f,0),pose,.72f,.48f,.18f,.3f,.4f,0.f); // broth
   propPart(m,at(boxMesh(.08f,.04f,.05f),.5f,.42f,0),pose,.3f,.3f,.32f,.3f,.4f,.7f);
   propPart(m,at(boxMesh(.08f,.04f,.05f),-.5f,.42f,0),pose,.3f,.3f,.32f,.3f,.4f,.7f);
   break;
  case PropKind::Awning: { // a market stall front: two posts, striped canopy, counter
   propPart(m,at(boxMesh(.05f,.6f,.05f),-.7f,.6f,0),pose,.45f,.3f,.16f);
   propPart(m,at(boxMesh(.05f,.6f,.05f),.7f,.6f,0),pose,.45f,.3f,.16f);
   for(int i=0;i<5;++i) {
    const bool red=i%2==0;
    propPart(m,at(boxMesh(.16f,.03f,.4f),-.64f+.32f*static_cast<float>(i),1.25f,.12f),pose,red?.82f:.94f,red?.14f:.92f,red?.12f:.88f);
   }
   propPart(m,at(boxMesh(.75f,.28f,.22f),0,.28f,.05f),pose,.52f,.36f,.2f);
   break; }
  case PropKind::SoyBarrel: // lies on its side when rolling: pitch handles it
   propPart(m,at(cylinderMesh(.34f,.8f,14),0,.4f,0),pose,.32f,.18f,.09f,.4f);
   propPart(m,at(cylinderMesh(.355f,.05f,14),0,.18f,0),pose,.18f,.18f,.2f,.4f,.5f,.6f);
   propPart(m,at(cylinderMesh(.355f,.05f,14),0,.62f,0),pose,.18f,.18f,.2f,.4f,.5f,.6f);
   propPart(m,at(boxMesh(.2f,.14f,.02f),0,.42f,.34f),pose,.92f,.88f,.78f,.4f); // the soy label
   break;
  case PropKind::Lantern: { // a paper lantern on its pole; it glows warmer as it flickers
   propPart(m,at(boxMesh(.035f,.85f,.035f),0,.85f,0),pose,.3f,.22f,.12f,1.62f); // every lantern part pivots at the lantern (rigid when tilted)
   const float lit=.75f+.25f*pose.flame;
   propPart(m,at(sphereMesh(.28f,7,10),0,1.62f,0),pose,1.f*lit,.3f*lit,.16f*lit,1.62f,.95f);
   propPart(m,at(cylinderMesh(.12f,.06f,8),0,1.92f,0),pose,.15f,.12f,.1f,1.62f);
   propPart(m,at(cylinderMesh(.12f,.06f,8),0,1.32f,0),pose,.15f,.12f,.1f,1.62f);
   propPart(m,at(sphereMesh(.13f,5,8),0,1.62f,0),pose,1.f,.85f,.4f,1.62f,.9f); // the flame inside
   break; }
  case PropKind::Debris: // splintered beams and a scorched slab
   propPart(m,at(boxMesh(.5f,.08f,.12f),0,.12f,0,.4f),pose,.24f,.15f,.09f,.12f);
   propPart(m,at(boxMesh(.38f,.07f,.1f),.05f,.26f,.05f,-.7f),pose,.3f,.2f,.11f,.12f);
   propPart(m,at(boxMesh(.28f,.05f,.26f),-.1f,.06f,-.08f,.2f),pose,.13f,.11f,.1f,.12f);
   break;
 }
 return m;
}
// "This is usable" cues (presentation only): the wake-up wave when a layout is
// set, a gleam every few seconds, and an invitation as a player comes near.
// Gold means usable; the Chicken's red reach overrides it; burning and spent
// props never cue. wakeAge: arena ticks since the layout was set (-1: no wave).
inline constexpr int kPropWakeStagger=5;   // ticks between props in the wave, left to right
inline constexpr int kPropWakeTicks=30;    // each prop's hop and flash
inline constexpr int kPropGleamPeriod=240; // every 4 s at 60 Hz
inline constexpr int kPropGleamTicks=18;
inline constexpr float kPropInviteRange=2.f; // the invitation starts at this multiple of grab reach
struct PropCue {
 float wake{-1.f};    // 0..1 through this prop's wave beat; -1 outside it
 float hop{},gold{},gleam{},invite{};
 float leanX{},leanZ{}; // unit direction toward the nearest inviting player
};
inline float propTopHeight(PropKind kind) {
 switch(kind) { case PropKind::Stockpot: return .62f; case PropKind::Awning: return 1.32f; case PropKind::SoyBarrel: return .86f; case PropKind::Lantern: return 1.98f; default: return .34f; }
}
inline PropCue propCue(const Arena& a,int k,int wakeAge) {
 PropCue cue;
 const auto& prop=a.props.props[static_cast<std::size_t>(k)];
 if(prop.state!=PropState::Idle) return cue;
 if(wakeAge>=0) { // rank left to right among the usable props (index breaks ties)
  int rank=0;
  for(int j=0;j<kArenaPropMax;++j) {
   const auto& o=a.props.props[static_cast<std::size_t>(j)];
   if(j!=k && o.state==PropState::Idle && (o.x<prop.x || (o.x==prop.x && j<k))) ++rank;
  }
  const int local=wakeAge-rank*kPropWakeStagger;
  if(local>=0 && local<kPropWakeTicks) {
   cue.wake=static_cast<float>(local)/static_cast<float>(kPropWakeTicks);
   cue.hop=.32f*std::sin(3.14159265f*cue.wake);
   cue.gold=1.f-cue.wake;
  }
 }
 const int phase=(static_cast<int>(a.ticks%kPropGleamPeriod)+kPropGleamPeriod-(k*67)%kPropGleamPeriod)%kPropGleamPeriod;
 if(phase<kPropGleamTicks) cue.gleam=std::sin(3.14159265f*static_cast<float>(phase)/static_cast<float>(kPropGleamTicks));
 const float reach=kPropMoves[static_cast<std::size_t>(prop.kind)].reach;
 float best=-1.f;
 for(int i=0;i<12;++i) {
  const auto& p=a.players[static_cast<std::size_t>(i)];
  if(!p.present || !p.connected || p.health<=0 || a.props.moveProp[static_cast<std::size_t>(i)]>=0) continue;
  const float d=std::sqrt(propDistance2(p.x,p.z,prop.x,prop.z));
  const float inv=propSmooth((kPropInviteRange*reach-d)/((kPropInviteRange-1.f)*reach));
  if(inv>best) { best=inv; cue.invite=inv; if(d>1e-4f) { cue.leanX=(p.x-prop.x)/d; cue.leanZ=(p.z-prop.z)/d; } else { cue.leanX=cue.leanZ=0.f; } }
 }
 cue.gold=std::max({cue.gold,.55f*cue.gleam,.35f*cue.invite});
 return cue;
}
inline void applyPropCue(const Arena& a,const PropCue& cue,PropPose& pose) {
 if(!pose.visible) return;
 const float t=static_cast<float>(a.ticks);
 pose.y+=cue.hop;
 pose.x+=cue.leanX*.06f*cue.invite; pose.z+=cue.leanZ*.06f*cue.invite; // it leans toward you
 pose.tilt+=std::sin(t*.32f)*.07f*cue.invite; // and rocks, asking to be grabbed
 pose.gold=std::max(pose.gold,cue.gold);
}
// Every prop's pose and model for this frame, built index by index (so a
// JobPool can run the loop body in parallel: index k writes only slot k).
inline void buildPropSlot(const Arena& a,int k,PropPose& pose,Model& model,int wakeAge=-1,PropCue* cueOut=nullptr) {
 pose=propPose(a,k);
 const PropCue cue=propCue(a,k,wakeAge);
 applyPropCue(a,cue,pose);
 if(cueOut) *cueOut=cue;
 const auto& prop=a.props.props[static_cast<std::size_t>(k)];
 model=buildPropModel(prop.kind,prop.state,pose);
}
}
