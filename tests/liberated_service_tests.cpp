// Liberated eat service for the six seal venues that had none
// (Boss decision 2026-12-15 02:49 EST, standard values). Pins:
// 18 district shops; indices 0-11 byte-value unchanged (append-only
// tasted mask, old saves keep their meaning); indices 12-17 are
// Track Two, The Proof Kitchen, The Orchard Shed, The Bell Chamber,
// The Reading Room, and The Lantern House with boss_shops.h names,
// chefs, and bowls, heal 40 / bonus XP 15, GuardShield default
// buff, condition-neutral chef lines; each opens only after its own
// boss is defeated; the venue registry binds each index; the ramen
// passport and ledger denominators are 18 with Master Taster only
// at 18; first-taste unlocks are valid, distinct ingredients with
// the standard 2 bonus tickets.
#include <iostream>
#include <set>
#include <string>
#include "gameplay/boss_shops.h"
#include "gameplay/complete_game_cohesion.h"
#include "gameplay/completion_ledger.h"
#include "gameplay/living_worcester.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 require(kDistrictShopCount==18,"18 district shops after the liberated-service append");
 require(kRegionalShopUnlocks.size()==18,"18 regional first-taste unlocks");

 // Indices 0-11 unchanged: area, liberation boss, name, chef, bowl,
 // heal, XP exactly as before the append (save tasted-mask order).
 struct Pin { AreaId area; BossId boss; const char* name; const char* chef; const char* bowl; int heal; int xp; };
 const Pin pins[12]={
  {AreaId::ShrewsburyStreet,BossId::BrothBroker,"Shrewsbury Exchange Noodle Bar","Chef Elena","Golden Tare Exchange Bowl",35,15},
  {AreaId::Canal,BossId::KettleWarden,"The Harding Kettle","Chef Marco","Canal Miso-Tonkotsu",40,15},
  {AreaId::PortlandStreet,BossId::CensusHen,"Ledger & Ladle","Chef Priya","Commuter Shoyu Express",35,15},
  {AreaId::WorcesterCommon,BossId::Glassbeak,"The Conservatory","Chef Hannah","1669 Common Shio Classic",40,15},
  {AreaId::KelleySquare,BossId::ChashuEmperor,"The Peanut","Chef Sal","Seven-Way Garlic Chashu",45,20},
  {AreaId::SouthbridgeStreet,BossId::ChimneyRooster,"Vernon Hill Wok-Hei","Chef Rosa","Smoked Tare Char-Bowl",40,15},
  {AreaId::NorwichStreet,BossId::LatticeBantam,"Dead City Midnight Broth Stand","Chef Dev","After-Hours Spicy Tantanmen",40,15},
  {AreaId::QuinsigamondLake,BossId::BrineMatriarch,"Regatta Point Brine Shack","Chef Lin","2000m Rowing Shio-Brine",45,20},
  {AreaId::ShrewsburyStreet,BossId::Count,"Restaurant Row Tasting Hall","Chef Nino","Shrewsbury Truffle-Shoyu Flight",50,20},
  {AreaId::ElmPark,BossId::Count,"The Footbridge","Chef Mei","1854 Park Yuzu-Shio",45,15},
  {AreaId::Canal,BossId::TonkotsuTitan,"Vessel Nine","Chef Ingrid","Titan Paitan, Vessel Nine",45,20},
  {AreaId::WorcesterCommon,BossId::TruffleTyrant,"The Gilded Ladle","Chef Auguste","Truffle Mayu, Critic's Portion",45,20},
 };
 for(int i=0;i<12;i++) {
  const auto& s=kDistrictRamenShops[static_cast<std::size_t>(i)];
  require(s.area==pins[i].area && s.requiredBoss==pins[i].boss,"existing shop area/boss unmoved");
  require(std::string(s.shopName)==pins[i].name && std::string(s.chefName)==pins[i].chef &&
          std::string(s.signatureBowl)==pins[i].bowl,"existing shop name/chef/bowl unmoved");
  require(s.healAmount==pins[i].heal && s.bonusXp==pins[i].xp,"existing shop heal/XP unmoved");
 }

 // Indices 12-17: the six newly liberated seal venues.
 const Pin fresh[6]={
  {AreaId::PortlandStreet,BossId::RailConductor,"Track Two","Chef Bruno","Departure Shoyu, Track Two",40,15},
  {AreaId::WorcesterCommon,BossId::ChalkComb,"The Proof Kitchen","Chef Ada","Axiom Chalk-Dusted Shoyu",40,15},
  {AreaId::QuinsigamondLake,BossId::OrchardHen,"The Orchard Shed","Chef Hazel","Harvest Scallion Shoyu",40,15},
  {AreaId::WorcesterCommon,BossId::Bellringer,"The Bell Chamber","Chef Clara","Resonance Clear Broth",40,15},
  {AreaId::KelleySquare,BossId::ArchivistChick,"The Reading Room","Chef Miriam","Margin-Note Miso",40,15},
  {AreaId::PortlandStreet,BossId::LanternFowl,"The Lantern House","Chef Yuki","Final Illumination Shoyu",40,15},
 };
 for(int k=0;k<6;k++) {
  const int i=12+k;
  const auto& s=kDistrictRamenShops[static_cast<std::size_t>(i)];
  require(s.area==fresh[k].area && s.requiredBoss==fresh[k].boss,"new shop area/boss as decided");
  require(std::string(s.shopName)==fresh[k].name && std::string(s.chefName)==fresh[k].chef &&
          std::string(s.signatureBowl)==fresh[k].bowl,"new shop name/chef/bowl exact");
  require(s.healAmount==40 && s.bonusXp==15,"standard values heal 40, bonus XP 15");
  require(shopBuffFor(i)==ShopBuffKind::GuardShield,"new shop buff is the GuardShield default");
  // Name, chef, and bowl are exactly the boss_shops.h record.
  const auto& spec=bossShopSpec(fresh[k].boss);
  require(std::string(spec.shopName)==s.shopName && std::string(spec.chefName)==s.chefName &&
          std::string(spec.signatureBowl)==s.signatureBowl,"district record matches boss_shops.h");
  // Chef line names the chef and is condition-neutral.
  require(std::string(s.chefLine).find(s.chefName)!=std::string::npos,"chef line names its chef");
  for(int hour:{0,6,12,18,23}) for(bool rain:{false,true})
   require(districtShopChefLine(i,hour,rain)==s.chefLine,"chef line condition-neutral at every hour/weather");
  // Registry binds this index to the venue, at the same entrance.
  const VenueIdentity* v=venueForDistrictShop(i);
  require(v!=nullptr && std::string(v->name)==s.shopName && v->area==s.area &&
          v->boss==s.requiredBoss,"venue registry binds the new district shop");
  require(v->entranceX==s.x && v->entranceZ==s.z,"eat service stands at the venue entrance trigger");
  require(venueForBoss(fresh[k].boss)==v,"boss lookup returns the same venue");
  // Opens only after its own boss is defeated.
  BossProgress locked;
  require(openShopAt(s.area,s.x,s.z,locked)==nullptr,"new shop shut before its boss falls");
  BossProgress other;
  other.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  require(openShopAt(s.area,s.x,s.z,other)==nullptr,"another boss falling does not open it");
  BossProgress beaten;
  beaten.bosses[static_cast<std::size_t>(fresh[k].boss)].defeated=true;
  require(openShopAt(s.area,s.x,s.z,beaten)==&s,"new shop serves once its boss is defeated");
 }

 // Passport and ledger denominators flow from the count: 18.
 require(formatRamenPassport(0u).find("0/18")!=std::string::npos,"passport denominator 18");
 const unsigned oldFull=(1u<<12)-1u;
 const std::string at12=formatRamenPassport(oldFull);
 require(at12.find("12/18")!=std::string::npos &&
         at12.find("MASTER TASTER")==std::string::npos,"old full 12 is no longer Master Taster");
 const unsigned full=(1u<<kDistrictShopCount)-1u;
 const std::string at18=formatRamenPassport(full);
 require(at18.find("18/18")!=std::string::npos &&
         at18.find("MASTER TASTER OF THE 508")!=std::string::npos,"Master Taster at 18");
 WorcesterLedger ledger;
 require(ledger.shopsTotal==18,"ledger ramen-counter denominator 18");

 // First-taste unlocks: valid distinct ingredients, 2 tickets each,
 // and the grant actually lands in the loadout.
 std::set<std::string> unlockIds;
 for(int i=0;i<kDistrictShopCount;i++) {
  const auto& u=kRegionalShopUnlocks[static_cast<std::size_t>(i)];
  require(ingredientIndex(u.ingredientId)>=0,"unlock ingredient exists in the catalog");
  require(u.bonusTickets==2,"unlock bonus tickets standard 2");
  require(unlockIds.insert(u.ingredientId).second,"unlock ingredients distinct per shop");
 }
 const char* expectedUnlock[6]={"firm_low_hydration_noodles","narutomaki","scallion_oil",
                                "kombu","miso_tare","chicken_fat_oil"};
 for(int k=0;k<6;k++) {
  const int i=12+k;
  require(std::string(kRegionalShopUnlocks[static_cast<std::size_t>(i)].ingredientId)==expectedUnlock[k],
          "new unlock ingredient as documented");
  std::array<PlayerLoadout,12> loadouts{}; Restaurant meal;
  const std::string msg=applyRegionalShopFirstTaste(i,1u<<static_cast<unsigned>(i),1u,loadouts,meal);
  require(!msg.empty() && msg.find("MASTER TASTER")==std::string::npos,
          "first taste grants without claiming Master Taster");
  require((loadouts[0].ownedIngredients&
           (1u<<static_cast<unsigned>(ingredientIndex(expectedUnlock[k]))))!=0u,
          "first taste grants the ingredient");
 }
 // Master Taster grant fires on the completing taste at 18, not 12.
 {
  std::array<PlayerLoadout,12> loadouts{}; Restaurant meal;
  const std::string msg=applyRegionalShopFirstTaste(17,full,1u,loadouts,meal);
  require(msg.find("MASTER TASTER")!=std::string::npos,"completing taste at 18 awards Master Taster");
  std::array<PlayerLoadout,12> loadouts12{}; Restaurant meal12;
  const std::string msg12=applyRegionalShopFirstTaste(11,oldFull,1u,loadouts12,meal12);
  require(msg12.find("MASTER TASTER")==std::string::npos,"completing the old 12 awards no Master Taster");
 }

 std::cout<<"liberated_service: "<<checks<<" checks PASS\n";
 return 0;
}
