// Batch C (R2): the S2 journal-target query (J-cases). The query is the
// Java cursor's row list; it must agree with the journal text on order,
// lifecycle, and target area, in every state the journal can show.
// The query encoding is one "index,lifecycle,area,visited" line per
// visible journal entry, in exact journal order (Discovered/Active in
// registry order, then completed in registry order); area is -1 only
// when the target is unresolved or Count; visited matches the world
// visited mask. Gated targets still report their area ordinal: the
// gate hides the name on screen, not the row the cursor stands on.
#include <cctype>
#include <iostream>
#include <string>
#include <vector>
#include "gameplay/pause_menu.h"
#include "gameplay/quest_markers.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
struct Fixture {
 QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world; BossProgress bosses;
 QuestJournalContext ctx() const {
  // QuestDerivationInputs holds references, so the context has no
  // default constructor: aggregate-initialize it.
  QuestJournalContext c{QuestDerivationInputs{log,narrative,hospital,fortune,winter,world},&bosses};
  return c;
 }
};
static void setLifecycle(Fixture& f,int quest,int lifecycle) {
 if(lifecycle>=1) require(f.log.discover(quest),"fixture: discover");
 if(lifecycle>=2) require(f.log.activate(quest),"fixture: activate");
 if(lifecycle>=3) require(f.log.complete(quest,1),"fixture: complete");
}
static std::vector<std::string> splitLines(const std::string& s) {
 std::vector<std::string> lines; std::size_t pos=0;
 while(pos<s.size()) { const std::size_t nl=s.find('\n',pos); if(nl==std::string::npos) { lines.push_back(s.substr(pos)); break; } lines.push_back(s.substr(pos,nl-pos)); pos=nl+1; }
 return lines;
}
struct Row { int quest; int lifecycle; int area; int visited; };
// sscanf-free parse of one "quest,lifecycle,area,visited" line, with the
// same contract sscanf "%d,%d,%d,%d" had: each %d skips leading
// whitespace, takes an optional sign and at least one digit; each literal
// comma must follow immediately (no whitespace skipped around it); anything
// after the fourth field is ignored. sscanf is avoided because MSVC flags
// it C4996 under /W4 /WX (this TU's runner), and sscanf_s is MSVC-only.
static bool parseIntField(const std::string& s,std::size_t& pos,int& out) {
 while(pos<s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos;
 bool neg=false;
 if(pos<s.size() && (s[pos]=='+' || s[pos]=='-')) { neg=(s[pos]=='-'); ++pos; }
 if(pos>=s.size() || !std::isdigit(static_cast<unsigned char>(s[pos]))) return false;
 long v=0;
 while(pos<s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) { v=v*10+(s[pos]-'0'); ++pos; }
 out=neg?static_cast<int>(-v):static_cast<int>(v);
 return true;
}
static bool parseRow(const std::string& line,Row& r) {
 std::size_t pos=0;
 if(!parseIntField(line,pos,r.quest)) return false;
 if(pos>=line.size() || line[pos]!=',') return false; ++pos;
 if(!parseIntField(line,pos,r.lifecycle)) return false;
 if(pos>=line.size() || line[pos]!=',') return false; ++pos;
 if(!parseIntField(line,pos,r.area)) return false;
 if(pos>=line.size() || line[pos]!=',') return false; ++pos;
 if(!parseIntField(line,pos,r.visited)) return false;
 return true;
}
static std::vector<Row> parseQuery(const std::string& text) {
 std::vector<Row> rows;
 for(const auto& line:splitLines(text)) {
  if(line.empty()) continue;
  Row r{-1,-1,-2,-1};
  require(parseRow(line,r),"J: query line parses to four fields");
  rows.push_back(r);
 }
 return rows;
}
struct TitleRow { int quest; int lifecycle; };
static std::vector<TitleRow> parseTitles(const std::string& journal) {
 std::vector<TitleRow> rows;
 for(const auto& line:splitLines(journal)) {
  if(line.size()<5 || line[0]!=' ' || line[1]!='[' || line[3]!=']') continue;
  const char glyph=line[2];
  int lifecycle=-1;
  if(glyph=='X') lifecycle=3; else if(glyph=='*') lifecycle=2; else if(glyph=='?') lifecycle=1; else continue;
  int quest=-1;
  for(int q=0;q<kQuestCount;q++) if(has(line,kQuestRecords[static_cast<std::size_t>(q)].title)) { quest=q; break; }
  require(quest>=0,"J: title line names a known quest");
  rows.push_back(TitleRow{quest,lifecycle});
 }
 return rows;
}
static void checkAgreement(const Fixture& f,const char* what) {
 const auto ctx=f.ctx();
 const std::string journal=questJournalText(ctx);
 const std::string query=questJournalTargetsText(ctx);
 const auto titles=parseTitles(journal);
 const auto rows=parseQuery(query);
 require(titles.size()==rows.size(),what);
 for(std::size_t i=0;i<titles.size() && i<rows.size();i++) {
  require(titles[i].quest==rows[i].quest,what);
  require(titles[i].lifecycle==rows[i].lifecycle,what);
 }
 // Encoding invariants on every row.
 for(const auto& r:rows) {
  require(r.quest>=0 && r.quest<kQuestCount,"J-2: quest index in range");
  require(r.lifecycle>=1 && r.lifecycle<=3,"J-2: lifecycle is 1, 2, or 3");
  require(r.area>=-1 && r.area<static_cast<int>(AreaId::Count),"J-2: area is -1 or an area ordinal");
  require(r.visited==0 || r.visited==1,"J-2: visited is 0 or 1");
  if(r.area==-1) require(r.visited==0,"J-2: no area means unvisited");
  else require(r.visited==((f.world.visited&(1u<<static_cast<unsigned>(r.area)))!=0?1:0),"J-2: visited matches the world mask");
 }
}
int main() {
 // J-1/J-2: order + encoding agreement across the state matrix.
 { Fixture f; const auto ctx=f.ctx(); require(questJournalTargetsText(ctx).empty(),"J-1: empty journal yields an empty query"); checkAgreement(f,"J-1: empty state"); }
 { Fixture f; setLifecycle(f,0,1); setLifecycle(f,1,2); setLifecycle(f,2,2); setLifecycle(f,3,3); setLifecycle(f,4,2); setLifecycle(f,13,2); f.log.marks[13]=1; setLifecycle(f,23,1); checkAgreement(f,"J-1: mixed state"); }
 { Fixture f; f.world.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u; for(int q=0;q<kQuestCount;q++) setLifecycle(f,q,2); checkAgreement(f,"J-1: all active"); }
 { Fixture f; f.world.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u; for(int q=0;q<kQuestCount;q++) setLifecycle(f,q,3); checkAgreement(f,"J-1: all completed"); }
 { Fixture f; f.world.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u;
   f.hospital.stage=HospitalStage::Changed; f.fortune.page=2; f.winter.progress.stage=3; f.narrative.visits=6;
   for(int q=0;q<=5;q++) setLifecycle(f,q,2);
   for(int q=6;q<=9;q++) setLifecycle(f,q,1);
   for(int q=10;q<=12;q++) setLifecycle(f,q,3);
   setLifecycle(f,13,2); setLifecycle(f,15,2); setLifecycle(f,23,2);
   f.log.marks[13]=2; f.log.marks[15]=2; f.log.marks[23]=2;
   checkAgreement(f,"J-1: advanced drivers, chain steps at the branch");
 }
 // J-3: exactly one [ACTIVE] journal title line with a valid pick, on
 // the picked quest; zero with no pick, a completed pick, or an
 // out-of-range pick. The query is identical with or without a pick.
 {
  Fixture f; setLifecycle(f,0,1); setLifecycle(f,1,2); setLifecycle(f,2,2); setLifecycle(f,3,3);
  auto ctx=f.ctx(); ctx.activeQuest=-1;
  const std::string noPick=questJournalText(ctx);
  const std::string noPickQuery=questJournalTargetsText(ctx);
  require(lacks(noPick," [ACTIVE]"),"J-3: no marker with no pick");
  require(has(noPick,"(discovered)"),"J-3: discovered parenthetical intact");
  require(has(noPick,"(active)"),"J-3: active parenthetical intact");
  require(has(noPick,"(complete)"),"J-3: complete parenthetical intact");
  ctx.activeQuest=2;
  const std::string picked=questJournalText(ctx);
  int markers=0; bool onQuest2=false;
  for(const auto& line:splitLines(picked)) if(has(line," [ACTIVE]")) { ++markers; if(has(line,kQuestRecords[2].title)) onQuest2=true; }
  require(markers==1,"J-3: exactly one [ACTIVE] title line");
  require(onQuest2,"J-3: the marker sits on the picked quest");
  require(questJournalTargetsText(ctx)==noPickQuery,"J-3: the query is pick-independent");
  ctx.activeQuest=0;
  markers=0; bool onQuest0=false;
  for(const auto& line:splitLines(questJournalText(ctx))) if(has(line," [ACTIVE]")) { ++markers; if(has(line,kQuestRecords[0].title)) onQuest0=true; }
  require(markers==1 && onQuest0,"J-3: a discovered pick is marked too");
  ctx.activeQuest=3;
  require(lacks(questJournalText(ctx)," [ACTIVE]"),"J-3: a completed pick is never marked");
  ctx.activeQuest=24;
  require(lacks(questJournalText(ctx)," [ACTIVE]"),"J-3: an out-of-range pick is never marked");
  ctx.activeQuest=5;
  require(lacks(questJournalText(ctx)," [ACTIVE]"),"J-3: an undiscovered pick is never marked");
 }
 // J-4: marker default vs pick suffix.
 {
  Fixture f; f.world.visited=(1u<<static_cast<unsigned>(AreaId::Count))-1u; setLifecycle(f,0,2); setLifecycle(f,3,2); setLifecycle(f,4,1); setLifecycle(f,5,3);
  const QuestDerivationInputs in{f.log,f.narrative,f.hospital,f.fortune,f.winter,f.world};
  const auto def=questMapMarkers(in,&f.bosses);
  const auto neg=questMapMarkers(in,&f.bosses,-1);
  require(def.size()==neg.size(),"J-4: default equals explicit -1");
  for(std::size_t i=0;i<def.size();i++) require(def[i].area==neg[i].area && def[i].line==neg[i].line,"J-4: default equals explicit -1, per marker");
  const auto picked=questMapMarkers(in,&f.bosses,3);
  require(picked.size()==def.size(),"J-4: pick does not change the marker count");
  int suffixed=0;
  for(std::size_t i=0;i<picked.size();i++) {
   if(picked[i].line!=def[i].line) { ++suffixed; require(picked[i].line==def[i].line+" [ACTIVE]","J-4: the picked line gains exactly the suffix"); require(picked[i].area==AreaId::Canal,"J-4: the suffixed marker is the Canal quest"); }
  }
  require(suffixed==1,"J-4: exactly one marker gains the suffix");
  const auto discoveredPick=questMapMarkers(in,&f.bosses,4);
  require(discoveredPick.size()==def.size(),"J-4: discovered pick keeps the count");
  for(std::size_t i=0;i<discoveredPick.size();i++) require(discoveredPick[i].line==def[i].line,"J-4: a discovered pick adds no suffix (markers are Active-only)");
  const auto completedPick=questMapMarkers(in,&f.bosses,5);
  for(std::size_t i=0;i<completedPick.size();i++) require(completedPick[i].line==def[i].line,"J-4: a completed pick adds no suffix");
 }
 // J-5: completed entries appear in the query, after the
 // Discovered/Active entries, in registry order.
 {
  Fixture f; setLifecycle(f,0,3); setLifecycle(f,1,2); setLifecycle(f,2,3); setLifecycle(f,3,1);
  const auto rows=parseQuery(questJournalTargetsText(f.ctx()));
  require(rows.size()==4,"J-5: four rows");
  require(rows[0].quest==1 && rows[1].quest==3 && rows[2].quest==0 && rows[3].quest==2,"J-5: active/discovered first, then completed, registry order within each pass");
  require(rows[0].lifecycle==2 && rows[1].lifecycle==1 && rows[2].lifecycle==3 && rows[3].lifecycle==3,"J-5: lifecycles in query order");
  const std::string journal=questJournalText(f.ctx());
  require(has(journal,"--- Completed ---"),"J-5: divider present");
  const std::size_t divider=journal.find("--- Completed ---");
  require(journal.find(kQuestRecords[0].title)>divider && journal.find(kQuestRecords[2].title)>divider,"J-5: completed titles sit below the divider");
  require(journal.find(kQuestRecords[1].title)<divider && journal.find(kQuestRecords[3].title)<divider,"J-5: active/discovered titles sit above the divider");
 }
 // J-6: a gated target reports its area ordinal in the query while the
 // journal where-line shows the gated form.
 {
  Fixture f; /* Market visited only */ setLifecycle(f,3,2); setLifecycle(f,0,2);
  const auto ctx=f.ctx();
  const std::string journal=questJournalText(ctx);
  require(has(journal,"    -> ???"),"J-6: gated where-line shows ??? for the unvisited target");
  require(has(journal,"Kuru Kuru counter"),"J-6: visited where-line names the venue");
  const auto rows=parseQuery(questJournalTargetsText(ctx));
  require(rows.size()==2,"J-6: two rows");
  require(rows[0].quest==0 && rows[0].area==0 && rows[0].visited==1,"J-6: visited Market target reports area 0, visited");
  require(rows[1].quest==3 && rows[1].area==1 && rows[1].visited==0,"J-6: gated Canal target reports area 1, unvisited");
 }
 std::cout<<"r2_journal_query: "<<checks<<" checks passed\n";
 return 0;
}
