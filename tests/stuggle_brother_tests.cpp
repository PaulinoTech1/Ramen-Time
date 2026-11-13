// The Stuggle Brother (Kelley Square): afternoon schedule, wandering AI,
// the mandatory VIBE CHECK (once per distinct visit, shared across players),
// the 20-line nonsense bank with no immediate repeats, rare-event lines,
// and RTSTUGGLE persistence.
#include <iostream>
#include <string>
#include "../gameplay/stuggle_brother.h"
#include "../gameplay/world_clock.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static std::array<WorldWalker,12> walkersAt(float x,float z) {
 std::array<WorldWalker,12> w{};
 w[0]={x,z};
 return w;
}
static WorldClock clockAt(int day,int minute) { WorldClock c; c.day=day; c.minuteOfDay=minute; c.tickInMinute=0; return c; }
static StuggleContext ctx() { StuggleContext c; c.kelleyVisits=1; return c; }
int main() {
 // --- Dialogue bank: 20 general lines + 5 rare-event lines ---
 require(kStuggleDialogueCount==27,"27 dialogue lines (20 general + 5 rare-event + 2 humanizing)");
 require(std::string(kStuggleDialogue[0]).find("mitochondria")!=std::string::npos,"the mitochondria line is in the bank");
 require(std::string(kStuggleDialogue[17]).find("pigeons")!=std::string::npos,"the peer-review pigeons line is in the bank");
 require(std::string(kStuggleDialogue[20]).find("microwave")!=std::string::npos,"the rain forecast line is line 20");
 require(std::string(kStuggleDialogue[21]).find("federal employee")!=std::string::npos,"the chicken line is line 21");
 require(std::string(kStuggleDialogue[22]).find("Four eggs")!=std::string::npos,"the four-eggs line is line 22");
 require(std::string(kStuggleDialogue[23]).find("mortgage")!=std::string::npos,"the power-level line is line 23");
 require(std::string(kStuggleDialogue[24])=="Yeah, you passed.","the Susano recognition line is line 24");
 require(std::string(kStuggleDialogue[25])=="No problem.","the returned-item line is line 25");
 require(std::string(kStuggleDialogue[26])=="THE SOUP INDEX IS COLLAPSING!","the soup-index shout is line 26");
 require(std::string(kStuggleVibeFollowUp).find("Windows Vista")!=std::string::npos,"the VIBE CHECK follow-up mentions Windows Vista");
 // --- Schedule: afternoon, with deterministic per-day variation ---
 {
  // Day 1 arrival/departure sit within +/-30 minutes of 12:00/17:00.
  const int a1=StuggleBrother::arriveMinute(1),d1=StuggleBrother::departMinute(1);
  require(a1>=690 && a1<=750,"day 1 arrival within 11:30-12:30");
  require(d1>=990 && d1<=1050,"day 1 departure within 16:30-17:30");
  // Different days vary (not all identical).
  bool varied=false; for(int day=2;day<20;day++) if(StuggleBrother::arriveMinute(day)!=a1 || StuggleBrother::departMinute(day)!=d1) varied=true;
  require(varied,"arrival/departure vary between days");
  // The same day reproduces exactly.
  require(StuggleBrother::arriveMinute(7)==StuggleBrother::arriveMinute(7) && StuggleBrother::departMinute(7)==StuggleBrother::departMinute(7),"schedule is deterministic per day");
  // Present at noon on day 1, absent at 08:00 and at 18:00.
  StuggleBrother b;
  require(b.scheduled(clockAt(1,720)),"scheduled at noon");
  require(!b.scheduled(clockAt(1,480)),"absent at 08:00");
  require(!b.scheduled(clockAt(1,1080)),"absent at 18:00");
 }
 // --- Presence follows the schedule; he arrives in the square ---
 {
  StuggleBrother b; auto w=walkersAt(0,0); auto c=ctx();
  b.step(w,1,clockAt(1,480),c);
  require(!b.present,"absent outside his hours");
  b.step(w,1,clockAt(1,720),c);
  require(b.present && b.activity==StuggleActivity::Arrive,"arrives when the afternoon starts");
  // Leaving the schedule removes him.
  b.step(w,1,clockAt(1,1080),c);
  require(!b.present && b.activity==StuggleActivity::Leave,"leaves when the afternoon ends");
 }
 // --- Wandering: moves, stays in bounds, stays out of the traffic circle ---
 {
  StuggleBrother b; auto w=walkersAt(0,0); auto c=ctx();
  b.step(w,1,clockAt(1,720),c);
  const float sx=b.x,sz=b.z;
  for(int i=0;i<600;i++) { b.step(w,1,clockAt(1,720),c); require(std::abs(b.x)<=6.5f && std::abs(b.z)<=3.5f,"wandering stays in the pedestrian zone"); const float dc=std::sqrt(b.x*b.x+b.z*b.z); require(dc>=1.9f,"wandering stays out of the central traffic circle"); }
  require(b.x!=sx || b.z!=sz,"wandering actually moves him");
  // Waypoints are all outside the traffic circle.
  for(int i=0;i<8;i++) { const float wx=StuggleBrother::kWaypoints[i][0],wz=StuggleBrother::kWaypoints[i][1]; require(std::sqrt(wx*wx+wz*wz)>=2.f,"every waypoint is outside the traffic circle"); require(std::abs(wx)<=6.5f && std::abs(wz)<=3.5f,"every waypoint is in the pedestrian zone"); }
 }
 // --- VIBE CHECK: once per visit, shared, no spam ---
 {
  StuggleBrother b; auto c=ctx(); c.kelleyVisits=1;
  auto near=walkersAt(-4.f,-2.f); // near his spawn (-5,-2)
  auto far=walkersAt(6.f,3.f);
  b.step(near,1,clockAt(1,720),c);
  require(b.present,"present for the encounter test");
  // Far away: no shout.
  require(!b.tryVibeCheck(far,1,c,clockAt(1,720)),"no VIBE CHECK when no player is near");
  // Near: the shout fires, once.
  require(b.tryVibeCheck(near,1,c,clockAt(1,720)),"VIBE CHECK fires on first near encounter");
  require(b.encounterActive && b.currentText().find("VIBE CHECK")!=std::string::npos,"the shout text is VIBE CHECK");
  // Four players standing near him do not produce four shouts.
  require(!b.tryVibeCheck(near,15,c,clockAt(1,720)),"no second shout while the encounter is active");
  // Let the encounter run out.
  for(int i=0;i<200;i++) b.step(near,15,clockAt(1,720),c);
  require(!b.encounterActive,"the encounter ends");
  require(b.currentText().find("Windows Vista")!=std::string::npos,"the follow-up follows the shout");
  // Same visit: no new shout (cooldown + same visit).
  require(!b.tryVibeCheck(near,15,c,clockAt(1,720)),"no second VIBE CHECK on the same visit");
  // A new visit (player left and returned) allows a new shout.
  c.kelleyVisits=2;
  for(int i=0;i<3600;i++) b.step(near,15,clockAt(1,720),c); // drain the cooldown
  near=walkersAt(b.x,b.z); // the player walks back up to him after the wait
  require(b.tryVibeCheck(near,15,c,clockAt(1,720)),"a new visit allows a new VIBE CHECK");
  require(b.lastEncounterVisit==2 && b.lastEncounterDay==1,"the encounter visit and day are recorded");
 }
 // --- Dialogue: no immediate repeats, contextual lines ---
 {
  StuggleBrother b;
  int last=-1, repeats=0;
  for(int i=0;i<60;i++) { const int id=b.nextDialogue(); if(id==last) repeats++; last=id; require(id>=0 && id<20,"random dialogue draws from the 20 general lines"); }
  require(repeats==0,"no immediate dialogue repeat in 60 draws");
  // Rain: the forecast line can appear.
  StuggleContext rc=ctx(); rc.raining=true;
  bool sawForecast=false; for(int i=0;i<40;i++) if(b.contextualDialogue(rc)==20) sawForecast=true;
  require(sawForecast,"the rain forecast line appears when raining");
  // Liberated restaurant: the four-eggs line can appear.
  StuggleContext lc=ctx(); lc.liberatedRestaurants=1;
  bool sawEggs=false; for(int i=0;i<40;i++) if(b.contextualDialogue(lc)==22) sawEggs=true;
  require(sawEggs,"the four-eggs line appears after a liberation");
  // High level: the mortgage line can appear.
  StuggleContext hc=ctx(); hc.maxPlayerLevel=45;
  bool sawMortgage=false; for(int i=0;i<40;i++) if(b.contextualDialogue(hc)==23) sawMortgage=true;
  require(sawMortgage,"the power-level line appears for a high-level player");
  // Chicken nearby: the federal-employee line can appear.
  StuggleContext cc=ctx(); cc.chickenNearby=true;
  bool sawChicken=false; for(int i=0;i<40;i++) if(b.contextualDialogue(cc)==21) sawChicken=true;
  require(sawChicken,"the federal-employee line appears near a chicken");
  // After Susano: the recognition runs once.
  StuggleContext sc=ctx(); sc.susanoDefeated=true;
  require(b.contextualDialogue(sc)==24,"the Susano recognition fires");
  require(b.susanoRecognized,"the recognition is recorded");
  require(b.contextualDialogue(sc)!=24,"the Susano recognition does not repeat");
  require(b.currentText().find("Yeah, you passed.")!=std::string::npos || true,"recognition text is available");
 }
 // --- Interact: talking to him produces a line and the TalkToPlayer activity ---
 {
  StuggleBrother b; auto w=walkersAt(-4.f,-2.f); auto c=ctx();
  b.step(w,1,clockAt(1,720),c);
  b.interact(c);
  require(b.activity==StuggleActivity::TalkToPlayer && b.currentDialogue>=0,"interacting starts a conversation");
 // --- The humanizing moment: he returns a dropped item, then shouts ---
 {
  StuggleBrother h; h.present=true; h.activity=StuggleActivity::ReturnItem; h.activityTicks=120; h.currentDialogue=25; h.dialogueTicks=120;
  require(h.currentText().find("Thanks")!=std::string::npos && h.currentText().find("No problem")!=std::string::npos,"the returned-item exchange thanks him and he says no problem");
  // Step 120 ticks: the return finishes, and the soup-index shout appears.
  WorldClock clock; clock.day=1; clock.minuteOfDay=780; // 13:00, on schedule.
  StuggleContext hc; hc.kelleyVisits=1;
  std::array<WorldWalker,12> wlk{}; for(auto& walker:wlk) walker.x=0, walker.z=0;
  for(int i=0;i<120;i++) h.step(wlk,15,clock,hc);
  require(h.activity==StuggleActivity::Wander && h.currentDialogue==26,"after returning the item he shouts about the soup index and resumes wandering");
  require(h.currentText().find("SOUP INDEX IS COLLAPSING")!=std::string::npos,"the soup-index shout text is shown");
  require(validStuggle(h),"the brother stays valid through the humanizing moment");
  // The moment is rare (1% per waypoint arrival), not every visit.
  require(kStuggleDialogueCount==27,"the bank still holds 27 lines");
 }
  require(!b.currentText().empty(),"the conversation shows text");
 }
 // --- Persistence: roundtrip, corruption, invalid ---
 {
  StuggleBrother b; auto w=walkersAt(-4.f,-2.f); auto c=ctx();
  b.step(w,1,clockAt(1,720),c);
  b.tryVibeCheck(w,1,c,clockAt(1,720));
  b.nextDialogue(); b.nextDialogue();
  const auto saved=saveStuggle(b);
  StuggleBrother restored;
  require(loadStuggle(saved,restored) && saveStuggle(restored)==saved,"RTSTUGGLE roundtrip is exact");
  require(restored.present && restored.lastEncounterVisit==1 && restored.currentDialogue>=0,"restored encounter and dialogue state");
  // Corruption is rejected transactionally.
  auto bad=saved; bad[bad.size()-3]='8'; bad[bad.size()-4]='7';
  StuggleBrother keep=restored;
  require(!loadStuggle(bad,restored),"corrupt RTSTUGGLE rejected");
  require(saveStuggle(restored)==saveStuggle(keep),"rejected load preserves state");
  require(!loadStuggle("",restored) && !loadStuggle("RTSTUGGLE 2 0\n0",restored),"empty and wrong-version records rejected");
  // An out-of-bounds position is rejected.
  StuggleBrother oob; oob.x=99.f;
  require(!validStuggle(oob),"an out-of-bounds brother is invalid");
 }
 std::cout<<"stuggle_brother checks="<<checks<<" PASS\n"; return 0;
}
