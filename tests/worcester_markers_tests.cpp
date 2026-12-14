// Lived-in Worcester markers (2026-12-14): pictures and quiet places
// from the owner's Worcester research doc, drawn on district edges.
// Pinned here: the table, the quiet-place rules (no ramen, no joke, no
// reward), placement (clear of gates and colliders, nothing solid at
// body height on the walk floor), and live routing (the prompt shows
// at the spot, Confirm reads the marker, nothing moves the player).
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const std::string& what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.setCompleteGameMode(true);
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void press(Session& s,unsigned player,unsigned presence) { auto go=idle(); go[player].interact=true; s.step(go,presence); }
static void settle(Session& s,unsigned presence) { s.step(idle(),presence); s.step(idle(),presence); }
static std::string lower(const std::string& t) { std::string o; for(char c:t) o+=static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return o; }
int main() {
 // --- The table. ---
 require(validWorcesterMarkers(),"marker table valid");
 int quiet=0;
 for(const auto& m:kWorcesterMarkers) if(m.kind==WorcesterMarkerKind::Quiet) ++quiet;
 require(quiet==7,"seven quiet places: two war memorials, Kelley's name, the Auditorium, the Worcester Six, the 1953 tornado, the hospital tower");
 // --- Quiet places carry no ramen, no joke, no reward. ---
 for(const auto& m:kWorcesterMarkers) {
  const std::string text=lower(std::string(m.title)+" "+m.body);
  for(const char* n:{"cousy","mello","mcavey","baumgartner"}) require(text.find(n)==std::string::npos,std::string("no living person named: ")+m.id);
  if(m.kind!=WorcesterMarkerKind::Quiet) continue;
  for(const char* w:{"ramen","bowl","noodle","broth","ladle","xp","reward","!","haunt","ghost"})
   require(text.find(w)==std::string::npos,std::string("quiet place stays plain: ")+m.id+" has "+w);
  require(worcesterMarkerPrompt(static_cast<int>(&m-kWorcesterMarkers.data())).find("stop at")!=std::string::npos,std::string("a quiet place invites a stop: ")+m.id);
 }
 // --- Placement. ---
 for(std::size_t i=0;i<kWorcesterMarkers.size();++i) {
  const auto& m=kWorcesterMarkers[i];
  const auto& def=kAreas[static_cast<std::size_t>(m.area)];
  auto far=[&](float gx,float gz){ return std::hypot(m.x-gx,m.z-gz)>2.0f; };
  if(def.west!=AreaId::Count) require(far(def.westGateX,0.f),std::string("clear of the west gate: ")+m.id);
  if(def.east!=AreaId::Count) require(far(def.eastGateX,0.f),std::string("clear of the east gate: ")+m.id);
  if(def.south!=AreaId::Count) require(far(0.f,def.southGateZ),std::string("clear of the south gate: ")+m.id);
  if(def.north!=AreaId::Count) require(far(0.f,def.northGateZ),std::string("clear of the north gate: ")+m.id);
  for(const auto& c:kPropColliders) if(c.area==m.area) require(std::hypot(m.x-c.x,m.z-c.z)>c.r+0.6f,std::string("clear of props: ")+m.id+" near "+c.name);
  for(std::size_t j=i+1;j<kWorcesterMarkers.size();++j) {
   const auto& o=kWorcesterMarkers[j];
   if(o.area==m.area) require(std::hypot(m.x-o.x,m.z-o.z)>=2.0f,std::string("markers in one district stand apart: ")+m.id);
  }
  for(const auto& p:kWave3Plaques) if(p.area==m.area) require(std::hypot(m.x-p.x,m.z-p.z)>3.0f,std::string("clear of the heritage plaques: ")+m.id);
  for(const auto& w:kWooBoxes) if(w.area==m.area) require(std::hypot(m.x-w.x,m.z-w.z)>3.0f,std::string("clear of the WooBoxes: ")+m.id);
  // Art: nothing solid at body height on the walk floor, and a real picture.
  const auto art=markerArtBoxes(m);
  require(art.count>=4 && art.count<=kMarkerArtBoxMax,std::string("art has a few boxes: ")+m.id);
  for(int b=0;b<art.count;b++) {
   const auto& q=art.boxes[static_cast<std::size_t>(b)];
   require(std::isfinite(q.x)&&std::isfinite(q.y)&&std::isfinite(q.z)&&q.hx>0.f&&q.hy>0.f&&q.hz>0.f,std::string("art box sane: ")+m.id);
   const float inX=(kWalkBoundX-0.32f)-(std::abs(q.x)-q.hx); // overlap into the floor a player centre can reach
   const float inZ=(kWalkBoundZ-0.32f)-(std::abs(q.z)-q.hz);
   const bool onFloor=inX>0.f && inZ>0.f;
   const bool bodyHeight=(q.y-q.hy)<1.6f && (q.y+q.hy)>0.12f;
   require(!(onFloor&&bodyHeight),std::string("art stays off the walk floor at body height: ")+m.id);
  }
  require(markerSide(m.x,m.z)==MarkerSide::North,std::string("art faces the camera from the north edge: ")+m.id);
 }
 // --- Live routing: prompt, read, nothing moves, nothing granted. ---
 for(int i=0;i<kWorcesterMarkerCount;i++) {
  const auto& m=kWorcesterMarkers[static_cast<std::size_t>(i)];
  HEAP_SESSION(s);
  exploreIn(s,m.area,1);
  s.world.walkers[0]={m.x,m.z};
  settle(s,1);
  require(std::hypot(s.world.walkers[0].x-m.x,s.world.walkers[0].z-m.z)<0.05f,std::string("the read spot is walkable floor: ")+m.id);
  const std::string guide=s.explorationGuideText(1);
  require(guide.find(worcesterMarkerPrompt(i))!=std::string::npos,std::string("the guide prompts the marker: ")+m.id+" got: "+guide);
  { std::string appended; appendWorcesterMarkerPrompt(appended,i); require(appended==worcesterMarkerPrompt(i),std::string("the in-place prompt matches: ")+m.id); }
  const auto xpBefore=s.levels[0].xp;
  press(s,0,1);
  require(s.ambientText==worcesterMarkerText(i),std::string("Confirm reads the marker: ")+m.id);
  require(s.ambientTextTicks==ajitamaLoreDwellTicks(s.ambientText,s.longerPrompts),std::string("the dwell covers the whole text: ")+m.id);
  require(s.levels[0].xp==xpBefore,std::string("reading grants nothing: ")+m.id);
  require(s.world.area==m.area,std::string("reading moves nobody: ")+m.id);
 }
 std::cout<<"worcester_markers_tests: "<<checks<<" checks passed\n";
 return 0;
}
