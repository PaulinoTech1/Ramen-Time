// HISTORICAL EASTER EGGS (Historical Worcester M7). Small plaques and
// markers in the existing districts, each carrying one verified Worcester
// fact from the historical fact registry (gameplay/historical_landmarks.h).
// An environmental interaction, not an enemy, not a boss, not required
// for the campaign: Square near a plaque reads it. The first read
// discovers the plaque and records it in the field guide (RTHISTEGG 1);
// a reread says so. No reward, no achievement, no quest. Every fact
// below paraphrases its registry entry; the registry holds the verified
// wording and the source. Nothing here asserts a current operating
// status, and nothing invents a quotation or a date.
#pragma once
#include "world.h"
#include "historical_landmarks.h"
namespace ramen {
enum class EasterEggId { Smiley, Valentines, Convention1850, TurtlePlaque, Salisbury, CanalMarker, TripleDeckers, ElmPark, Count };
struct EasterEggDef {
 EasterEggId id;
 const char* eggId;
 const char* registryId;
 AreaId area;
 float x,z;
 const char* title;
};
// The eight eggs, in field-guide order. Positions are clear of the
// fixed radius-2 triggers in their area (boss houses, Turtle Boy, Miss
// Ramen, Betty's, the Totality wall, the Convergence circle, the Golden
// rematch, the Common examine) and of the fixed roster NPCs: the closest
// approaches are the fountain plaque 2.24 from Turtle Boy, the valentine
// plaque 2.83 from Silas, and the three-decker marker 2.83 from Ana and
// Ben. The Canal marker sits at (0,-2) because Priya stands at (0,2).
// The 1850 convention marker sits 3.0 from the Common examine at (-5,-2);
// the fixed landmarks route before the eggs, so a press between them
// examines the Common. The Stuggle Brother wanders Kelley Square, so the
// egg routes before him.
inline constexpr std::array<EasterEggDef,8> kHistoricalEasterEggs{{
 {EasterEggId::Smiley,"smiley","smiley_face",AreaId::Market,0.f,2.f,"Smiley face plaque"},
 {EasterEggId::Valentines,"valentines","howland_valentines",AreaId::Market,3.f,2.f,"Valentine card plaque"},
 {EasterEggId::Convention1850,"convention1850","womens_rights_1850",AreaId::WorcesterCommon,-2.f,-2.f,"1850 convention marker"},
 {EasterEggId::TurtlePlaque,"turtle_plaque","burnside_fountain",AreaId::WorcesterCommon,2.f,1.f,"Burnside Fountain plaque"},
 {EasterEggId::Salisbury,"salisbury","salisbury_mansion",AreaId::PortlandStreet,2.f,-2.f,"Salisbury Mansion marker"},
 {EasterEggId::CanalMarker,"canal_marker","blackstone_canal",AreaId::Canal,0.f,-2.f,"Blackstone Canal marker"},
 {EasterEggId::TripleDeckers,"triple_deckers","triple_deckers",AreaId::KelleySquare,2.f,2.f,"Three-decker row"},
 {EasterEggId::ElmPark,"elm_park","elm_park",AreaId::WorcesterCommon,-2.f,2.f,"Elm Park marker"}
}};
inline constexpr int kHistoricalEasterEggCount=8;
inline constexpr unsigned easterEggBit(EasterEggId id) { return 1u<<static_cast<unsigned>(id); }
inline const EasterEggDef* easterEggDefById(const char* eggId) {
 if(eggId==nullptr) return nullptr;
 for(const auto& e:kHistoricalEasterEggs) if(std::strcmp(e.eggId,eggId)==0) return &e;
 return nullptr;
}
struct HistoricalEasterEggs {
 // Persistent discovery: one bit per egg, in kHistoricalEasterEggs order.
 std::array<bool,8> found{};
 int totalExamined{};
 // Transient interaction state (not persisted; a save mid-read cancels it
 // cleanly on load).
 bool active{};
 int activePlayer{-1};
 int activeEgg{-1};
 bool lastWasReread{};
 int dialogueTicks{};
 static constexpr float kEggRadius=1.5f;
 int foundCount() const { int n=0; for(bool f:found) if(f) ++n; return n; }
 unsigned foundMask() const { unsigned m=0; for(int i=0;i<8;i++) if(found[static_cast<std::size_t>(i)]) m|=1u<<static_cast<unsigned>(i); return m; }
 bool allFound() const { return foundCount()==kHistoricalEasterEggCount; }
 // The nearest undiscovered-or-not plaque within radius 1.5 of the walker
 // in this area, or -1. Ties go to the earlier field-guide entry.
 int nearestEgg(float x,float z,AreaId area) const {
  int best=-1; float bestD=1e9f;
  for(int i=0;i<kHistoricalEasterEggCount;i++) {
   const auto& e=kHistoricalEasterEggs[static_cast<std::size_t>(i)];
   if(e.area!=area) continue;
   const float dx=x-e.x,dz=z-e.z,d=dx*dx+dz*dz;
   if(d<=2.25f && d<bestD) { best=i; bestD=d; }
  }
  return best;
 }
 // Begin a read. The first read discovers the plaque; a later read is a
 // reread. Returns false if a read is already active.
 bool interact(int player,int egg,unsigned presence) {
  if(active || player<0 || player>=12 || egg<0 || egg>=kHistoricalEasterEggCount) return false;
  active=true; activePlayer=player; activeEgg=egg;
  lastWasReread=found[static_cast<std::size_t>(egg)];
  found[static_cast<std::size_t>(egg)]=true;
  totalExamined=std::min(100000,totalExamined+1);
  dialogueTicks=240;
  (void)presence;
  return true;
 }
 void stepInteraction() {
  if(!active) return;
  dialogueTicks=std::clamp(dialogueTicks,0,100000); // soak depth 4: corrupt ticks cannot overflow or pin the dialogue
  if(--dialogueTicks<=0) { active=false; activePlayer=-1; activeEgg=-1; }
 }
 // The current plaque text: the initiating player's line, then the
 // verified fact. A second present player supplies the companion line.
 std::string text(unsigned presence) const {
  if(!active || activeEgg<0 || activeEgg>=kHistoricalEasterEggCount) return "";
  const auto& e=kHistoricalEasterEggs[static_cast<std::size_t>(activeEgg)];
  const std::string p="PLAYER "+std::to_string(activePlayer+1);
  const bool multiplayer=(presence&~ (1u<<static_cast<unsigned>(activePlayer)))!=0;
  const std::string second=companionLabel(presence,activePlayer);
  std::string head;
  if(lastWasReread) head=p+": \"Already in the field guide, but worth another read.\"\n";
  else head=p+": \"A plaque. Worcester really does label everything.\"\n";
  std::string body;
  switch(e.id) {
   case EasterEggId::Smiley:
    body="Harvey Ball drew the smiley face in 1963 for the State Mutual Life Assurance Company, to lift staff morale after a merger. Ten minutes of drawing, $45, and no trademark, and now it is everywhere.\n(The plaque adds: one eye is slightly larger than the other. That is how you know it is the real one.)";
    break;
   case EasterEggId::Valentines:
    body="Esther Howland of Worcester started making valentines in 1847, and by 1849 she was selling the first commercially produced American valentine cards. Mother of the American Valentine, and the American Antiquarian Society still holds the largest collection of her cards.";
    break;
   case EasterEggId::Convention1850:
    body="The first National Women's Rights Convention met in Brinley Hall, Worcester, on October 23 and 24, 1850. Paulina Wright Davis presided; over 900 people came to the first session. The hall was torn down in 1895; the site is the Commerce Building, 340 Main Street.";
    break;
   case EasterEggId::TurtlePlaque:
    body="The Burnside Fountain, Boy with a Turtle, was installed in 1912 from Harriet F. Burnside's $5,000 bequest for her father Samuel. Henry Bacon drew the basin, the same Bacon who drew the Lincoln Memorial, and Charles Y. Harvey began the figure; Sherry Edmundson Fry finished it. It stood in Central Square until 1969.";
    break;
   case EasterEggId::Salisbury:
    body="Salisbury Mansion was built in 1772 by merchant Stephen Salisbury, store below and dwelling above. In 1929 the whole house was moved from Lincoln Square to 40 Highland Street to save it from demolition. It opened in 1984 as Worcester's first historic house museum.";
    break;
   case EasterEggId::CanalMarker:
    body="The Blackstone Canal ran 45 miles from Worcester to Providence, built 1824 to 1828 with 49 granite locks. Its last toll came in 1848, a year after the Providence and Worcester Railroad opened, and the waterway was filled in where roads crossed it. The buried route still runs under this district.";
    break;
   case EasterEggId::TripleDeckers:
    body="Worcester is the likely origin of the three-decker, built 1870 to 1920 to house immigrant factory workers. Over 6,000 went up in the city and about 4,000 remain; between 1890 and 1900 they were half of everything built in Worcester.";
    break;
   default:
    body="Elm Park's first 27 acres were deeded to Worcester on March 17 and 20, 1854, by Levi Lincoln and John Hammond for $11,257, one of the first times an American city spent public money to buy land for a park. The plaque here claims it was the first; Hartford's Bushnell Park bought its land earlier the same year.";
    break;
  }
  std::string out=head+std::string(e.title)+": "+body;
  if(multiplayer) out+="\n"+second+": \"Worcester really is the city of 7 Bowls.\"";
  return out;
 }
};
inline bool validHistoricalEasterEggs(const HistoricalEasterEggs& m) {
 if(m.totalExamined<0 || m.totalExamined>100000) return false;
 if(m.activePlayer<-1 || m.activePlayer>11) return false;
 if(m.activeEgg<-1 || m.activeEgg>=kHistoricalEasterEggCount) return false;
 if(m.dialogueTicks<0) return false;
 return true;
}
inline std::string saveHistoricalEasterEggs(const HistoricalEasterEggs& m) {
 const auto payload=std::to_string(m.foundMask())+" "+std::to_string(m.totalExamined);
 return "RTHISTEGG 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadHistoricalEasterEggs(const std::string& text,HistoricalEasterEggs& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTHISTEGG" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 HistoricalEasterEggs m; int mask{-1};
 if(!(s>>mask>>m.totalExamined)) return false;
 if(mask<0 || mask>255) return false;
 for(int i=0;i<8;i++) m.found[static_cast<std::size_t>(i)]=(mask&(1<<i))!=0;
 s>>std::ws; if(!s.eof() || !validHistoricalEasterEggs(m)) return false;
 destination=m; return true;
}
} // namespace ramen
