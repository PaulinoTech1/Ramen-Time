// Cinematic definitions: the data-driven registry of interactive boss
// cutscenes (Cinematic Combat and Visual Overhaul, Sections 6-10).
// A cinematic is a named sequence of QTE prompts with a camera timeline
// and success/failure/completion events. The registry is plain C++ data
// (no YAML parser: the game already represents data this way, e.g.
// kBossDefs). The runner is QteSequence (gameplay/qte.h); this file only
// defines WHAT plays, never how input resolves.
// Only the Golden Chicken's three cinematics and the six regional-boss
// intros are runnable today. The Susano cinematics (M18) are registry
// DATA ONLY: the Susano fight exists (M13), so the registry gains its
// entrance, its four stage-transition beats, and its defeat beat, but no
// Session code triggers them yet. The entrance carries the pre-wiring id
// "susano_entrance" (not "susano_chicken_intro") so regionalIntroDef
// keeps returning null and the fight still starts directly; the wiring
// milestone renames it and updates the Susano suites. The framework
// already supports five-prompt sequences (proven by qte_tests), so the
// five Susano stages need data, not a new runner.
#pragma once
#include <array>
#include <cstdio>
#include <cstring>
#include <string>
#include "boss_registry.h"
#include "qte.h"
namespace ramen {
// A camera pose: position, look target, and zoom. The renderer (M5/M6)
// turns poses into the actual view; the timeline math here is pure and
// host-testable. The default pose is calibrated against native.cpp's
// fixed oblique camera in M5; until then it is the neutral gameplay view.
struct CameraPose { float x{}, y{8.f}, z{12.f}, tx{}, ty{}, tz{}, zoom{1.f}; };
struct CameraKeyframe { CameraPose pose; int durationTicks{60}; };
struct CameraTimeline { const char* id; CameraKeyframe keys[4]{}; int keyCount{}; }; // plain C array: the boss registry's table pattern
inline const CameraTimeline* cameraTimelineById(const CameraTimeline* timelines,int count,const char* id) {
 for(int i=0;i<count;i++) if(std::strcmp(timelines[static_cast<std::size_t>(i)].id,id)==0) return &timelines[static_cast<std::size_t>(i)];
 return nullptr;
}
// Interpolate a timeline at a tick: linear blend between the surrounding
// keyframes, clamped to the timeline's end. A one-key timeline holds its
// pose; an empty timeline returns the neutral gameplay pose.
inline CameraPose cameraAt(const CameraTimeline& tl,int tick) {
 if(tl.keyCount<=0) return CameraPose{};
 if(tl.keyCount==1 || tick<=0) return tl.keys[0].pose;
 int t=tick;
 for(int i=0;i<tl.keyCount-1;i++) {
  const int d=tl.keys[static_cast<std::size_t>(i)].durationTicks;
  if(t<d) {
   const float f=static_cast<float>(t)/static_cast<float>(d);
   const auto& a=tl.keys[static_cast<std::size_t>(i)].pose;
   const auto& b=tl.keys[static_cast<std::size_t>(i+1)].pose;
   return CameraPose{a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f,a.z+(b.z-a.z)*f,a.tx+(b.tx-a.tx)*f,a.ty+(b.ty-a.ty)*f,a.tz+(b.tz-a.tz)*f,a.zoom+(b.zoom-a.zoom)*f};
  }
  t-=d;
 }
 return tl.keys[static_cast<std::size_t>(tl.keyCount-1)].pose;
}
inline int cameraTimelineTotalTicks(const CameraTimeline& tl) {
 int total=0; for(int i=0;i<tl.keyCount;i++) total+=tl.keys[static_cast<std::size_t>(i)].durationTicks; return total;
}
struct CinematicDef {
 const char* id;
 const char* bossId; // a stable boss id from the boss registry (e.g. "golden_chicken", "kettle_warden")
 const char* trigger; // "opening_entrance", "phase_1_to_2", "phase_2_to_3", "phase_3_to_4", "phase_4_to_5", "regional_entrance", "defeat"
 const char* cameraTimeline;
 QtePrompt prompts[5]{}; // plain C array: the boss registry's table pattern
 int promptCount{};
 const char* successEvent;
 const char* failureEvent;
 const char* completionEvent;
 bool lethalOnFailure{}; // failure can kill (false for the tutorial Fourth Egg and for regional intros)
};
// Camera timelines for the Golden Chicken cinematics, the shared
// regional-boss intro reveal, and the Susano cinematics (M18). Poses are
// relative to the arena: the boss starts at (0,-2), players south.
inline constexpr std::array<CameraTimeline,6> kCameraTimelines{{
 {"fourth_egg_reveal",{{CameraPose{0,8,12,0,0,0,1},60},{CameraPose{0,5,6,0,1,-2,1.4f},60},{CameraPose{0,6,9,0,0,-1,1.1f},60}},3},
 {"phoenix_reveal",{{CameraPose{0,8,12,0,0,0,1},60},{CameraPose{6,4,4,0,1,-2,1.3f},60},{CameraPose{-6,4,4,0,1,-2,1.3f},60},{CameraPose{0,8,12,0,0,0,1},60}},4},
 {"poltriumph_rebound",{{CameraPose{0,8,12,0,0,0,1},45},{CameraPose{0,3,2,0,2,-2,1.6f},45},{CameraPose{0,8,12,0,0,0,1},45}},3},
 {"regional_reveal",{{CameraPose{0,8,12,0,0,0,1},60},{CameraPose{0,5,6,0,1,-2,1.4f},60},{CameraPose{0,6,9,0,0,-1,1.1f},60}},3},
 {"susano_reveal",{{CameraPose{0,8,12,0,0,0,1},60},{CameraPose{0,4,5,0,1,-2,1.5f},60},{CameraPose{6,5,5,0,1,-2,1.3f},60},{CameraPose{0,8,12,0,0,0,1},60}},4},
 {"susano_fifth_bowl",{{CameraPose{0,5,6,0,1,-2,1.4f},60},{CameraPose{0,8,12,0,0,0,1},90},{CameraPose{0,12,16,0,0,-2,0.9f},90}},3},
}};
inline constexpr std::array<CinematicDef,27> kCinematicDefs{{
 // THE FOURTH EGG (Section 6): the opening entrance. Every present
 // player dodges independently; failure is 20 damage, never lethal (the
 // tutorial rule). Window 78 ticks (1.3 s, Standard; +30% by Boss
 // device verdict 2026-11-15, as are all windows in this table).
 {"fourth_egg","golden_chicken","opening_entrance","fourth_egg_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "fourth_egg_escape","fourth_egg_strike","begin_opening_combat",false},
 // THE PHOENIX AWAKENS (Section 7): phase 1 -> 2. Two sequential
 // prompts: dodge the expanding ring (94 ticks, 1.57 s), then confirm
 // against the follow-up strike (74 ticks, 1.23 s). The second failure
 // may be lethal at advanced difficulty: the ring itself is the existing
 // transition-ring mechanic (damage 30), and the QTE gates it rather
 // than duplicating it (M15 wires the ring exemption).
 {"phoenix_awakening","golden_chicken","phase_1_to_2","phoenix_reveal",
  {{QteAction::Dodge,-1,94,0,false},{QteAction::Confirm,-1,74,0,false}},2,
  "phoenix_escape","phoenix_strike","begin_phoenix_combat",true},
 // SOMETHING HAS GONE VERY WRONG (Section 8): phase 2 -> 3. Poltriumph
 // ricochets toward one player; that player dodges. The target is
 // chosen at runtime (the ricochet target), so the prompt carries
 // runtimeTarget and the caller sets targetPlayer before begin().
 // Failure can defeat an unprotected character at higher difficulty.
 // M4 rescue: if the target fails, a second present player (named by the
 // caller via setRescuePlayer) gets a 59-tick Confirm prompt to interrupt
 // the boss; a successful rescue mitigates the failure to non-lethal.
 // Reachable only with stopOnMiss=false; Session starts poltriumph with stopOnMiss=true, so the rescue is unreachable in production.
 {"poltriumph","golden_chicken","phase_2_to_3","poltriumph_rebound",
  {{QteAction::Dodge,-1,78,0,true},{QteAction::Confirm,-1,59,0,false,true}},2,
  "poltriumph_crash","poltriumph_impact","begin_poltriumph_combat",true},
 // REGIONAL INTROS (M17): one entrance cinematic per playable regional
 // boss. Every present player dodges independently (group Dodge, 78
 // ticks, Standard); failure is 20 damage, never lethal (the tutorial
 // rule, same as the Fourth Egg). The bossId is the boss registry id, so
 // the Session can look the def up by the boss it is fighting. All six
 // share the regional_reveal timeline.
 {"kettle_warden_intro","kettle_warden","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "kettle_warden_escape","kettle_warden_strike","begin_kettle_warden_combat",false},
 {"census_hen_intro","census_hen","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "census_hen_escape","census_hen_strike","begin_census_hen_combat",false},
 {"glassbeak_intro","glassbeak","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "glassbeak_escape","glassbeak_strike","begin_glassbeak_combat",false},
 {"rail_conductor_intro","rail_conductor","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "rail_conductor_escape","rail_conductor_strike","begin_rail_conductor_combat",false},
 {"brine_matriarch_intro","brine_matriarch","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "brine_matriarch_escape","brine_matriarch_strike","begin_brine_matriarch_combat",false},
 {"chalk_comb_intro","chalk_comb","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "chalk_comb_escape","chalk_comb_strike","begin_chalk_comb_combat",false},
 {"lattice_bantam_intro","lattice_bantam","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "lattice_bantam_escape","lattice_bantam_strike","begin_lattice_bantam_combat",false},
 {"blizzard_broody_intro","blizzard_broody","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "blizzard_broody_escape","blizzard_broody_strike","begin_blizzard_broody_combat",false},
 {"orchard_hen_intro","orchard_hen","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "orchard_hen_escape","orchard_hen_strike","begin_orchard_hen_combat",false},
 {"chimney_rooster_intro","chimney_rooster","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "chimney_rooster_escape","chimney_rooster_strike","begin_chimney_rooster_combat",false},
 {"bellringer_intro","bellringer","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "bellringer_escape","bellringer_strike","begin_bellringer_combat",false},
 {"archivist_chick_intro","archivist_chick","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "archivist_chick_escape","archivist_chick_strike","begin_archivist_chick_combat",false},
 {"broth_broker_intro","broth_broker","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "broth_broker_escape","broth_broker_strike","begin_broth_broker_combat",false},
 {"lantern_fowl_intro","lantern_fowl","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "lantern_fowl_escape","lantern_fowl_strike","begin_lantern_fowl_combat",false},
 {"chashu_emperor_intro","chashu_emperor","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "chashu_emperor_escape","chashu_emperor_strike","begin_chashu_emperor_combat",false},
 {"tonkotsu_titan_intro","tonkotsu_titan","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "tonkotsu_titan_escape","tonkotsu_titan_strike","begin_tonkotsu_titan_combat",false},
 {"truffle_tyrant_intro","truffle_tyrant","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "truffle_tyrant_escape","truffle_tyrant_strike","begin_truffle_tyrant_combat",false},
 // The final Golden Chicken rematch (Susano M9): the same regional
 // entrance as the other regional bosses, so the rematch opens with the
 // intro QTE and the tutorial damage rule (20, never lethal).
 {"golden_chicken_intro","golden_chicken","regional_entrance","regional_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "golden_chicken_escape","golden_chicken_strike","begin_golden_chicken_combat",false},
 // SUSANO CINEMATICS (M18): the secret superboss fight exists (M13),
 // so the registry gains its entrance, its four stage-transition beats,
 // and its defeat beat. All six are DATA ONLY: no Session code triggers
 // them yet. The entrance carries the pre-wiring id "susano_entrance"
 // (not "susano_chicken_intro") so regionalIntroDef keeps returning
 // null and the fight still starts directly; the wiring milestone
 // renames it to susano_chicken_intro and updates the Susano suites.
 // The four transition beats and the defeat beat have no Session lookup
 // at all. Transitions mirror the Golden Chicken phase pattern (the
 // Phoenix two-prompt shape, the Poltriumph targeted + rescue shape);
 // windows stay in the 39..156 tick legal band and tighten as the
 // stages escalate. Stage names are the registry names in
 // gameplay/bosses/susano_chicken.h.
 // The entrance: a group Dodge, 78 ticks, Standard, never lethal (the
 // tutorial rule, same as every other regional intro).
 {"susano_entrance","susano_chicken","regional_entrance","susano_reveal",
  {{QteAction::Dodge,-1,78,0,false}},1,
  "susano_entrance_escape","susano_entrance_strike","begin_susano_chicken_combat",false},
 // Stage 1 -> 2, The Skeletal Oath -> The Armored Court.
 {"susano_oath_to_court","susano_chicken","phase_1_to_2","susano_reveal",
  {{QteAction::Dodge,-1,94,0,false},{QteAction::Confirm,-1,74,0,false}},2,
  "susano_oath_escape","susano_oath_strike","begin_armored_court_combat",true},
 // Stage 2 -> 3, The Armored Court -> The Examiner. The Armored Court
 // grabs: the first prompt targets the grabbed player at runtime, and
 // a second present player may rescue with a 59-tick Confirm (M4).
 {"susano_court_to_examiner","susano_chicken","phase_2_to_3","susano_reveal",
  {{QteAction::Dodge,-1,78,0,true},{QteAction::Confirm,-1,59,0,false,true}},2,
  "susano_court_escape","susano_court_strike","begin_examiner_combat",true},
 // Stage 3 -> 4, The Examiner -> The City Inside the Armor.
 {"susano_examiner_to_city","susano_chicken","phase_3_to_4","susano_reveal",
  {{QteAction::Dodge,-1,86,0,false},{QteAction::Confirm,-1,66,0,false}},2,
  "susano_examiner_escape","susano_examiner_strike","begin_city_combat",true},
 // Stage 4 -> 5, The City Inside the Armor -> The Unbroken Fifth.
 // The verdict: three prompts, the tightest windows of the fight.
 {"susano_city_to_fifth","susano_chicken","phase_4_to_5","susano_reveal",
  {{QteAction::Dodge,-1,78,0,false},{QteAction::Confirm,-1,70,0,false},{QteAction::Dodge,-1,62,0,false}},3,
  "susano_city_escape","susano_city_strike","begin_unbroken_fifth_combat",true},
 // THE FIFTH BOWL: the defeat beat. The fight is over, so the beat is
 // never lethal: one Confirm accepts the crownless bowl. The ending
 // line itself lives in Session::recordSusanoVictory (the ambient
 // banner), not in this def: "YOU HAVE DEFEATED THE CHICKEN THAT WAS
 // NOT SUPPOSED TO LOSE."
 {"susano_fifth_bowl","susano_chicken","defeat","susano_fifth_bowl",
  {{QteAction::Confirm,-1,78,0,false}},1,
  "susano_fifth_bowl_accepted","susano_fifth_bowl_refused","begin_fifth_bowl",false},
}};
inline const CinematicDef* cinematicDefById(const char* id) {
 for(const auto& d:kCinematicDefs) if(std::strcmp(d.id,id)==0) return &d;
 return nullptr;
}
// The entrance-intro def for a regional boss (e.g. "kettle_warden_intro"),
// or nullptr when that boss has no intro. Susano's entrance def is the
// pre-wiring id "susano_entrance", so this still returns null for Susano
// until the wiring milestone renames it to "susano_chicken_intro";
// the Golden Chicken's intro is its final-rematch entrance.
inline const CinematicDef* regionalIntroDef(BossId id) {
 const auto* b=bossDef(id);
 if(b==nullptr) return nullptr;
 const std::string introId=std::string(b->idStr)+"_intro";
 return cinematicDefById(introId.c_str());
}
// Display text for the active cinematic, for the Java HUD (Section 4).
// Three lines: TITLE / ACTION / SECONDS. Mash prompts add a fourth line
// with per-player press counts ("P1 7/12 P2 3/12"): a mash prompt without
// visible progress is unfair. The ACTION is the QTE action
// name; the Java HUD maps it to the player's configured button label, so
// a remapped controller shows its own button. During PromptPreparation
// the seconds show the full window (the deadline has not started yet);
// during AwaitingInput they count down; during ResultAnimation the third
// line names the outcome instead. Empty when no cinematic prompt is
// visible.
inline std::string cinematicDisplay(const QteSequence& q,const CinematicDef& def) {
 if(!q.active() || !q.promptVisible()) return "";
 const char* title="THE GOLDEN CHICKEN IS ABOUT TO STRIKE";
 if(std::strcmp(def.id,"phoenix_awakening")==0) title="PHOENIX FLOWER";
 else if(std::strcmp(def.id,"poltriumph")==0) title="POLTRIUMPH";
 else if(std::strcmp(def.id,"kettle_warden_intro")==0) title="THE KETTLE WARDEN STIRS";
 else if(std::strcmp(def.id,"census_hen_intro")==0) title="THE CENSUS HEN AUDITS";
 else if(std::strcmp(def.id,"glassbeak_intro")==0) title="GLASSBEAK REFRACTS";
 else if(std::strcmp(def.id,"rail_conductor_intro")==0) title="THE RAIL CONDUCTOR CHECKS THE TIMETABLE";
 else if(std::strcmp(def.id,"brine_matriarch_intro")==0) title="THE BRINE MATRIARCH TESTS THE BROTH";
 else if(std::strcmp(def.id,"chalk_comb_intro")==0) title="THE CHALK COMB DIVIDES BY ZERO";
 else if(std::strcmp(def.id,"lattice_bantam_intro")==0) title="THE LATTICE BANTAM CHECKS THE LOAD PATH";
 else if(std::strcmp(def.id,"blizzard_broody_intro")==0) title="THE BLIZZARD BROODY BRINGS THE WHITEOUT";
 else if(std::strcmp(def.id,"orchard_hen_intro")==0) title="THE ORCHARD HEN KEEPS THE LEDGER";
 else if(std::strcmp(def.id,"chimney_rooster_intro")==0) title="THE CHIMNEY ROOSTER FANS THE SOOT";
 else if(std::strcmp(def.id,"bellringer_intro")==0) title="THE BELLRINGER RETURNS THE ECHO";
 else if(std::strcmp(def.id,"archivist_chick_intro")==0) title="THE ARCHIVIST CHICK READS THE RECORD";
 else if(std::strcmp(def.id,"broth_broker_intro")==0) title="THE BROTH BROKER SELLS THE FUTURE";
 else if(std::strcmp(def.id,"lantern_fowl_intro")==0) title="THE LANTERN FOWL OPENS ITS EYE";
 else if(std::strcmp(def.id,"chashu_emperor_intro")==0) title="THE CHASHU EMPEROR BRAISES";
 else if(std::strcmp(def.id,"tonkotsu_titan_intro")==0) title="THE TONKOTSU TITAN STIRS";
 else if(std::strcmp(def.id,"truffle_tyrant_intro")==0) title="THE TRUFFLE TYRANT HOLDS COURT";
 else if(std::strcmp(def.id,"golden_chicken_intro")==0) title="THE GOLDEN CHICKEN RETURNS";
 // Susano titles (M18). The entrance branch keys on the pre-wiring id;
 // the wiring milestone renames it to "susano_chicken_intro" with the def.
 else if(std::strcmp(def.id,"susano_entrance")==0) title="THE SUSANO CHICKEN AWAKENS";
 else if(std::strcmp(def.id,"susano_oath_to_court")==0) title="THE ARMORED COURT RISES";
 else if(std::strcmp(def.id,"susano_court_to_examiner")==0) title="THE EXAMINER CITES THE PARTY";
 else if(std::strcmp(def.id,"susano_examiner_to_city")==0) title="THE CITY INSIDE THE ARMOR FOLDS";
 else if(std::strcmp(def.id,"susano_city_to_fifth")==0) title="THE UNBROKEN FIFTH";
 else if(std::strcmp(def.id,"susano_fifth_bowl")==0) title="THE FIFTH BOWL";
 else if(std::strcmp(def.id,"black_hole_mash")==0) title="ESCAPE THE BLACK HOLE";
 else if(std::strcmp(def.id,"moves_tutorial")==0) title="PRACTICE PROMPT"; // Feel Alive Batch E: the tutorial QTE lesson, not a registry def
 std::string s=title;
 if(std::strcmp(def.id,"phoenix_close")==0)s="PHOENIX FLOWER - P"+std::to_string(q.activePrompt().targetPlayer+1);
 s+="\n";
 if(q.state==QteState::ResultAnimation) {
  s+=q.anyFailure?"STRUCK!":"DODGED!";
  // Fourth line: per-player outcomes for the judged set (Batch B/A7).
  // The third line stays empty so HUD parsers keep reading seconds
  // from line 3 only while a prompt is live.
  std::string outcomes;
  for(int i=0;i<12;i++) {
   if(!q.promptTargets[static_cast<std::size_t>(i)]) continue;
   if(!outcomes.empty()) outcomes+=" ";
   const auto& r=q.results[static_cast<std::size_t>(i)];
   outcomes+="P"+std::to_string(i+1)+" "+(r.disconnected?"OFF":!r.responded?"WAIT":r.success?"SAFE":"HIT");
  }
  if(!outcomes.empty()) { s+="\n\n"; s+=outcomes; }
  return s;
 }
 s+=QteSequence::promptText(q.activePrompt().action);
 s+="\n";
 const int ticks=q.state==QteState::AwaitingInput?q.deadlineRemaining():q.effectiveWindowTicks(q.activePrompt().windowTicks);
 char buf[16];
 std::snprintf(buf,sizeof(buf),"%d.%d",ticks/60,(ticks%60)/6);
 s+=buf;
 if(q.activePrompt().action==QteAction::Mash) {
  // Fourth line: per-player mash progress for every targeted player.
  // Presence comes from the latest step(); before the first step there
  // is no line (the prompt is not on screen yet).
  std::string counts;
  for(int i=0;i<12;i++) {
   if((q.lastPresence&(1u<<static_cast<unsigned>(i)))==0) continue;
   if(q.activePrompt().targetPlayer>=0 && q.activePrompt().targetPlayer!=i) continue;
   if(!counts.empty()) counts+=" ";
   counts+="P"+std::to_string(i+1)+" "+std::to_string(q.mashCount(i))+"/"+std::to_string(q.activePrompt().mashThreshold);
  }
  if(!counts.empty()) { s+="\n"; s+=counts; }
 } else {
  // Fourth line: per-player pressed/not-pressed status (Batch B/A7),
  // the non-mash counterpart of the mash progress line. While the
  // deadline runs, the judged set is promptTargets (a player who
  // joined after the deadline started is never judged and never
  // shown); before the deadline starts, the set is presence plus the
  // prompt target, matching the mash line.
  std::string status;
  const bool judged=q.state==QteState::AwaitingInput;
  for(int i=0;i<12;i++) {
   if(judged) { if(!q.promptTargets[static_cast<std::size_t>(i)]) continue; }
   else {
    if((q.lastPresence&(1u<<static_cast<unsigned>(i)))==0) continue;
    if(q.activePrompt().targetPlayer>=0 && q.activePrompt().targetPlayer!=i) continue;
   }
   if(!status.empty()) status+=" ";
   const auto& r=q.results[static_cast<std::size_t>(i)];
   status+="P"+std::to_string(i+1)+" "+(r.disconnected?"OFF":r.responded?"DONE":"WAIT");
  }
  if(!status.empty()) { s+="\n"; s+=status; }
 }
 return s;
}
inline bool validCinematicRegistry() {
 for(int i=0;i<static_cast<int>(kCinematicDefs.size());i++) {
  const auto& d=kCinematicDefs[static_cast<std::size_t>(i)];
  if(!d.id || !*d.id || !d.bossId || !d.trigger || !d.cameraTimeline) return false;
  if(bossDefByIdStr(d.bossId)==nullptr) return false; // the boss must exist in the boss registry (Golden Chicken, regional bosses, and later Susano)
  for(int j=0;j<i;j++) if(std::strcmp(kCinematicDefs[static_cast<std::size_t>(j)].id,d.id)==0) return false; // unique ids
  if(std::strcmp(d.trigger,"opening_entrance")!=0 && std::strcmp(d.trigger,"phase_1_to_2")!=0 && std::strcmp(d.trigger,"phase_2_to_3")!=0 && std::strcmp(d.trigger,"phase_3_to_4")!=0 && std::strcmp(d.trigger,"phase_4_to_5")!=0 && std::strcmp(d.trigger,"regional_entrance")!=0 && std::strcmp(d.trigger,"defeat")!=0) return false;
  if(cameraTimelineById(kCameraTimelines.data(),static_cast<int>(kCameraTimelines.size()),d.cameraTimeline)==nullptr) return false;
  if(d.promptCount<1 || d.promptCount>5) return false;
  for(int p=0;p<d.promptCount;p++) {
   const auto& pr=d.prompts[static_cast<std::size_t>(p)];
   if(pr.windowTicks<kQteMinWindowTicks || pr.windowTicks>kQteMaxWindowTicks) return false;
   if(pr.action==QteAction::HoldRelease && pr.holdTicks>=pr.windowTicks) return false;
   if(pr.action==QteAction::Mash && pr.mashThreshold<1) return false;
   if(pr.rescueOnly && p==0) return false; // a rescue needs a previous prompt to rescue from
   if(pr.rescueOnly && pr.targetPlayer!=-1) return false; // the def leaves the rescuer as the -1 placeholder; the caller names them
  }
  // The tutorial cinematic (opening entrance) and the regional intros
  // are never lethal: a failed intro costs 20 damage, floored at 1 HP.
  if((std::strcmp(d.trigger,"opening_entrance")==0 || std::strcmp(d.trigger,"regional_entrance")==0) && d.lethalOnFailure) return false;
  if(!d.successEvent || !d.failureEvent || !d.completionEvent) return false;
 }
 for(const auto& tl:kCameraTimelines) {
  if(!tl.id || !*tl.id || tl.keyCount<1 || tl.keyCount>4) return false;
  for(int k=0;k<tl.keyCount;k++) if(tl.keys[static_cast<std::size_t>(k)].durationTicks<=0) return false;
 }
 return true;
}
} // namespace ramen
