// Historical fact registry (Historical Worcester, Part XXVIII).
// One structured record per real-world reference, keeping verified fact
// separate from fictional game lore. Rules enforced here and by tests:
// - Do not fabricate historical facts; do not invent exact dates.
// - Do not treat fictional ramen lore as real Worcester history.
// - Do not store a contemporary operating-status claim as a permanent
//   fact. An entry whose real-world status changes keeps verification
//   Fictionalized or NotAsserted, never SourceVerified, for that claim.
// - The game's Hurricane Betty's is an alternate-universe fictionalized
//   representation. No real recent events are referenced in-game.
#pragma once
#include <array>
#include <cstring>
namespace ramen {
enum class HistoricalVerification { SourceVerified, PeriodOnly, Fictionalized, NotAsserted };
// The in-game slogan for Hurricane Betty's, exact (directive Part V).
// It is a fictional parody, not an authentic past advertisement.
inline constexpr const char* kHurricaneBettysSlogan="SAVING THE WORLD ONE BOWL AT A TIME";
struct HistoricalLandmark {
 const char* id;
 const char* realName;
 const char* fictionalName;
 const char* realLocation;
 const char* period;
 const char* fact;
 const char* fictionalChanges[4];
 int fictionalChangeCount;
 HistoricalVerification verification;
 const char* source;
};
inline constexpr std::array<HistoricalLandmark,2> kHistoricalLandmarks{{
 {"miss_worcester_diner","Miss Worcester Diner","Miss Ramen","302 Southbridge Street, Worcester, Massachusetts","mid_20th_century",
  "Built in 1948 by the Worcester Lunch Car Company as diner #812, delivered June 14, 1948; listed on the National Register of Historic Places in 2003; the company used it as a showroom diner across the street from its factory.",
  {"serves ramen","fictional staff and menu","fictional interior layout","in-game name Miss Ramen"},4,
  HistoricalVerification::SourceVerified,
  "U.S. National Register of Historic Places ref 03001178; Miss Worcester Diner (Wikipedia). Verified 2026-11-07."},
 {"hurricane_bettys","Hurricane Betty's","Hurricane Betty's","350 Southbridge Street, Worcester, Massachusetts","contemporary",
  "Adult entertainment establishment at 350 Southbridge Street. The game's representation is an alternate-universe fictionalization; no current operating status is asserted and no real recent events are referenced.",
  {"fictional slogan SAVING THE WORLD ONE BOWL AT A TIME","unexplained exemption from the ramen rule","fictional staff; no real employees depicted","fictional exterior and interior layout"},4,
  HistoricalVerification::Fictionalized,
  "Address verified via public business listing, 2026-11-07. Operating status deliberately NOT asserted; see docs/historical_worcester.md."}
}};
inline constexpr int kHistoricalLandmarkCount=2;
// The ramen rule (Part II): every commercial storefront sells ramen
// except Hurricane Betty's, the sole exempt establishment.
inline bool landmarkExemptFromRamenRule(const char* id) {
 return id!=nullptr && std::strcmp(id,"hurricane_bettys")==0;
}
inline const HistoricalLandmark* historicalLandmarkById(const char* id) {
 if(id==nullptr) return nullptr;
 for(const auto& l:kHistoricalLandmarks) if(std::strcmp(l.id,id)==0) return &l;
 return nullptr;
}
inline bool validHistoricalRegistry() {
 for(int i=0;i<kHistoricalLandmarkCount;i++) {
  const auto& l=kHistoricalLandmarks[static_cast<std::size_t>(i)];
  if(l.id==nullptr || !*l.id || l.realName==nullptr || !*l.realName || l.fictionalName==nullptr || !*l.fictionalName ||
     l.realLocation==nullptr || !*l.realLocation || l.period==nullptr || !*l.period || l.fact==nullptr || !*l.fact ||
     l.source==nullptr || !*l.source || l.fictionalChangeCount<0 || l.fictionalChangeCount>4) return false;
  for(int j=i+1;j<kHistoricalLandmarkCount;j++) if(std::strcmp(l.id,kHistoricalLandmarks[static_cast<std::size_t>(j)].id)==0) return false;
  for(int c=0;c<l.fictionalChangeCount;c++) if(l.fictionalChanges[static_cast<std::size_t>(c)]==nullptr || !*l.fictionalChanges[static_cast<std::size_t>(c)]) return false;
  // No fact may assert a current operating status.
  if(std::strstr(l.fact,"currently operating")!=nullptr || std::strstr(l.fact,"open now")!=nullptr) return false;
 }
 // Miss Ramen's history is source-verified; Betty's status is not.
 const auto* diner=historicalLandmarkById("miss_worcester_diner");
 const auto* bettys=historicalLandmarkById("hurricane_bettys");
 if(diner==nullptr || diner->verification!=HistoricalVerification::SourceVerified) return false;
 if(bettys==nullptr || bettys->verification==HistoricalVerification::SourceVerified) return false;
 if(!landmarkExemptFromRamenRule("hurricane_bettys") || landmarkExemptFromRamenRule("miss_worcester_diner")) return false;
 return true;
}
} // namespace ramen
