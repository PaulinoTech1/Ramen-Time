// Boss registry: data-driven definitions for all 19 bosses in Ramen Time.
// The Fifteen Chickens / Susano Challenge expansion. Every boss has a
// stable string id (never an enum ordinal in saves), a district, a tier,
// a progression seal (regional chickens only), an arena, a reward, and a
// list of unique signature attack ids. The attack registry enforces the
// uniqueness requirement: the same signature attack id must never belong
// to two bosses, and validBossRegistry() rejects duplicates.
// This header is data + validation only; it does not run a fight. The
// Kettle Warden encounter lives in gameplay/bosses/kettle_warden.h and
// the generic encounter wrapper in gameplay/boss_encounter.h.
#pragma once
#include <array>
#include <cctype>
#include <cstdint>
#include <string>
#include <string_view>
namespace ramen {
// 19 distinct bosses. The Golden Chicken's three phases count as one
// boss; the Susano Chicken's five stages count as one boss.
enum class BossId : int {
 KettleWarden=0, CensusHen, Glassbeak, RailConductor, BrineMatriarch,
 ChalkComb, LatticeBantam, BlizzardBroody, OrchardHen, ChimneyRooster,
 Bellringer, ArchivistChick, BrothBroker, LanternFowl,
 GoldenChicken, // 14: the fifteenth main-campaign chicken
 ChashuEmperor, TonkotsuTitan, TruffleTyrant, // 15,16,17: optional pigs
 SusanoChicken, // 18: the secret superboss
 Count=19
};
inline constexpr int kBossCount=19;
inline constexpr int kRegionalChickenCount=14; // the fourteen seals
inline constexpr int kSealCount=14;
// A boss definition. `seal` is the progression seal id ("" when the boss
// grants no seal: pigs and Susano). `requiredForCampaign` is true for the
// fourteen regional chickens and the Golden Chicken only.
struct BossDef {
 BossId id;
 const char* idStr; // stable string id, e.g. "kettle_warden"
 const char* displayName;
 const char* species; // "chicken" or "pig"
 const char* tier; // "regional", "golden", "pig", "susano"
 const char* district; // the district the trigger stands in (guidanceAreaName form); thematic home institutions live in venue descriptors, not here
 bool requiredForCampaign;
 const char* seal; // e.g. "pressure_seal", or ""
 const char* arenaId;
 const char* reward; // the headline reward id
 std::array<const char*,20> attacks; // signature attack ids (all phases/stages)
 int attackCount;
};
inline constexpr std::array<BossDef,kBossCount> kBossDefs{{
 {BossId::KettleWarden,"kettle_warden","The Kettle Warden","chicken","regional","Canal District",true,"pressure_seal","canal_pressure_house","pressure_seal",{"pressure_debt","vacuum_snap","boiler_fatigue",nullptr},3},
 {BossId::CensusHen,"census_hen","The Census Hen","chicken","regional","Portland Street",true,"ledger_seal","downtown_ledger_office","ledger_seal",{"temporary_audit","unpaid_balance","red_tape",nullptr},3},
 {BossId::Glassbeak,"glassbeak","Glassbeak","chicken","regional","Worcester Common",true,"prism_seal","common_glass_garden","prism_seal",{"fractured_horizon","prism_walk","shattered_path",nullptr},3},
 {BossId::RailConductor,"rail_conductor","The Rail Conductor","chicken","regional","Union Station",true,"transit_seal","union_station_platform","transit_seal",{"departure_window","platform_transfer","missed_connection",nullptr},3},
 {BossId::BrineMatriarch,"brine_matriarch","The Brine Matriarch","chicken","regional","Quinsigamond Lake",true,"brine_seal","lake_shallows","brine_seal",{"salinity_front","undertow_spoon","floating_islands",nullptr},3},
 {BossId::ChalkComb,"chalk_comb","The Chalk Comb","chicken","regional","Worcester Common",true,"axiom_seal","clark_geometry_hall","axiom_seal",{"triangle_inequality","non_euclidean_detour","proof_by_contradiction",nullptr},3},
 {BossId::LatticeBantam,"lattice_bantam","The Lattice Bantam","chicken","regional","Norwich Street",true,"lattice_seal","wpi_machine_shop","lattice_seal",{"load_bearing_error","kinematic_chain","tolerance_stack",nullptr},3},
 {BossId::BlizzardBroody,"blizzard_broody","The Blizzard Broody","chicken","regional","Elm Park",true,"winter_seal","elm_park_snowfield","winter_seal",{"snowpack","whiteout_pursuit","ice_shear",nullptr},3},
 {BossId::OrchardHen,"orchard_hen","The Orchard Hen","chicken","regional","Quinsigamond Lake",true,"harvest_seal","green_hill_orchard","harvest_seal",{"root_claim","harvest_cycle","seed_exchange",nullptr},3},
 {BossId::ChimneyRooster,"chimney_rooster","The Chimney Rooster","chicken","regional","Southbridge Street",true,"soot_seal","vernon_hill_chimneyworks","soot_seal",{"soot_curtain","chimney_draft","flue_reversal",nullptr},3},
 {BossId::Bellringer,"bellringer","The Bellringer","chicken","regional","Worcester Common",true,"resonance_seal","holy_cross_bell_tower","resonance_seal",{"bell_interference","tolling_silence","resonant_floor",nullptr},3},
 {BossId::ArchivistChick,"archivist_chick","The Archivist Chick","chicken","regional","Kelley Square",true,"archive_seal","downtown_library_stacks","archive_seal",{"recorded_footsteps","margin_note","revised_edition",nullptr},3},
 {BossId::BrothBroker,"broth_broker","The Broth Broker","chicken","regional","Shrewsbury Street",true,"broker_seal","shrewsbury_trading_floor","broker_seal",{"margin_call","volatility_halt","liquidity_crisis",nullptr},3},
 {BossId::LanternFowl,"lantern_fowl","The Lantern Fowl","chicken","regional","Portland Street",true,"lantern_seal","lincoln_square_lantern_house","lantern_seal",{"lantern_judgment","extinguished_path","final_illumination",nullptr},3},
 {BossId::GoldenChicken,"golden_chicken","The Golden Chicken","chicken","golden","Worcester Public Market",true,"","market_arena","golden_chicken",{"golden_cluck","golden_fire","golden_electric","golden_dive","phoenix_teleport","phoenix_scream","phoenix_burnt_egg","poltriumph_peck","poltriumph_grab","poltriumph_ricochet"},10},
 {BossId::ChashuEmperor,"chashu_emperor","The Chashu Emperor","pig","pig","Kelley Square",false,"","shrewsbury_pork_house","emperors_chashu",{"braised_impact","fat_render","rolling_roast",nullptr},3},
 {BossId::TonkotsuTitan,"tonkotsu_titan","The Tonkotsu Titan","pig","pig","Canal District",false,"","underground_broth_lab","titan_paitan",{"collagen_cage","broth_tension","emulsion_failure",nullptr},3},
 {BossId::TruffleTyrant,"truffle_tyrant","The Truffle Tyrant","pig","pig","Worcester Common",false,"","luxury_truffle_house","truffle_mayu",{"aromatic_overload","perfect_plate","critics_rejection",nullptr},3},
 {BossId::SusanoChicken,"susano_chicken","The Susano Chicken","chicken","susano","Hidden arena",false,"","susano_arena","crownless_bowl",{"frame_severance","anchor_of_the_oath","guard_displacement","bone_line_execution","scabbard_spiral","cross_sheathe","falling_armory","broken_scabbard","habit_citation","false_opening","tempo_auction","precision_trial","district_fold","crown_wall","municipal_sanction","architects_collapse","feather_verdict","last_argument","fifth_decision","final_restraint"},20},
}};
inline const BossDef* bossDef(BossId id) {
 const int i=static_cast<int>(id);
 if(i<0 || i>=kBossCount) return nullptr;
 return &kBossDefs[static_cast<std::size_t>(i)];
}
// The three optional pigs (no seal, not required for the campaign).
// One home for the kind test and the optional clause every surface
// that names a pig carries (shop prompt, gate prompt, guide
// direction, map annotation, wipe retry), so optional reads
// optional everywhere, not only at the counter. The clause names
// no boss, shop, or bowl, so it rides undiscovered forms without
// leaking identity (C2).
inline bool bossIsOptionalPig(BossId id) {
 const BossDef* d=bossDef(id);
 return d!=nullptr && std::string(d->tier)=="pig";
}
inline constexpr const char* kOptionalPigClause=" The house challenge is optional; no seal hangs on it.";
// Day 3 G11: the display name without its leading "The " ("The Kettle
// Warden" -> "Kettle Warden"), for sentences that supply their own
// article ("challenge the Kettle Warden"). Every registry name starts
// with "The "; a name without the prefix, or an unknown id, is returned
// unchanged (or empty for an unknown id).
inline std::string bossShortName(BossId id) {
 const auto* d=bossDef(id);
 const std::string n=d&&d->displayName?d->displayName:"";
 return n.rfind("The ",0)==0?n.substr(4):n;
}
// The short name as a stable pointer into the static registry string
// ("The Kettle Warden" -> "Kettle Warden"), for transient state that must
// not own a string (DistrictWorld::gateGuardName, set by Session from
// the gate-guard table). The pointer stays valid forever: registry
// display names are string literals. Agrees with bossShortName for every
// boss; the boss registry tests pin the two together.
// Perf depth 3: view form for per-frame derivations; registry names
// are string literals, so the view stays valid forever.
inline std::string_view bossShortNameView(BossId id);
inline const char* bossShortNameCStr(BossId id) {
 const auto* d=bossDef(id);
 if(d==nullptr || d->displayName==nullptr) return "";
 const char* n=d->displayName;
 return (n[0]=='T' && n[1]=='h' && n[2]=='e' && n[3]==' ')?n+4:n;
}
inline std::string_view bossShortNameView(BossId id) { return bossShortNameCStr(id); }
inline const BossDef* bossDefByIdStr(const std::string& idStr) {
 for(const auto& def:kBossDefs) if(idStr==def.idStr) return &def;
 return nullptr;
}
// The single home for boss venue labels (Batch P2, A4; moved from
// world_map.h, where only the target resolver could reach it). Venues
// are the worldText landmark labels (lowercase, no article): the
// guide body, the NextSeal objective line (through the R1 target
// resolver), and venue-key resolution all read this one table, so
// every surface names the same place. Returns nullptr for bosses
// with no venue (Golden, pigs, Susano, Count): callers fall back to
// the district form, and the guide body keeps the pigs' three
// headings as their only copy (they have no table entry by design;
// extending the table would flip resolver place composition for
// pig targets). C2-safe: a venue names a place, never a boss.
inline const char* bossVenue(BossId id) {
 switch(id) {
  case BossId::KettleWarden: return "pressure house";
  case BossId::CensusHen: return "ledger office";
  case BossId::Glassbeak: return "glass garden";
  case BossId::RailConductor: return "Union Station platform";
  case BossId::BrineMatriarch: return "lake shallows";
  case BossId::ChalkComb: return "geometry hall";
  case BossId::LatticeBantam: return "machine shop";
  case BossId::BlizzardBroody: return "Elm Park snowfield";
  case BossId::OrchardHen: return "orchard";
  case BossId::ChimneyRooster: return "chimneyworks";
  case BossId::Bellringer: return "bell tower";
  case BossId::ArchivistChick: return "library stacks";
  case BossId::BrothBroker: return "trading floor";
  case BossId::LanternFowl: return "lantern house";
  default: return nullptr;
 }
}
// The guide-body heading for a boss venue: the venue label with its
// first letter capitalized ("lantern house" -> "Lantern house").
// Empty when the boss has no venue.
inline std::string bossVenueHeading(BossId id) {
 const char* v=bossVenue(id);
 if(v==nullptr || v[0]=='\0') return "";
 std::string h=v;
 h[0]=static_cast<char>(std::toupper(static_cast<unsigned char>(h[0])));
 return h;
}
// A signature attack definition. `phase` is 0 for single-phase bosses
// and 1-5 for the Susano Chicken's stages. Timings are in ticks (60/s).
// Damage is the base damage of the attack's direct hit; bosses that deal
// damage through hazards or zones document that in their encounter code.
struct AttackDef {
 const char* id; // unique across all bosses, e.g. "pressure_debt"
 const char* ownerBossId; // e.g. "kettle_warden"
 int phase; // 0, or 1-5 for Susano
 const char* category; // pressure, audit, refraction, schedule, fluid, geometry, mechanical, snow, growth, airflow, acoustic, record, market, light, golden, pork, broth, aroma, skeletal, armory, examiner, city, verdict
 int telegraphTicks, executionTicks, recoveryTicks, cooldownTicks;
 int baseDamage;
};
// The full signature-attack registry. The Golden Chicken's entries are its
// established attacks (see gameplay/bosses/golden_chicken.h); the Susano
// entries are grouped by stage (phase 1-5, four attacks each).
inline constexpr std::array<AttackDef,81> kAttackDefs{{
 // Kettle Warden (Canal District, pressure)
 {"pressure_debt","kettle_warden",0,"pressure",60,90,45,300,20},
 {"vacuum_snap","kettle_warden",0,"pressure",45,60,45,240,15},
 {"boiler_fatigue","kettle_warden",0,"pressure",90,120,60,360,25},
 // Census Hen (Downtown, audit)
 {"temporary_audit","census_hen",0,"audit",30,180,30,300,0},
 {"unpaid_balance","census_hen",0,"audit",45,60,30,240,25},
 {"red_tape","census_hen",0,"audit",45,90,45,300,0},
 // Glassbeak (Worcester Common, refraction)
 {"fractured_horizon","glassbeak",0,"refraction",60,90,45,300,18},
 {"prism_walk","glassbeak",0,"refraction",45,60,30,240,0},
 {"shattered_path","glassbeak",0,"refraction",60,90,45,300,18},
 // Rail Conductor (Union Station, schedule)
 {"departure_window","rail_conductor",0,"schedule",60,120,45,300,20},
 {"platform_transfer","rail_conductor",0,"schedule",45,90,45,300,10},
 {"missed_connection","rail_conductor",0,"schedule",60,90,60,360,22},
 // Brine Matriarch (Quinsigamond Lake, fluid)
 {"salinity_front","brine_matriarch",0,"fluid",60,120,45,300,12},
 {"undertow_spoon","brine_matriarch",0,"fluid",45,90,45,300,18},
 {"floating_islands","brine_matriarch",0,"fluid",60,90,45,360,0},
 // Chalk Comb (Clark, geometry)
 {"triangle_inequality","chalk_comb",0,"geometry",75,90,45,300,22},
 {"non_euclidean_detour","chalk_comb",0,"geometry",45,60,30,240,0},
 {"proof_by_contradiction","chalk_comb",0,"geometry",60,60,45,300,15},
 // Lattice Bantam (WPI, mechanical)
 {"load_bearing_error","lattice_bantam",0,"mechanical",75,90,60,360,25},
 {"kinematic_chain","lattice_bantam",0,"mechanical",60,120,45,300,18},
 {"tolerance_stack","lattice_bantam",0,"mechanical",60,90,45,300,15},
 // Blizzard Broody (Elm Park, snow)
 {"snowpack","blizzard_broody",0,"snow",60,120,45,300,10},
 {"whiteout_pursuit","blizzard_broody",0,"snow",45,90,45,300,15},
 {"ice_shear","blizzard_broody",0,"snow",60,90,45,300,20},
 // Orchard Hen (Green Hill Park, growth)
 {"root_claim","orchard_hen",0,"growth",60,90,45,300,15},
 {"harvest_cycle","orchard_hen",0,"growth",75,90,45,360,18},
 {"seed_exchange","orchard_hen",0,"growth",45,90,45,300,12},
 // Chimney Rooster (Vernon Hill, airflow)
 {"soot_curtain","chimney_rooster",0,"airflow",45,90,45,300,10},
 {"chimney_draft","chimney_rooster",0,"airflow",60,90,45,300,12},
 {"flue_reversal","chimney_rooster",0,"airflow",60,90,45,300,18},
 // Bellringer (Holy Cross, acoustic)
 {"bell_interference","bellringer",0,"acoustic",60,90,45,300,18},
 {"tolling_silence","bellringer",0,"acoustic",45,60,30,240,0},
 {"resonant_floor","bellringer",0,"acoustic",60,90,45,300,15},
 // Archivist Chick (library, record)
 {"recorded_footsteps","archivist_chick",0,"record",60,90,45,300,18},
 {"margin_note","archivist_chick",0,"record",45,60,30,240,0},
 {"revised_edition","archivist_chick",0,"record",45,120,45,360,12},
 // Broth Broker (Shrewsbury Street, market)
 {"margin_call","broth_broker",0,"market",45,120,45,300,25},
 {"volatility_halt","broth_broker",0,"market",30,120,30,300,0},
 {"liquidity_crisis","broth_broker",0,"market",60,120,45,360,0},
 // Lantern Fowl (Lincoln Square, light)
 {"lantern_judgment","lantern_fowl",0,"light",60,90,45,300,20},
 {"extinguished_path","lantern_fowl",0,"light",45,90,45,300,10},
 {"final_illumination","lantern_fowl",0,"light",75,120,60,360,25},
 // Golden Chicken (Worcester Public Market; established attacks)
 {"golden_cluck","golden_chicken",1,"golden",30,45,30,180,34},
 {"golden_fire","golden_chicken",1,"golden",45,60,45,240,30},
 {"golden_electric","golden_chicken",1,"golden",45,60,45,240,30},
 {"golden_dive","golden_chicken",1,"golden",45,60,45,240,35},
 {"phoenix_teleport","golden_chicken",2,"golden",45,30,30,240,0},
 {"phoenix_scream","golden_chicken",2,"golden",45,60,45,300,20},
 {"phoenix_burnt_egg","golden_chicken",2,"golden",45,90,45,300,25},
 {"poltriumph_peck","golden_chicken",3,"golden",30,45,30,180,25},
 {"poltriumph_grab","golden_chicken",3,"golden",45,60,45,240,30},
 {"poltriumph_ricochet","golden_chicken",3,"golden",45,90,45,300,30},
 // Chashu Emperor (pig)
 {"braised_impact","chashu_emperor",0,"pork",60,60,60,300,30},
 {"fat_render","chashu_emperor",0,"pork",45,120,45,300,10},
 {"rolling_roast","chashu_emperor",0,"pork",60,90,45,300,20},
 // Tonkotsu Titan (pig)
 {"collagen_cage","tonkotsu_titan",0,"broth",60,90,45,300,0},
 {"broth_tension","tonkotsu_titan",0,"broth",45,120,45,300,15},
 {"emulsion_failure","tonkotsu_titan",0,"broth",60,120,45,360,15},
 // Truffle Tyrant (pig)
 {"aromatic_overload","truffle_tyrant",0,"aroma",45,120,45,300,0},
 {"perfect_plate","truffle_tyrant",0,"aroma",60,90,45,300,15},
 {"critics_rejection","truffle_tyrant",0,"aroma",45,120,30,300,0},
 // Susano Chicken stage 1: The Skeletal Oath
 {"frame_severance","susano_chicken",1,"skeletal",60,90,45,300,30},
 {"anchor_of_the_oath","susano_chicken",1,"skeletal",60,90,45,300,20},
 {"guard_displacement","susano_chicken",1,"skeletal",45,60,30,240,15},
 {"bone_line_execution","susano_chicken",1,"skeletal",75,120,60,360,28},
 // Susano Chicken stage 2: The Armored Court
 {"scabbard_spiral","susano_chicken",2,"armory",60,120,45,300,25},
 {"cross_sheathe","susano_chicken",2,"armory",60,90,45,300,28},
 {"falling_armory","susano_chicken",2,"armory",75,120,60,360,30},
 {"broken_scabbard","susano_chicken",2,"armory",60,90,45,300,20},
 // Susano Chicken stage 3: The Examiner
 {"habit_citation","susano_chicken",3,"examiner",60,90,45,300,25},
 {"false_opening","susano_chicken",3,"examiner",45,60,45,240,30},
 {"tempo_auction","susano_chicken",3,"examiner",60,120,45,300,22},
 {"precision_trial","susano_chicken",3,"examiner",45,60,30,240,20},
 // Susano Chicken stage 4: The City Inside the Armor
 {"district_fold","susano_chicken",4,"city",75,90,60,360,25},
 {"crown_wall","susano_chicken",4,"city",75,120,60,360,30},
 {"municipal_sanction","susano_chicken",4,"city",60,120,45,300,20},
 {"architects_collapse","susano_chicken",4,"city",75,120,60,360,28},
 // Susano Chicken stage 5: The Unbroken Fifth
 {"feather_verdict","susano_chicken",5,"verdict",60,90,45,300,35},
 {"last_argument","susano_chicken",5,"verdict",45,60,45,240,32},
 {"fifth_decision","susano_chicken",5,"verdict",45,90,45,300,30},
 {"final_restraint","susano_chicken",5,"verdict",60,90,60,360,35},
}};
inline const AttackDef* attackDef(const std::string& id) {
 for(const auto& a:kAttackDefs) if(id==a.id) return &a;
 return nullptr;
}
// Registry validation: every boss id is unique and in range; every seal
// is unique among the fourteen regional chickens; every attack id is
// unique across all bosses; every attack's owner is a real boss; every
// boss's listed attacks exist in the registry and belong to it; all
// timings and damage are bounded and positive where they must be.
inline bool validBossRegistry() {
 for(int i=0;i<kBossCount;i++) {
  const auto& def=kBossDefs[static_cast<std::size_t>(i)];
  if(def.id!=static_cast<BossId>(i)) return false;
  if(!def.idStr || !def.idStr[0] || !def.displayName || !def.displayName[0]) return false;
  if(!def.species || !def.district || !def.arenaId || !def.reward) return false;
  if(def.attackCount<1 || def.attackCount>20) return false;
  for(int j=0;j<def.attackCount;j++) {
   if(!def.attacks[static_cast<std::size_t>(j)]) return false;
   const auto* a=attackDef(def.attacks[static_cast<std::size_t>(j)]);
   if(!a) return false;
   if(std::string(a->ownerBossId)!=def.idStr) return false;
  }
  // Regional chickens carry the fourteen unique seals.
  if(std::string(def.tier)=="regional") {
   if(!def.seal || !def.seal[0] || !def.requiredForCampaign) return false;
   for(int k=i+1;k<kBossCount;k++) if(std::string(kBossDefs[static_cast<std::size_t>(k)].tier)=="regional" && std::string(kBossDefs[static_cast<std::size_t>(k)].seal)==def.seal) return false;
  }
 }
 for(std::size_t i=0;i<kAttackDefs.size();i++) {
  const auto& a=kAttackDefs[i];
  if(!a.id || !a.id[0] || !a.ownerBossId || !a.ownerBossId[0]) return false;
  if(!bossDefByIdStr(a.ownerBossId)) return false;
  if(a.phase<0 || a.phase>5) return false;
  if(a.telegraphTicks<=0 || a.executionTicks<=0 || a.recoveryTicks<=0 || a.cooldownTicks<=0) return false;
  if(a.telegraphTicks>300 || a.executionTicks>300 || a.recoveryTicks>300 || a.cooldownTicks>3600) return false;
  if(a.baseDamage<0 || a.baseDamage>100) return false;
  for(std::size_t j=i+1;j<kAttackDefs.size();j++) if(std::string(kAttackDefs[j].id)==a.id) return false;
  // A Susano attack's phase must be 1-5; every other boss uses phase 0,
  // except the Golden Chicken, whose attacks are per-phase (1-3).
  const auto* owner=bossDefByIdStr(a.ownerBossId);
  if(std::string(owner->tier)=="susano") { if(a.phase<1 || a.phase>5) return false; }
  else if(std::string(owner->tier)=="golden") { if(a.phase<1 || a.phase>3) return false; }
  else if(a.phase!=0) return false;
 }
 return true;
}
// The fourteen seal ids, in boss order (Kettle Warden first, Lantern Fowl last).
inline std::array<const char*,kSealCount> sealIds() {
 std::array<const char*,kSealCount> seals{};
 int n=0;
 for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") seals[static_cast<std::size_t>(n++)]=def.seal;
 return seals;
}
} // namespace ramen
