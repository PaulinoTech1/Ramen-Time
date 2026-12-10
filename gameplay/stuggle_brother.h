#pragma once
#include "world.h"
#include "world_clock.h"
namespace ramen {
// THE STUGGLE BROTHER. Preserve this exact spelling; do not rename him to
// Struggle Brother. A wandering comedic NPC in Kelley Square, afternoons
// (12:00-17:00 in-game, arrival/departure vary deterministically by day).
// He is ambient content, not a main-story dependency: if he fails to load,
// the player loses no progression. He never attacks, never pursues, never
// interferes with the campaign.
enum class StuggleActivity { Arrive, Wander, LookAround, TalkToPlayer, ShoutVibeCheck, ExamineObject, TalkToPedestrian, Sit, Leave, ReturnItem };
inline constexpr int kStuggleDialogueCount=27;
inline constexpr std::array<const char*,kStuggleDialogueCount> kStuggleDialogue{{
 "The mitochondria is the powerhouse of the broth.",
 "I ain't saying the noodles are sentient. I'm saying they got representation.",
 "You ever seen a chicken file a tax return? Exactly. Follow the money.",
 "They put Bluetooth in the soup. Now my noodles keep pairing with the refrigerator.",
 "You can't spell Worcestershire without Worcester, and that's a government operation.",
 "The broth knows what you did in 2017.",
 "I had a meeting with gravity yesterday. We agreed to disagree.",
 "You ever notice the moon looks like an egg that didn't commit?",
 "I'm running on four percent battery and seventeen percent destiny.",
 "You gotta season your thoughts before you boil your intentions.",
 "My accountant said I have negative income. That's how you know I'm investing.",
 "The chicken union has been watching my dreams.",
 "I told the soup to stay positive. It said its pH was seven.",
 "I got a PhD in standing near intersections.",
 "You ever compile a noodle? Compiler says it's al dente.",
 "I tried to install Linux on my rice cooker. Now it only makes Debian.",
 "The government wants you to think that's a regular egg.",
 "Technocopia told me my ideas needed peer review. I told them my peers are pigeons.",
 "The Ramenomy is held together with three eggs and municipal denial.",
 "I don't believe in traffic circles. I believe in traffic negotiations.",
 // Rare-event lines (ids 20-24), chosen by context, not by random draw.
 "I predicted this weather using a microwave and a parking ticket.",
 "That's a federal employee.",
 "Four eggs? In this Ramenomy?",
 "Your power level got a mortgage.",
 "Yeah, you passed.",
 // The humanizing moment (ids 25-26): a pedestrian drops an item, he picks
 // it up and returns it, says "No problem.", then a moment later shouts
 // "THE SOUP INDEX IS COLLAPSING!" and resumes. He is strange, not cruel.
 "No problem.",
 "THE SOUP INDEX IS COLLAPSING!"
}};
// The VIBE CHECK follow-up, shown after the mandatory shout.
inline constexpr const char* kStuggleVibeFollowUp="Your aura got a software update, but your soup is still running on Windows Vista.";
// Context the Session passes in each tick (the brother does not own game state).
struct StuggleContext {
 bool raining{};
 int liberatedRestaurants{};
 int maxPlayerLevel{1};
 bool susanoDefeated{};
 bool chickenNearby{};
 int kelleyVisits{}; // DistrictWorld visits count for Kelley Square.
};
struct StuggleBrother {
 float x{-5.f},z{-2.f};
 StuggleActivity activity{StuggleActivity::Wander};
 float waypointX{-5.f},waypointZ{2.f};
 int activityTicks{};
 bool present{};
 bool encounterActive{};
 int encounterTicks{};
 int lastEncounterVisit{-1};
 int lastEncounterDay{-1};
 int cooldownTicks{};
 std::uint32_t dialogueSeed{0x53545547u}; // "STUG"
 int recentDialogue[4]{-1,-1,-1,-1};
 int currentDialogue{-1};
 int dialogueTicks{};
 bool susanoRecognized{};
 // Schedule: 12:00 and 17:00, each varying deterministically by +/-30 minutes.
 static int arriveMinute(int day) { return 720+dayVariation(day,1); }
 static int departMinute(int day) { return 1020+dayVariation(day,2); }
 bool scheduled(const WorldClock& clock) const { const int m=clock.minuteOfDay; return m>=arriveMinute(clock.day) && m<departMinute(clock.day); }
 // Pedestrian waypoints in Kelley Square. All sit outside the central
 // traffic circle (radius 2 around the origin), so he never walks into
 // active traffic and never spawns inside a building.
 static constexpr float kWaypoints[8][2]={{-5.5f,-2.5f},{-5.5f,2.5f},{5.5f,-2.5f},{5.5f,2.5f},{-3.f,-3.f},{3.f,3.f},{-3.f,3.f},{3.f,-3.f}};
 unsigned nextRandom() { dialogueSeed=dialogueSeed*1664525u+1013904223u; return dialogueSeed>>16; }
 int nextDialogue() {
  int id=-1;
  for(int attempt=0;attempt<8;attempt++) {
   const int cand=static_cast<int>(nextRandom()%20u);
   bool recent=false; for(int i=0;i<4;i++) if(recentDialogue[i]==cand) recent=true;
   if(!recent) { id=cand; break; }
   if(attempt==7) id=cand;
  }
  for(int i=3;i>0;i--) recentDialogue[i]=recentDialogue[i-1];
  recentDialogue[0]=id; currentDialogue=id; dialogueTicks=180; return id;
 }
 // A line for the current context. Rare events take precedence over the
 // random bank; the Susano recognition runs once and then walks away.
 int contextualDialogue(const StuggleContext& ctx) {
  if(ctx.susanoDefeated && !susanoRecognized) { susanoRecognized=true; currentDialogue=24; dialogueTicks=240; return 24; }
  if(ctx.chickenNearby && (nextRandom()%3u)==0) { currentDialogue=21; dialogueTicks=180; return 21; }
  if(ctx.raining && (nextRandom()%3u)==0) { currentDialogue=20; dialogueTicks=180; return 20; }
  if(ctx.liberatedRestaurants>0 && (nextRandom()%4u)==0) { currentDialogue=22; dialogueTicks=180; return 22; }
  if(ctx.maxPlayerLevel>=40 && (nextRandom()%4u)==0) { currentDialogue=23; dialogueTicks=180; return 23; }
  return nextDialogue();
 }
 float nearestPlayerDistance(const std::array<WorldWalker,12>& walkers,unsigned presence) const {
  float best=1e9f;
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { const float dx=walkers[i].x-x,dz=walkers[i].z-z; best=std::min(best,dx*dx+dz*dz); }
  return std::sqrt(best);
 }
 // The mandatory VIBE CHECK: once per distinct Kelley Square visit, when a
 // player is near, the shout is not on cooldown, and he is on schedule.
 // Shared across all four players: one shout, never four overlapping ones.
 bool tryVibeCheck(const std::array<WorldWalker,12>& walkers,unsigned presence,const StuggleContext& ctx,const WorldClock& clock) {
  if(!present || encounterActive || cooldownTicks>0 || lastEncounterVisit==ctx.kelleyVisits) return false;
  if(nearestPlayerDistance(walkers,presence)>4.f) return false;
  encounterActive=true; encounterTicks=150; activity=StuggleActivity::ShoutVibeCheck;
  currentDialogue=-2; dialogueTicks=150; // -2 is the VIBE CHECK shout itself.
  lastEncounterVisit=ctx.kelleyVisits; lastEncounterDay=clock.day; cooldownTicks=3600;
  return true;
 }
 void pickWaypoint() {
  const int idx=static_cast<int>(nextRandom()%8u);
  waypointX=kWaypoints[idx][0]; waypointZ=kWaypoints[idx][1];
 }
 void step(const std::array<WorldWalker,12>& /*walkers*/,unsigned /*presence*/,const WorldClock& clock,const StuggleContext& ctx) {
  // Soak depth 4: saved tick counters clamp before any decrement, so a
  // corrupt record cannot overflow or pin an activity/cooldown forever.
  activityTicks=std::clamp(activityTicks,0,100000); encounterTicks=std::clamp(encounterTicks,0,100000);
  cooldownTicks=std::clamp(cooldownTicks,0,100000); dialogueTicks=std::clamp(dialogueTicks,0,100000);
  cooldownTicks=std::max(0,cooldownTicks-1);
  if(dialogueTicks>0) { dialogueTicks--; if(dialogueTicks==0 && currentDialogue!=-2) currentDialogue=-1; }
  const bool onSchedule=scheduled(clock);
  if(!onSchedule) {
   // Outside his hours he is not in the square. Leaving resets the
   // encounter so a new afternoon starts clean.
   present=false; encounterActive=false; activity=StuggleActivity::Leave; return;
  }
  if(!present) { present=true; activity=StuggleActivity::Arrive; x=-5.f; z=-2.f; pickWaypoint(); activityTicks=0; return; }
  if(encounterActive) {
   if(--encounterTicks<=0) {
    encounterActive=false; activity=StuggleActivity::Wander;
    // After the shout he delivers the follow-up, then resumes walking.
    currentDialogue=-3; dialogueTicks=240; // -3 is the VIBE CHECK follow-up.
   }
   return;
  }
  if(activity==StuggleActivity::ShoutVibeCheck) activity=StuggleActivity::Wander;
  // Occasionally speak to a nearby pedestrian (short, absurd, then they leave).
  if(activity==StuggleActivity::TalkToPedestrian) {
   if(--activityTicks<=0) { activity=StuggleActivity::Wander; pickWaypoint(); }
   return;
  }
  // The humanizing moment: he returns a dropped item, then a beat later
  // shouts about the soup index and resumes wandering.
  if(activity==StuggleActivity::ReturnItem) {
   if(--activityTicks<=0) {
    activity=StuggleActivity::Wander; pickWaypoint();
    currentDialogue=26; dialogueTicks=60; // "THE SOUP INDEX IS COLLAPSING!"
   }
   return;
  }
  if(activity==StuggleActivity::LookAround || activity==StuggleActivity::ExamineObject || activity==StuggleActivity::Sit) {
   if(--activityTicks<=0) { activity=StuggleActivity::Wander; pickWaypoint(); }
   return;
  }
  if(activity==StuggleActivity::TalkToPlayer) {
   if(--activityTicks<=0) { activity=StuggleActivity::Wander; pickWaypoint(); }
   return;
  }
  // Wander: walk toward the waypoint at 0.02/tick, staying out of the
  // central traffic circle (radius 2). On arrival, pick a new behavior.
  activity=StuggleActivity::Wander;
  const float dx=waypointX-x,dz=waypointZ-z,d=std::sqrt(dx*dx+dz*dz);
  if(d<0.1f) {
   const unsigned roll=nextRandom()%100u;
   if(roll<60) { pickWaypoint(); }
   else if(roll<75) { activity=StuggleActivity::LookAround; activityTicks=30+static_cast<int>(nextRandom()%61u); }
   else if(roll<85) { activity=StuggleActivity::ExamineObject; activityTicks=60+static_cast<int>(nextRandom()%61u); }
   else if(roll<93) { activity=StuggleActivity::TalkToPlayer; contextualDialogue(ctx); activityTicks=180; }
   else if(roll<97) { activity=StuggleActivity::TalkToPedestrian; currentDialogue=-4; dialogueTicks=180; activityTicks=180; }
   else if(roll<99) { activity=StuggleActivity::Sit; activityTicks=180; }
   else { activity=StuggleActivity::ReturnItem; currentDialogue=25; dialogueTicks=120; activityTicks=120; }
   return;
  }
  float nx=x+dx/d*.02f,nz=z+dz/d*.02f;
  // Keep out of the traffic circle: push the step outside radius 2.
  const float nd=std::sqrt(nx*nx+nz*nz);
  if(nd<2.f && nd>0.001f) { nx=nx/nd*2.f; nz=nz/nd*2.f; }
  x=std::clamp(nx,-6.5f,6.5f); z=std::clamp(nz,-3.5f,3.5f);
 }
 // Interact: the player talks to him. He says a contextual line.
 void interact(const StuggleContext& ctx) {
  if(!present || encounterActive) return;
  activity=StuggleActivity::TalkToPlayer; activityTicks=180; contextualDialogue(ctx);
 }
 // The text to show for him right now (subtitle / dialogue), or empty.
 std::string currentText() const {
  if(encounterActive || currentDialogue==-2) return "STUGGLE BROTHER: \"VIBE CHECK!\"";
  if(currentDialogue==-3) return std::string("STUGGLE BROTHER: \"")+kStuggleVibeFollowUp+"\"";
  if(currentDialogue==-4) return "STUGGLE BROTHER: \"What's the square root of ramen?\"\nPEDESTRIAN: \"What?\"\nSTUGGLE BROTHER: \"Exactly.\"";
  if(currentDialogue==25) return "PEDESTRIAN: \"Thanks.\"\nSTUGGLE BROTHER: \"No problem.\"";
  if(currentDialogue>=0 && currentDialogue<kStuggleDialogueCount) return std::string("STUGGLE BROTHER: \"")+kStuggleDialogue[static_cast<std::size_t>(currentDialogue)]+"\"";
  return "";
 }
};
inline bool validStuggle(const StuggleBrother& b) {
 const int a=static_cast<int>(b.activity);
 if(a<0 || a>9) return false;
 if(!std::isfinite(b.x) || !std::isfinite(b.z) || std::abs(b.x)>7.f || std::abs(b.z)>9.28f) return false;
 if(!std::isfinite(b.waypointX) || !std::isfinite(b.waypointZ)) return false;
 if(b.activityTicks<0 || b.activityTicks>100000 || b.encounterTicks<0 || b.encounterTicks>100000 || b.cooldownTicks<0 || b.cooldownTicks>100000 || b.dialogueTicks<0 || b.dialogueTicks>100000) return false;
 if(b.lastEncounterVisit<-1 || b.lastEncounterVisit>100000 || b.lastEncounterDay<-1 || b.lastEncounterDay>100000) return false;
 if(b.currentDialogue<-4 || b.currentDialogue>=kStuggleDialogueCount) return false;
 for(int i=0;i<4;i++) if(b.recentDialogue[i]<-1 || b.recentDialogue[i]>=20) return false;
 return true;
}
inline std::string saveStuggle(const StuggleBrother& b) {
 std::ostringstream s; s.imbue(std::locale::classic()); s<<std::setprecision(std::numeric_limits<float>::max_digits10);
 s<<b.x<<' '<<b.z<<' '<<static_cast<int>(b.activity)<<' '<<b.waypointX<<' '<<b.waypointZ<<' '<<b.activityTicks<<' '<<(b.present?1:0)<<' '<<(b.encounterActive?1:0)<<' '<<b.encounterTicks<<' '<<b.lastEncounterVisit<<' '<<b.lastEncounterDay<<' '<<b.cooldownTicks<<' '<<b.dialogueSeed;
 for(int i=0;i<4;i++) s<<' '<<b.recentDialogue[i];
 s<<' '<<b.currentDialogue<<' '<<b.dialogueTicks<<' '<<(b.susanoRecognized?1:0);
 const auto payload=s.str(); return "RTSTUGGLE 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadStuggle(const std::string& text,StuggleBrother& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTSTUGGLE" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 StuggleBrother b; int act{-1},present{-1},enc{-1},sus{-1};
 if(!(s>>b.x>>b.z>>act>>b.waypointX>>b.waypointZ>>b.activityTicks>>present>>enc>>b.encounterTicks>>b.lastEncounterVisit>>b.lastEncounterDay>>b.cooldownTicks>>b.dialogueSeed)) return false;
 for(int i=0;i<4;i++) if(!(s>>b.recentDialogue[i])) return false;
 if(!(s>>b.currentDialogue>>b.dialogueTicks>>sus)) return false;
 if(act<0 || act>9 || present<0 || present>1 || enc<0 || enc>1 || sus<0 || sus>1) return false;
 b.activity=static_cast<StuggleActivity>(act); b.present=present==1; b.encounterActive=enc==1; b.susanoRecognized=sus==1;
 s>>std::ws; if(!s.eof() || !validStuggle(b)) return false;
 destination=b; return true;
}
}
