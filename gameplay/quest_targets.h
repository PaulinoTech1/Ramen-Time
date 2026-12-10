// Quest target resolver (R1 data model, step M3, Option A). The ONE
// home that turns a QuestTarget role into display data: (display name,
// area, position, marker shape). Surfaces never resolve targets
// themselves; they call resolveQuestTarget and compose from what it
// returns, so the journal, the map, and guidance cannot name different
// things for the same role.
//
// Resolution order, identical for every surface: resolve the role
// from the owning tables, apply discovery gating INSIDE the resolver
// (boss discovered, area visited), then compose. Gating never lives
// in a surface, so a gating bug is fixed once, here.
//
// Place naming converges here (design D6). The five competing
// sources are all resolver inputs and none is read directly by a
// surface for target display: bossVenue labels and BossDef arena and
// district strings fold into one venue lookup keyed by (area, venue
// key); guidanceAreaName supplies the F2 district dedup rule for
// boss targets without a venue; areaShortName (the kAreas derivation)
// names Place targets; areaShortPhrase supplies the prepositional
// place clauses. The known Canal disagreement is carried, not hidden:
// areaShortName says "Canal Ramen District" while guidanceAreaName
// and areaShortPhrase say "Canal District". The resolver does not
// invent a fifth name; the disagreement is now visible in this one
// file, and the resolver tests pin the exact Canal pair.
//
// Gating rules, pinned by tests/r1_resolver_tests.cpp:
// - BossGate: the boss name shows only once discovered (Susano: the
//   secret-gate flag or the per-boss flag); otherwise the generic
//   form ("A seal holder" for regional chickens, "A boss" for the
//   rest), following the guidance patterns in Session. Place info
//   (venue, district, position) shows only when the boss area has
//   been visited; a venue names a place, never a boss, so it shows
//   for an undiscovered boss in a visited area, as guidance does.
// - Place, Venue, Circle: an unvisited area suppresses the name to
//   "???", following the map convention, and suppresses position.
// - Npc: the person's name always shows (the quest names them); the
//   area and position suppress to "???" / absent in an unvisited
//   area, because the location is what the player has not learned.
// - C2 scrub: no composed name or venue may name a boss unless the
//   target is a discovered BossGate. The scrub runs on every branch,
//   so a legacy story key that names a boss degrades to a generic
//   form instead of leaking. Stage text safety is the M1 validation
//   rule; this scrub covers composed resolver output.
// - Marker shape uses symbol plus text, never hue alone: "[person]",
//   "[place]", "[boss]", "[gate]", "[area]", "[circle]", "[?]" when
//   the target is fully suppressed, "" when there is no target.
//
// M4 extension (directed mode + seal composition fields): guidance
// directs the player TO a target, so it names the destination area
// even when unvisited: the Recovery errand names Southbridge Street
// from the Market, and the seal lines name unvisited districts.
// That is the pinned behavior (tests/r1_guidance_map_tests.cpp),
// and the journal's visit gating cannot reproduce it. A directed
// context (QuestTargetContext.directed) therefore shows area and
// place names for unvisited areas, in every branch, while boss
// names stay gated on discovery and positions stay gated on
// visited exactly as before. Directed mode changes names only.
// The seal line also needs the district string, the district/area
// dedup verdict, and the venue presence flag as separate values;
// those ride the new ResolvedTarget fields below, computed inside
// the resolver from the same inputs. Non-directed resolution is
// unchanged: the M3 resolver tests pin it without directed set.
//
// Design gaps this header closes, each flagged: chat speakers
// (table 1) carry no area or position in their table, so the area
// comes from the profile home prose in kNpcProfiles and there is no
// position; legacy story keys (table 4) carry no area, so the caller
// supplies the record trigger area through QuestTargetContext;
// venue positions exist only for boss spots and the Canal table
// (-3, 2.4, stated in winter_romance.h and voice_text.h); no counter
// or Market entrance position constant exists, so those venues have
// no position rather than an invented one. Circle refs are 0 for the
// Convergence circle and 1 for the Miss Ramen door; no circle
// registry exists, so the two defs live here with positions from the
// world constants. No save, JNI, combat, canon, or mission change:
// this header is pure display derivation over persisted state.
#pragma once
#include <array>
#include <string>
#include "boss_progress.h"
#include "conversations.h"
#include "quest_records.h"
#include "southbridge_npcs.h"
#include "walkup_speakers.h"
#include "world_map.h"
#include "world.h"
namespace ramen {
// What the resolver needs to gate on. Null world means no area has
// been visited; null bosses means no boss has been discovered. Both
// nulls fail closed. legacyArea is the record trigger area for
// legacy Npc keys (table 4), which carry no area of their own;
// Count means the key has no known area.
struct QuestTargetContext {
 const DistrictWorld* world=nullptr;
 const BossProgress* bosses=nullptr;
 AreaId legacyArea=AreaId::Count;
 // Directed (guidance) resolution: area and place names show even
 // for unvisited areas. Boss names and positions stay gated.
 bool directed=false;
};
inline bool targetAreaVisited(const QuestTargetContext& ctx,AreaId area) {
 // A corrupt area is never visited: shifting the mask by it is UB.
 if(ctx.world==nullptr || static_cast<int>(area)<0 || static_cast<int>(area)>=kWorldAreas) return false;
 return (ctx.world->visited&(1u<<static_cast<unsigned>(area)))!=0;
}
inline bool targetBossDiscovered(const QuestTargetContext& ctx,BossId id) {
 if(ctx.bosses==nullptr) return false;
 if(static_cast<int>(id)<0 || static_cast<int>(id)>=kBossCount) return false;
 if(id==BossId::SusanoChicken) return ctx.bosses->susanoDiscovered || ctx.bosses->bosses[static_cast<std::size_t>(id)].discovered;
 return ctx.bosses->bosses[static_cast<std::size_t>(id)].discovered;
}
// One resolved target: display name, area, position, marker shape,
// plus the composed place clause and venue label the journal needs
// to build its where line without reading any naming table itself.
struct ResolvedTarget {
 bool resolved=false;
 std::string name;
 AreaId area=AreaId::Count;
 std::string areaName;   // areaShortName, "???" when gated, "" when no area
 std::string areaPhrase; // areaShortPhrase, "???" when gated, "" when no area
 std::string venue;      // BossGate venue/district label, "" otherwise or when gated
 std::string district;   // BossGate district prose (M4), "" otherwise or when gated
 bool districtIsAreaName=false; // BossGate (M4): district equals the area name (F2 dedup)
 bool hasVenue=false;    // BossGate (M4): the boss has a venue label
 std::string place;      // composed place clause, "" when none, "???" when suppressed
 bool hasPosition=false;
 float x=0.f,z=0.f;
 const char* marker="";
 bool gated=false;       // some displayed value was suppressed by gating
 int gateSide=0;         // BossGate guarded gate side code, else 0
};
// --- Venue resolution: one lookup keyed by (area, venue key). ---
// Quest venues authored in M1 (kQuestRecords). Labels come from
// existing prose: "Kuru Kuru counter" (the counter prose and the old
// hints), "Worcester Public Market entrance" (the fortune scene at
// gameplay/fortune.h:7), "Copper Spoon Ramen table" (the winter
// table near Copper Spoon Ramen). Only the Canal table has a stated
// position; the counter and the entrance have no position constant
// anywhere in the tree, so they resolve without one.
struct VenueDef { AreaId area; const char* key; const char* label; bool hasPosition; float x; float z; };
inline constexpr std::array<VenueDef,3> kQuestVenues{{
 {AreaId::Market,"kuru_kuru_counter","Kuru Kuru counter",false,0.f,0.f},
 {AreaId::Market,"market_entrance","Worcester Public Market entrance",false,0.f,0.f},
 {AreaId::Canal,"copper_spoon_canal_table","Copper Spoon Ramen table",true,-3.f,2.4f},
}};
// Resolve a venue key in an area to its display label and optional
// position. Quest venues match first; otherwise the key must be a
// BossDef arenaId whose boss arena sits in the given area, and the
// label is the bossVenue label or, when the boss has no venue
// (Golden, pigs, Susano), the BossDef district string. A key that
// matches neither, or an arenaId in the wrong area, does not
// resolve: the caller falls back to area-only display.
inline bool resolveVenueLabel(AreaId area,const char* key,std::string& label,bool& hasPosition,float& x,float& z) {
 if(key==nullptr || *key==0) return false;
 for(const auto& v:kQuestVenues) {
  if(v.area==area && std::string(v.key)==key) { label=v.label; hasPosition=v.hasPosition; x=v.x; z=v.z; return true; }
 }
 for(const auto& def:kBossDefs) {
  if(def.arenaId!=nullptr && std::string(def.arenaId)==key) {
   if(bossMapArea(def.id)!=area) return false;
   const char* venue=bossVenue(def.id);
   label=venue!=nullptr?venue:def.district;
   hasPosition=bossSpotPosition(def.id,x,z);
   return true;
  }
 }
 return false;
}
// Chat speaker areas, from the profile home prose in kNpcProfiles
// (conversations.h): the cook at the Kuru Kuru counter (Market),
// Mira and Eli at the Canal table, Tess on the Market bowl route,
// Bram on the Canal towpath, the empty floor panel at the Market
// entrance fortune site. The chat table carries no area or position
// of its own; this mapping is the resolver's documented reading of
// the home strings, pinned by the resolver tests.
inline AreaId chatSpeakerArea(int index) {
 switch(index) {
  case 0: return AreaId::Market;
  case 1: case 2: return AreaId::Canal;
  case 3: return AreaId::Market;
  case 4: return AreaId::Canal;
  case 5: return AreaId::Market;
  default: return AreaId::Count;
 }
}
// Circle definitions (design 2.4 Circle kind). Ref 0 is the
// Convergence circle on Worcester Common; ref 1 is the Miss Ramen
// door on Southbridge Street. Positions are the world constants.
struct CircleDef { const char* label; AreaId area; float x; float z; };
inline const CircleDef* circleDef(int ref) {
 static constexpr CircleDef defs[2]={
  {"convergence circle",AreaId::WorcesterCommon,kConvergenceX,kConvergenceZ},
  {"Miss Ramen",AreaId::SouthbridgeStreet,kMissRamenX,kMissRamenZ},
 };
 if(ref<0 || ref>=2) return nullptr;
 return &defs[ref];
}
inline const char* undiscoveredBossName(const BossDef& def) {
 return std::string(def.tier)=="regional"?"A seal holder":"A boss";
}
// The C2 scrub: a composed name or venue that names a boss is
// replaced by the kind-generic form unless the caller allows boss
// names (a discovered BossGate only). Returns true when it fired.
inline bool scrubBossName(std::string& text,bool bossNameAllowed,const char* generic) {
 if(bossNameAllowed || !questTextNamesBoss(text.c_str())) return false;
 text=generic;
 return true;
}
inline ResolvedTarget resolveQuestTarget(const QuestTarget& t,const QuestTargetContext& ctx) {
 ResolvedTarget r;
 if(t.kind==TargetKind::BossGate) r.gateSide=t.side;
 switch(t.kind) {
  case TargetKind::None: return r;
  case TargetKind::Npc: {
   std::string name;
   AreaId area=AreaId::Count;
   bool hasPosition=false;
   float x=0.f,z=0.f;
   switch(t.table) {
    case 0: {
     if(t.ref<0 || t.ref>=kNpcCount) return r;
     const auto& def=kNpcDefs[static_cast<std::size_t>(t.ref)];
     name=def.name;
     // The Geno header rule, same composition as the guide and the
     // defeat lesson (session.h): name plus the full title in
     // parentheses. Only Geno carries a title in the roster.
     if(def.title!=nullptr && *def.title!=0) { name+=" ("; name+=def.title; name+=")"; }
     area=def.area; hasPosition=true; x=def.x; z=def.z;
     break;
    }
    case 1: {
     if(t.ref<0 || t.ref>=kChatSpeakers) return r;
     name=kChatNames[static_cast<std::size_t>(t.ref)];
     area=chatSpeakerArea(t.ref);
     break;
    }
    case 2: {
     if(t.ref<0 || t.ref>=kWalkupSpeakerCount) return r;
     name=walkupName(t.ref);
     const auto& spot=kWalkupSpots[static_cast<std::size_t>(t.ref)];
     area=spot.area; hasPosition=true; x=spot.x; z=spot.z;
     break;
    }
    case 3: {
     if(t.ref<0 || t.ref>=kSouthbridgeNpcCount) return r;
     const auto& def=kSouthbridgeNpcDefs[static_cast<std::size_t>(t.ref)];
     name=def.name; area=AreaId::SouthbridgeStreet; hasPosition=true; x=def.x; z=def.z;
     break;
    }
    case 4: {
     if(t.key==nullptr || *t.key==0) return r;
     name=t.key;
     // A corrupt legacy area carries no place, like Count.
     area=static_cast<int>(ctx.legacyArea)>=0 && static_cast<int>(ctx.legacyArea)<kWorldAreas?ctx.legacyArea:AreaId::Count;
     break;
    }
    default: return r;
   }
   // A person's name never leaks a boss name: scrub unconditionally.
   if(scrubBossName(name,false,"Someone")) r.gated=true;
   r.name=name; r.area=area; r.marker="[person]";
   if(area==AreaId::Count) { r.resolved=true; return r; }
   const bool visited=targetAreaVisited(ctx,area);
   if(visited || ctx.directed) {
    r.areaName=areaShortName(area); r.areaPhrase=areaShortPhrase(area); r.place=r.areaPhrase;
    if(visited) { r.hasPosition=hasPosition; r.x=x; r.z=z; }
   } else {
    r.areaName="???"; r.areaPhrase="???"; r.place="???"; r.gated=true;
   }
   r.resolved=true;
   return r;
  }
  case TargetKind::Venue: {
   if(t.ref<0 || t.ref>=kWorldAreas) return r;
   const auto area=static_cast<AreaId>(t.ref);
   std::string label; bool hasPosition=false; float x=0.f,z=0.f;
   if(!resolveVenueLabel(area,t.key,label,hasPosition,x,z)) return r;
   if(scrubBossName(label,false,"???")) r.gated=true;
   r.area=area;
   const bool visited=targetAreaVisited(ctx,area);
   if(visited || ctx.directed) {
    r.name=label; r.areaName=areaShortName(area); r.areaPhrase=areaShortPhrase(area); r.place=r.areaPhrase;
    if(visited) { r.hasPosition=hasPosition; r.x=x; r.z=z; }
    r.marker="[place]";
   } else {
    r.name="???"; r.areaName="???"; r.areaPhrase="???"; r.place="???"; r.marker="[?]"; r.gated=true;
   }
   r.resolved=true;
   return r;
  }
  case TargetKind::BossGate: {
   if(t.ref<0 || t.ref>=kBossCount) return r;
   const auto id=static_cast<BossId>(t.ref);
   const BossDef* def=bossDef(id);
   if(def==nullptr) return r;
   const bool discovered=targetBossDiscovered(ctx,id);
   const auto area=bossMapArea(id);
   r.area=area;
   r.name=discovered?def->displayName:undiscoveredBossName(*def);
   // The name is generic unless discovered; scrub anyway so a
   // registry edit that put a boss name in the generic form cannot
   // leak through this branch either.
   if(scrubBossName(r.name,discovered,undiscoveredBossName(*def))) r.gated=true;
   if(!discovered) r.gated=true;
   r.marker=t.side!=0?"[gate]":"[boss]";
   if(area==AreaId::Count) { r.resolved=true; return r; } // Susano: no map area, no place
   const bool visited=targetAreaVisited(ctx,area);
   if(visited || ctx.directed) {
    r.areaName=areaShortName(area); r.areaPhrase=areaShortPhrase(area);
    // The seal composition fields (M4): the district string, the F2
    // dedup verdict (the district IS the area name), and venue
    // presence. The district is place prose, so it shows for an
    // undiscovered boss exactly as the venue does; the scrub still
    // applies, so a registry edit that put a boss name in a district
    // cannot leak through guidance.
    r.districtIsAreaName=std::string(def->district)==guidanceAreaName(area);
    r.district=def->district;
    if(scrubBossName(r.district,discovered,"")) r.gated=true;
    const char* venue=bossVenue(id);
    r.hasVenue=venue!=nullptr;
    if(venue!=nullptr) {
     r.venue=venue;
     if(scrubBossName(r.venue,discovered,"")) r.gated=true;
     if(!r.venue.empty()) r.place=std::string("at the ")+r.venue+", "+r.areaPhrase;
     else r.place=r.areaPhrase;
    } else {
     // No venue: the district string, with the F2 dedup rule from
     // guidance (do not repeat the district when it IS the area
     // name, compared through guidanceAreaName).
     r.venue=def->district;
     if(scrubBossName(r.venue,discovered,"")) r.gated=true;
     if(r.venue.empty()) r.place=r.areaPhrase;
     else if(r.districtIsAreaName) r.place=r.areaPhrase;
     else r.place=std::string("at ")+r.venue+", "+r.areaPhrase;
    }
    float x=0.f,z=0.f;
    if(visited && discovered && bossSpotPosition(id,x,z)) { r.hasPosition=true; r.x=x; r.z=z; }
   } else {
    r.areaName="???"; r.areaPhrase="???"; r.place="???"; r.gated=true;
   }
   r.resolved=true;
   return r;
  }
  case TargetKind::Place: {
   if(t.ref<0 || t.ref>=kWorldAreas) return r;
   const auto area=static_cast<AreaId>(t.ref);
   r.area=area;
   if(targetAreaVisited(ctx,area) || ctx.directed) {
    r.name=areaShortName(area); r.areaName=r.name; r.areaPhrase=areaShortPhrase(area); r.marker="[area]";
   } else {
    r.name="???"; r.areaName="???"; r.areaPhrase="???"; r.marker="[?]"; r.gated=true;
   }
   r.resolved=true;
   return r;
  }
  case TargetKind::Circle: {
   const CircleDef* def=circleDef(t.ref);
   if(def==nullptr) return r;
   r.area=def->area;
   const bool visited=targetAreaVisited(ctx,def->area);
   if(visited || ctx.directed) {
    r.name=def->label; r.areaName=areaShortName(def->area); r.areaPhrase=areaShortPhrase(def->area); r.place=r.areaPhrase;
    if(visited) { r.hasPosition=true; r.x=def->x; r.z=def->z; }
    r.marker="[circle]";
   } else {
    r.name="???"; r.areaName="???"; r.areaPhrase="???"; r.place="???"; r.marker="[?]"; r.gated=true;
   }
   if(scrubBossName(r.name,false,"???")) r.gated=true;
   r.resolved=true;
   return r;
  }
 }
 return r;
}
} // namespace ramen
