// HISTORICAL NPCS (Historical Worcester M16). The Southbridge Street
// locals know their street: each one knows one or two of the three
// examinable sites on Southbridge Street (Miss Ramen, the Totality wall,
// Hurricane Betty's) and talks about them. Talking to a local appends
// one history remark to the usual rotating line:
//  - a site the player HAS discovered but the local has not commented on
//    yet gets its comment line, once, with one verified fact from the
//    registry (the fact anchor in the table must appear in the comment);
//  - a site the player has NOT discovered yet gets a hint line, a nudge
//    toward the site that never gives the fact away and never gives a
//    position. The street text already names all three sites and tells
//    the player to examine them, so naming the site in a hint is
//    consistent with the in-world text; the stricter never-name rule
//    belongs to the historical map listing (M15), not to NPC chatter.
// Comments are told once per (local, site) pair and persist (RTHISTNPC
// 1); hints repeat until the site is discovered. No reward, no quest,
// no achievement, no Domain unlock. The locals themselves are not NPC
// memory subjects (M6); the memory-visible outcome of this milestone
// is RecognizedMural, recorded on the roster NPC the player talks to
// after examining the Totality wall (see recordNpcTalkMemory).
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <sstream>
#include <string>
#include "southbridge_npcs.h"
#include "historical_map.h"
namespace ramen {
struct HistoricalNpcKnowledge {
 SouthbridgeNpcId npc;
 const char* siteId;
 const char* hint; // undiscovered: a nudge, no verified fact, no position
 const char* comment; // discovered: one verified fact, told once
 const char* factAnchor; // substring the comment must carry (test-enforced)
};
inline constexpr std::array<HistoricalNpcKnowledge,8> kHistoricalNpcKnowledge{{
 {SouthbridgeNpcId::JuneCook,"miss_ramen","You haven't really looked at the car yet. Go look at it properly.","Diner #812, built 1948. Same number as the house bowl, and the car still wears it.","1948"},
 {SouthbridgeNpcId::JuneCook,"totality","Look at the wall across the street when you cross. The faces are worth the look.","Kai Griffiths and Ryan Gardell painted those faces in 2017. The wall watches the street back.","2017"},
 {SouthbridgeNpcId::RosaFormer,"miss_ramen","That car has been here longer than I have. Go look at it.","That car rolled in here in 1948, diner #812. Older than every kitchen on this street.","1948"},
 {SouthbridgeNpcId::RosaFormer,"bettys","Betty's is the one place on this street that isn't ramen. Read the sign.","Betty's sits at 350 Southbridge Street. One bowl, no choosing, and the sign means every word of it.","350 Southbridge"},
 {SouthbridgeNpcId::TomasLineCook,"miss_ramen","June's car is older than the ramen. Go look at it.","June's car is a 1948 lunch car, diner #812. The broth tastes like it means it.","1948"},
 {SouthbridgeNpcId::TomasLineCook,"totality","The wall in the middle of the street. Faces. Go stand under it a minute.","Two painters, one wall of faces, 2017. You stand there long enough, it stands with you.","2017"},
 {SouthbridgeNpcId::EddieRegular,"bettys","You're standing outside the best seat in Worcester. Go read the sign.","350 Southbridge Street. One bowl. That's the whole menu and the whole point.","350 Southbridge"},
 {SouthbridgeNpcId::EddieRegular,"totality","The faces on the wall. I see them every day. You should too.","Faces on the wall since 2017, Kai Griffiths and Ryan Gardell. I walk past them every day and they still catch me.","2017"},
}};
inline constexpr int kHistoricalNpcKnowledgeCount=8;
inline int historicalNpcKnowledgeCount(SouthbridgeNpcId id) {
 int n=0;
 for(const auto& k:kHistoricalNpcKnowledge) if(k.npc==id) ++n;
 return n;
}
inline int historicalNpcSiteKnowerCount(const char* siteId) {
 if(siteId==nullptr) return 0;
 int n=0;
 for(const auto& k:kHistoricalNpcKnowledge) if(std::strcmp(k.siteId,siteId)==0) ++n;
 return n;
}
// The knowledge table is valid: every site resolves in the historical
// map, every local knows one or two sites, every site is known by at
// least one local, every comment carries its verified fact anchor, and
// no hint gives that fact away.
inline bool validHistoricalNpcKnowledge() {
 for(int i=0;i<kHistoricalNpcKnowledgeCount;i++) {
  const auto& k=kHistoricalNpcKnowledge[static_cast<std::size_t>(i)];
  if(k.siteId==nullptr || historicalMapSiteById(k.siteId)==nullptr) return false;
  if(k.hint==nullptr || !*k.hint || k.comment==nullptr || !*k.comment || k.factAnchor==nullptr || !*k.factAnchor) return false;
  if(std::strstr(k.comment,k.factAnchor)==nullptr) return false;
  if(std::strstr(k.hint,k.factAnchor)!=nullptr) return false;
  for(int j=i+1;j<kHistoricalNpcKnowledgeCount;j++) {
   const auto& o=kHistoricalNpcKnowledge[static_cast<std::size_t>(j)];
   if(o.npc==k.npc && std::strcmp(o.siteId,k.siteId)==0) return false;
  }
 }
 for(int n=0;n<kSouthbridgeNpcCount;n++) {
  const int known=historicalNpcKnowledgeCount(static_cast<SouthbridgeNpcId>(n));
  if(known<1 || known>2) return false;
 }
 for(const auto& s:kHistoricalMapSites) {
  if(s.area!=AreaId::SouthbridgeStreet) continue;
  if(historicalNpcSiteKnowerCount(s.siteId)<1) return false;
 }
 return true;
}
struct HistoricalNpcs {
 // One told bit per knowledge-table entry: the comment for that
 // (local, site) pair has been given and never repeats.
 std::uint8_t toldMask{};
 bool told(int entry) const { return entry>=0 && entry<kHistoricalNpcKnowledgeCount && (toldMask&(1u<<static_cast<unsigned>(entry)))!=0; }
 // The history remark for talking to a local: a comment for a known
 // site the player has discovered but this local has not commented on
 // yet (told once, in table order), else a hint for a known site the
 // player has not discovered yet, else nothing. A comment marks its
 // entry told when it is returned.
 const char* remarkFor(SouthbridgeNpcId id,const HistoricalMap& map) {
  for(int i=0;i<kHistoricalNpcKnowledgeCount;i++) {
   const auto& k=kHistoricalNpcKnowledge[static_cast<std::size_t>(i)];
   if(k.npc!=id || !map.discovered(k.siteId) || told(i)) continue;
   toldMask|=(std::uint8_t)(1u<<static_cast<unsigned>(i));
   return k.comment;
  }
  for(int i=0;i<kHistoricalNpcKnowledgeCount;i++) {
   const auto& k=kHistoricalNpcKnowledge[static_cast<std::size_t>(i)];
   if(k.npc!=id || map.discovered(k.siteId)) continue;
   return k.hint;
  }
  return nullptr;
 }
};
inline bool validHistoricalNpcs(const HistoricalNpcs& h) {
 (void)h;
 return true;
}
// RTHISTNPC 1: versioned, bounded, transactional. One number: the told
// mask over the eight knowledge-table entries. An absent record means
// no comment has been told yet (existing saves migrate with nothing told).
inline std::string saveHistoricalNpcs(const HistoricalNpcs& h) {
 const auto payload=std::to_string(static_cast<int>(h.toldMask));
 return "RTHISTNPC 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadHistoricalNpcs(const std::string& text,HistoricalNpcs& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTHISTNPC" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 HistoricalNpcs r; int mask{-1};
 if(!(s>>mask)) return false;
 if(mask<0 || mask>255) return false;
 r.toldMask=static_cast<std::uint8_t>(mask);
 s>>std::ws; if(!s.eof() || !validHistoricalNpcs(r)) return false;
 if(text!=saveHistoricalNpcs(r)) return false; // canonical only (depth 6)
 destination=r; return true;
}
} // namespace ramen
