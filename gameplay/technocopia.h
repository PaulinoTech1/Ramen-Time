#pragma once
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include "restaurant.h"
namespace ramen {
// TECHNOCOPIA. A fictionalized alternate-universe makerspace at 44 Portland
// Street, sixth floor: ramen research. The in-game organization is fictional;
// do not imply the real Technocopia conducts these experiments. Researchers
// are distinct people (some competent, some theoretical, some frustrated);
// neither the scientists nor the chef is always right. Chemistry is
// simplified but honest: pH is logarithmic, averaging two pH values does NOT
// give the mixture's pH, a high umami score does NOT mean good ramen, and
// measurements carry uncertainty. No arbitrary user code is executed.
// Rewards: Calibrated Tare (pH analysis), Precision Tare Blueprint (Ph of
// Happiness). No Domain Expansion, no damage immunity, no Susano bypass.
// --- The six recurring researchers ---
struct TechnocopiaNpc {
 const char* id; const char* name; const char* role; const char* lines[3];
};
inline constexpr std::array<TechnocopiaNpc,6> kTechnocopiaNpcs{{
 {"broth_optimizer","The Broth Optimizer","Programmer, obsessed with efficiency. Excellent at coding, weak at defining what makes ramen good.",
  {"\"I've been debugging the broth optimizer for six hours.\"","\"It keeps recommending water.\"","\"We tested it on the same ramen we trained it on.\""}},
 {"chemist","The Chemist","Careful experimental researcher. Values repeatability and uncertainty; corrects unsupported claims.",
  {"\"pH is logarithmic. You cannot average two pH values and call it the mixture's pH.\"","\"A high umami score does not mean it tastes good. Taste it.\"","\"Report the uncertainty, or the number is a guess.\""}},
 {"embedded_engineer","The Embedded Engineer","Builds sensors and control systems. Practical, resourceful, occasionally frustrated by hardware.",
  {"\"We finally got the temperature controller stable.\"","\"Unfortunately, the display says the soup is running at six thousand degrees.\"","\"No. That's the good news.\""}},
 {"cfd_engineer","The CFD Engineer","Reduced-order models and offline CFD. Technically accurate, answers extremely narrow questions.",
  {"\"The model is correct for a two-dimensional, steady, laminar broth.\"","\"Your bowl is none of those things.\"","\"I can refine it. It will take three weeks and answer a smaller question.\""}},
 {"ramen_chef","The Ramen Chef","Experienced cook collaborating with the engineers. Understands flavor, texture, and customers.",
  {"\"Taste it.\"","\"Your model says this is the best ramen ever made. Have you tasted it?\"","\"A machine does not need to do everything to be useful.\""}},
 {"research_coordinator","The Research Coordinator","Organizes projects, evaluates results, keeps researchers from spending enormous sums on trivial problems.",
  {"\"What is the actual question?\"","\"We cannot buy a third spectrometer for soup.\"","\"If it does not help a cook, it does not ship.\""}},
}};
// The five programmer dialogues (verbatim from the design brief).
inline constexpr std::array<const char*,5> kProgrammerDialogues{{
 "PROGRAMMER: \"I've been debugging the broth optimizer for six hours.\"\nPLAYER: \"What's wrong with it?\"\nPROGRAMMER: \"It keeps recommending water.\"",
 "PROGRAMMER: \"The algorithm says this is the best ramen ever made.\"\nPLAYER: \"Have you tasted it?\"\nPROGRAMMER: \"That's outside the scope of the algorithm.\"",
 "PROGRAMMER: \"I reduced the cooking time by thirty percent.\"\nPLAYER: \"Does it taste better?\"\nPROGRAMMER: \"That's a separate pull request.\"",
 "PROGRAMMER: \"We've achieved continuous integration.\"\nPLAYER: \"For ramen?\"\nPROGRAMMER: \"Continuous integration, continuous delivery, continuous broth.\"",
 "PROGRAMMER: \"The noodles are technically deprecated.\"\nPLAYER: \"What does that mean?\"\nPROGRAMMER: \"We recommend migrating to a supported noodle distribution.\"",
}};
// Environmental signage (verbatim). Reward curiosity; do not interrupt
// gameplay to explain the jokes; not every sign gets an achievement.
inline constexpr std::array<const char*,7> kTechnocopiaSignage{{
 "BROTH OPTIMIZATION ROADMAP: Q4",
 "BUILD SUCCESSFUL\nRAMEN QUALITY: UNKNOWN\nWARNINGS: 247",
 "PLEASE DO NOT DEPLOY UNTESTED BROTH TO PRODUCTION.",
 "KNOWN ISSUE: NOODLES ARE STILL NOODLES.",
 "SPRINT PLANNING: SOUP.",
 "We have achieved a statistically significant amount of lunch.",
 "ERROR 418\nI'M A TEAPOT\nEXPECTED: RAMEN COOKER",
}};
// --- pH mini-game: RAMEN ACIDITY ANALYSIS ---
// Three samples, one in the target range [6.0, 6.5]. Measurements carry a
// +/-0.1 uncertainty. Deterministic per seed (three preset configurations,
// shuffled by seed). The correct answer is never simply "the lowest pH".
struct PhSample { float truePh{}; };
struct PhMiniGame {
 static constexpr float kTargetMin=6.0f,kTargetMax=6.5f,kUncertainty=0.1f;
 std::array<PhSample,3> samples{};
 int correctIndex{-1};
 int selected{-1};
 bool complete{};
 void generate(std::uint32_t seed) {
  static constexpr float kConfigs[3][3]={{5.4f,6.2f,7.1f},{6.3f,5.1f,6.9f},{5.7f,7.3f,6.1f}};
  const auto& cfg=kConfigs[seed%3u];
  for(int i=0;i<3;i++) { samples[static_cast<std::size_t>(i)].truePh=cfg[i]; if(cfg[i]>=kTargetMin && cfg[i]<=kTargetMax) correctIndex=i; }
  selected=-1; complete=false;
 }
 // The measured value, shown with its uncertainty. The measurement is
 // deterministic; it does not change between reads.
 std::string measure(int index) const {
  if(index<0 || index>2) return "";
  std::ostringstream s; s.imbue(std::locale::classic()); s<<std::fixed<<std::setprecision(1)<<samples[static_cast<std::size_t>(index)].truePh<<" +/- "<<kUncertainty;
  return s.str();
 }
 bool inRange(int index) const {
  if(index<0 || index>2) return false;
  const float v=samples[static_cast<std::size_t>(index)].truePh; return v>=kTargetMin && v<=kTargetMax;
 }
 // Pick a sample. Returns true when the pick is in range (quest complete).
 bool select(int index) {
  if(index<0 || index>2 || complete) return false;
  selected=index; complete=inRange(index); return complete;
 }
};
// --- Ratio / formulation mini-game ---
// Eight parameters. The brief: controlled salinity (salt 2-3), strong umami
// (umami 4-5), no more than 2 aroma oil. Maxing every variable must NOT win.
struct RatioParams {
 int brothVolume{4}; // 2-6
 int tare{3}; // 1-5
 int salt{3}; // 1-5
 int fat{3}; // 1-5
 int extraction{12}; // 5-20 (minutes)
 int temperature{3}; // 1-5
 int umami{3}; // 1-5 (proxy)
 int aromaOil{2}; // 1-5
};
inline int ratioScore(const RatioParams& p) {
 int score=100;
 if(p.salt<2) score-=20*(2-p.salt); if(p.salt>3) score-=20*(p.salt-3);
 if(p.umami<4) score-=15*(4-p.umami);
 if(p.aromaOil>2) score-=15*(p.aromaOil-2);
 if(p.fat>4) score-=10*(p.fat-4);
 if(p.tare>4) score-=10*(p.tare-4);
 if(p.extraction<8) score-=10; if(p.extraction>16) score-=10;
 if(p.temperature<2) score-=10*(2-p.temperature); if(p.temperature>4) score-=10*(p.temperature-4);
 if(p.brothVolume<3) score-=10*(3-p.brothVolume);
 return std::max(0,score);
}
inline constexpr int kRatioSuccessThreshold=70;
// --- Quest stages ---
// Overfitted Broth: 0 not started, 1 talked, 2 diagnosed, 3 done (scientific), 4 done (absurd).
// Ph of Happiness: 0 not started, 1 measured, 2 done (better research), 3 done (absurd), 4 done (ambiguous).
// Ramen.exe: 0 not started, 1 observed, 2 diagnosed, 3 done (chef collaboration), 4 done (technically perfect), 5 done (components).
// Interiors depth 3: the rooms notice the hour and the campaign. The
// lobby and floor 6 arrival lines name the night when it is night and
// the settled city after Susano; the exit and elevator stay named in
// every variant so wayfinding never depends on the flavor.
inline std::string technocopiaLobbyLine(int hour,bool complete) {
 if(complete) return "You step into the Technocopia lobby. Reception, a directory, and the elevator to floor 6. The settled city hums outside; the benches upstairs still tinker.";
 if(hour>=22 || hour<6) return "You step into the Technocopia lobby at night. Reception is dark, the directory glows, and the elevator to floor 6 waits.";
 return "You step into the Technocopia lobby. Reception, a directory, and the elevator to floor 6.";
}
inline std::string technocopiaFloor6Line(int hour,bool complete) {
 if(complete) return "The elevator rises to floor 6. Benches, instruments, and the smell of hot broth. The settled city below, the questions upstairs unchanged.";
 if(hour>=22 || hour<6) return "The elevator rises to floor 6 at night. Benches under task lamps, instruments idling, and the smell of hot broth.";
 return "The elevator rises to floor 6. Benches, instruments, and the smell of hot broth.";
}
// Interiors depth 4: the elevator return notices the same state
// the lobby and floor 6 lines do; the lobby stays named.
inline std::string technocopiaLobbyReturnLine(int hour,bool complete) {
 if(complete) return "The elevator returns to the lobby. The settled city hums outside the glass.";
 if(hour>=22 || hour<6) return "The elevator returns to the lobby at night. Reception is dark, the directory glows.";
 return "The elevator returns to the lobby.";
}
struct Technocopia {
 bool discovered{};
 PhMiniGame ph{};
 RatioParams ratio{};
 bool ratioComplete{};
 int overfittedStage{};
 int phHappinessStage{};
 int ramenExeStage{};
 bool calibratedTareGranted{};
 bool precisionTareGranted{};
 bool overfittedXpGranted{};
 bool ramenExeXpGranted{};
 std::uint32_t phSeed{1};
 void discover() { discovered=true; }
 void startPh(std::uint32_t seed) { phSeed=seed; ph.generate(seed); }
 bool completePh(int index) { if(ph.select(index)) { return true; } return false; }
 bool tryCompleteRatio() { if(ratioScore(ratio)>=kRatioSuccessThreshold) { ratioComplete=true; return true; } return false; }
 // Rewards due (the Session grants them; these flags prevent double-grant).
 bool calibratedTareDue() const { return ph.complete && !calibratedTareGranted; }
 bool precisionTareDue() const { return (phHappinessStage==2 || phHappinessStage==3 || phHappinessStage==4) && !precisionTareGranted; }
 bool overfittedXpDue() const { return (overfittedStage==3 || overfittedStage==4) && !overfittedXpGranted; }
 bool ramenExeXpDue() const { return (ramenExeStage==3 || ramenExeStage==4 || ramenExeStage==5) && !ramenExeXpGranted; }
 void markCalibratedTareGranted() { calibratedTareGranted=true; }
 void markPrecisionTareGranted() { precisionTareGranted=true; }
 void markOverfittedXpGranted() { overfittedXpGranted=true; }
 void markRamenExeXpGranted() { ramenExeXpGranted=true; }
};
inline bool validTechnocopia(const Technocopia& t) {
 if(t.ph.correctIndex<-1 || t.ph.correctIndex>2 || t.ph.selected<-1 || t.ph.selected>2) return false;
 for(const auto& s:t.ph.samples) if(!std::isfinite(s.truePh) || s.truePh<0 || s.truePh>14) return false;
 if(t.ratio.brothVolume<2 || t.ratio.brothVolume>6 || t.ratio.tare<1 || t.ratio.tare>5 || t.ratio.salt<1 || t.ratio.salt>5 || t.ratio.fat<1 || t.ratio.fat>5 || t.ratio.extraction<5 || t.ratio.extraction>20 || t.ratio.temperature<1 || t.ratio.temperature>5 || t.ratio.umami<1 || t.ratio.umami>5 || t.ratio.aromaOil<1 || t.ratio.aromaOil>5) return false;
 if(t.overfittedStage<0 || t.overfittedStage>4 || t.phHappinessStage<0 || t.phHappinessStage>4 || t.ramenExeStage<0 || t.ramenExeStage>5) return false;
 return true;
}
inline std::string saveTechnocopia(const Technocopia& t) {
 std::ostringstream s; s.imbue(std::locale::classic()); s<<std::setprecision(std::numeric_limits<float>::max_digits10);
 s<<(t.discovered?1:0)<<' '<<t.phSeed<<' '<<t.ph.correctIndex<<' '<<t.ph.selected<<' '<<(t.ph.complete?1:0);
 for(const auto& sm:t.ph.samples) s<<' '<<sm.truePh;
 s<<' '<<t.ratio.brothVolume<<' '<<t.ratio.tare<<' '<<t.ratio.salt<<' '<<t.ratio.fat<<' '<<t.ratio.extraction<<' '<<t.ratio.temperature<<' '<<t.ratio.umami<<' '<<t.ratio.aromaOil<<' '<<(t.ratioComplete?1:0);
 s<<' '<<t.overfittedStage<<' '<<t.phHappinessStage<<' '<<t.ramenExeStage<<' '<<(t.calibratedTareGranted?1:0)<<' '<<(t.precisionTareGranted?1:0)<<' '<<(t.overfittedXpGranted?1:0)<<' '<<(t.ramenExeXpGranted?1:0);
 const auto payload=s.str(); return "RTTECHNO 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadTechnocopia(const std::string& text,Technocopia& destination) {
 if(text.size()>2048) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTTECHNO" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 Technocopia t; int disc{-1},comp{-1},rc{-1},ctg{-1},ptg{-1},oxg{-1},rxg{-1};
 if(!(s>>disc>>t.phSeed>>t.ph.correctIndex>>t.ph.selected>>comp)) return false;
 for(auto& sm:t.ph.samples) if(!(s>>sm.truePh)) return false;
 if(!(s>>t.ratio.brothVolume>>t.ratio.tare>>t.ratio.salt>>t.ratio.fat>>t.ratio.extraction>>t.ratio.temperature>>t.ratio.umami>>t.ratio.aromaOil>>rc)) return false;
 if(!(s>>t.overfittedStage>>t.phHappinessStage>>t.ramenExeStage>>ctg>>ptg>>oxg>>rxg)) return false;
 if(disc<0 || disc>1 || comp<0 || comp>1 || rc<0 || rc>1 || ctg<0 || ctg>1 || ptg<0 || ptg>1 || oxg<0 || oxg>1 || rxg<0 || rxg>1) return false;
 t.discovered=disc==1; t.ph.complete=comp==1; t.ratioComplete=rc==1;
 t.calibratedTareGranted=ctg==1; t.precisionTareGranted=ptg==1; t.overfittedXpGranted=oxg==1; t.ramenExeXpGranted=rxg==1;
 s>>std::ws; if(!s.eof() || !validTechnocopia(t)) return false;
 destination=t; return true;
}
}
