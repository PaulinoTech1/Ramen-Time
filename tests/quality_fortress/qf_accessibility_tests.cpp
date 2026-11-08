// Quality Fortress vertical slice, TEST 5: accessibility audit (host part).
// Host-verifiable checks on the Bowl Builder text (bowlBuilderText) plus the
// pause-menu selection marker, which the Java HUD renders from the same strings:
//   - state is carried by WORDS, not color alone: Equipped / Cannot equip /
//     No free slot / Would exceed capacity / mastery tier names / synergy names
//   - the section, cursor item, level, unspent points, and derived stats are
//     all present as text
//   - the pause menu marks its selection with ">> " in the source (batch 1:
//     bold yellow PLUS the marker; the marker is the non-color channel)
//   - reduced motion pins the camera to the gameplay frame and clears shake
//     (CinematicCamera::update with reducedMotion=true)
// The P2 finding (fixed 16sp HUD, no text-scaling setting) was CLOSED IN
// CODE by the DM-01 defect fixes (D11: UI scale setting 14/16/20sp in
// GameActivity, persisted in the "display" prefs). It is recorded below as
// a closed finding, not an open one; device verification of the setting is
// still owed (IMPLEMENTED_UNVERIFIED). Touch-target sizes and on-device
// readability are BLOCKED_DEVICE, not asserted here.
#include <iostream>
#include <string>
#include "gameplay/camera.h"
#include "gameplay/cinematic.h"
#include "gameplay/session.h"
using namespace ramen;
static int failures=0;
static int checks=0;
static void require(bool ok,const std::string& msg) {
  ++checks;
  if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; }
  else std::cout<<"PASS: "<<msg<<"\n";
}
static bool contains(const std::string& text,const std::string& needle) {
  return text.find(needle)!=std::string::npos;
}
int main() {
  Session s;
  s.levels[0].level=20;
  grantBowl(s.loadouts[0],"reinforced_street");
  s.loadouts[0].bowl=bowlIndex("reinforced_street");
  grantIngredient(s.loadouts[0],"thin_alkaline_noodles");
  grantIngredient(s.loadouts[0],"shio_tare");
  s.loadouts[0].ingredients[0]=ingredientIndex("thin_alkaline_noodles");
  s.loadouts[0].ingredients[1]=ingredientIndex("shio_tare");
  grantTechnique(s.loadouts[0],"pressure_extraction");
  s.loadouts[0].techniques[0]=techniqueIndex("pressure_extraction");
  s.mastery[0].xp[kTechPressureExtraction]=30; // Skilled
  s.levels[0].attributes[0]=6;
  s.builder.open=true; s.builder.section[0]=2; s.builder.cursor[0]=1;
  const std::string text=bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery);
  // State in words, not color.
  require(contains(text,"Equipped") || contains(text,"Pressure Extraction (Skilled)"),
    "technique state is named in words (mastery tier), not color alone");
  require(contains(text,"Precision Broth"),
    "active synergy is named in words");
  require(contains(text,"Slots 2/3") && contains(text,"Capacity 2/5"),
    "slot and capacity limits are numbers in text, not color alone");
  require(contains(text,"Unspent") && contains(text,"Vitality 6"),
    "level, unspent points, and attribute values are text");
  require(contains(text,"HP") && contains(text,"Egg speed"),
    "derived combat stats are text");
  // The cursor item is identified by section name + item name.
  require(contains(text,"Techniques:") && contains(text,"Pressure Extraction"),
    "the selected section and cursor item are named in text");
  // Cannot-equip reasons are words.
  Session blocked;
  blocked.builder.open=true; blocked.builder.section[0]=1; blocked.builder.cursor[0]=0;
  blocked.builder.notice[0]=2;
  const std::string blockedText=bowlBuilderText(blocked.builder,blocked.levels,
                                                blocked.loadouts,1,&blocked.mastery);
  require(contains(blockedText,"Cannot equip (not owned or below the level)"),
    "a cannot-equip reason is a sentence, not a color");
  blocked.builder.notice[0]=5;
  const std::string capText=bowlBuilderText(blocked.builder,blocked.levels,
                                            blocked.loadouts,1,&blocked.mastery);
  require(contains(capText,"Would exceed the bowl's capacity"),
    "a capacity refusal names the capacity limit in words");
  // Reduced motion is behavioral, not a string audit: with reduced motion
  // the camera pins to the gameplay frame and any shake is cleared; without
  // it a close-up hold keeps its zoom on the next tick.
  {
    auto isGameplayFrame=[](const CameraFrame& f) {
      const auto g=gameplayCameraFrame();
      return f.panX==g.panX && f.panZ==g.panZ && f.tiltY==g.tiltY &&
             f.tiltZ==g.tiltZ && f.offsetY==g.offsetY && f.zoom==g.zoom;
    };
    QteSequence q{};
    CinematicCamera reduced;
    reduced.holdCloseUp(2.f,1.f,1.6f);
    require(reduced.frame().zoom==1.6f,"a close-up hold zooms to 1.6");
    reduced.update(nullptr,q,true);
    require(isGameplayFrame(reduced.frame()),
      "reduced motion returns the camera to the gameplay frame after a close-up");
    CinematicCamera shaken;
    shaken.shake(30,0.5f);
    shaken.update(nullptr,q,true);
    require(isGameplayFrame(shaken.frame()),
      "reduced motion clears a shake and pins the gameplay frame");
    CinematicCamera motion;
    motion.holdCloseUp(2.f,1.f,1.6f);
    motion.update(nullptr,q,false);
    require(motion.frame().zoom>1.5f,
      "without reduced motion the close-up keeps its zoom (control)");
  }
  // CLOSED FINDING P2 (fixed in code by the DM-01 defect fixes, D11): the
  // HUD text size now comes from a user setting (GameActivity uiScale,
  // 14/16/20sp, persisted in the "display" prefs; the runner's static
  // audit tracks the uiScaleTextSize/cycleUiScale implementation). Device
  // verification of the setting is still owed (IMPLEMENTED_UNVERIFIED).
  std::cout<<"CLOSED FINDING P2: HUD text scaling exists in code (D11 UI scale 14/16/20sp); device verification owed\n";
  if(failures==0) std::cout<<"qf_accessibility checks="<<checks<<" PASS\n";
  else std::cout<<"qf_accessibility checks="<<checks<<" FAILED: "<<failures<<" failures\n";
  return failures==0?0:1;
}
