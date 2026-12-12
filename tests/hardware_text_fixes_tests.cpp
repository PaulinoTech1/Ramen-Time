// Hardware test 2026-12-11 text defects (docs/validation/
// hardware-world-access-2026-12-11.md):
//  D19: the guide header read "WALKING" while riding the scooter.
//  D21: the counter cook said "Seven seals. Halfway there" on a 14/14 save.
//  D23 (Java Settings label, 20 -> 21 lessons) is pinned here by the
//  lesson count it now matches.
#include "../gameplay/world.h"
#include "../gameplay/restaurant.h"
#include "../gameplay/miss_ramen_interior.h"
#include "../gameplay/moves_tutorial.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"hardware-text assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 // D19: the header follows the lead present player's mode.
 {
  DistrictWorld w; w.enter(1);
  require(contains(worldText(w,1),"WALKING | Worcester Public Ramen Market"),"walking: the header says WALKING");
  w.scooters[0].riding=true;
  require(contains(worldText(w,1),"RIDING | Worcester Public Ramen Market"),"riding: the header says RIDING");
  require(!contains(worldText(w,1),"WALKING |"),"riding: the header no longer says WALKING");
  w.enter(3); w.scooters[0].riding=false; w.scooters[1].riding=true;
  require(contains(worldText(w,3),"WALKING |"),"co-op: the header follows P1, the lead player");
  require(contains(worldText(w,2),"RIDING |"),"P2 alone riding: the header says RIDING");
 }
 // D21: fourteen seals before Susano are not the halfway mark.
 {
  Restaurant r;
  require(contains(cookGreeting(r,1,true,7,false),"Seven seals"),"seven seals: the halfway line stays");
  require(contains(cookGreeting(r,1,true,13,false),"Seven seals"),"thirteen seals: still the second half");
  const std::string full=cookGreeting(r,1,true,14,false);
  require(!contains(full,"Seven seals") && !contains(full,"Halfway"),"fourteen seals: the cook no longer says halfway");
  require(contains(full,"fourteen seals") && contains(full,"Four-Ajitama Bowl"),"fourteen seals: the cook names the seals and the rematch bowl");
  require(!contains(cookGreeting(r,1,true,14,true),"fourteen seals"),"after Susano the settled-city line still wins");
  MissRamenInterior m; m.ordering=true;
  const std::string june=m.orderText(r,1,12,false,14,false);
  require(!contains(june,"halfway") && contains(june,"fourteen seals"),"June at Miss Ramen: fourteen seals is not halfway");
  require(contains(m.orderText(r,1,12,false,7,false),"Seven seals"),"June keeps her halfway line at seven");
 }
 // D23: the Settings label promises the lesson count the manual has.
 require(kTutorialLessonCount==21,"the Field Manual has 21 lessons (Settings label says 21-Lesson)");
 std::cout<<"hardware_text_fixes: "<<checks<<" checks passed\n";
}
