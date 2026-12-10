#include "gameplay/build.h"
#include <iostream>
#include <cstdlib>
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"culinary assertion failed: "<<why<<'\n'; std::exit(1); } }
using namespace ramen;
CharacterLevel atLevel(int level) { CharacterLevel c; c.level=level; return c; }
int attrIndex(Attribute a) { return static_cast<int>(a); }
}
int main() {
 // XP / leveling.
 require(xpForLevel(1)==100,"level 1->2 costs 100 XP");
 require(xpForLevel(49)==4900,"level 49->50 costs 4900 XP");
 CharacterLevel c=atLevel(1);
 require(!addXp(c,50,false),"50 XP does not level up");
 require(c.level==1 && c.xp==50,"XP banks below the threshold");
 require(addXp(c,60,false),"110 XP total levels up from 1");
 require(c.level==2 && c.xp==10,"leftover XP carries across the level-up");
 CharacterLevel repeat=atLevel(1);
 require(!addXp(repeat,100,true),"repeat boss win grants half XP: 50, no level-up");
 require(repeat.xp==50,"repeat win banks 50 XP for a 100 XP win");
 require(addXp(repeat,100,false),"a fresh 100 XP win then levels up");
 require(repeat.level==2 && repeat.xp==50,"repeat half-XP plus a full win totals 150");
 CharacterLevel small=atLevel(1);
 require(!addXp(small,0,false),"zero XP is a no-op");
 require(!addXp(small,1,true),"a 1 XP repeat win grants the minimum 1 XP, no level-up");
 require(small.xp==1,"minimum repeat-win XP is 1");
 CharacterLevel total=atLevel(1);
 require(addXp(total,122500,false),"122500 XP from level 1 reaches level 50");
 require(total.level==50 && total.xp==0,"122500 XP is exactly the level 1 to 50 total");
 require(!addXp(total,1000,false),"no level past 50");
 require(total.level==50 && total.xp==1000,"XP still banks at level 50");
 require(!addXp(total,100000,false),"huge XP at level 50 does not level up");
 require(total.level==50 && total.xp==4900,"XP at level 50 caps at 4900");
 // Attribute points and allocation.
 CharacterLevel five=atLevel(5);
 require(attributePoints(five)==4,"level 5 has 4 discretionary points");
 require(allocate(five,Attribute::Vitality),"allocation works with a point available");
 require(allocate(five,Attribute::Vitality),"allocation works again");
 require(allocate(five,Attribute::Strength),"allocation works for another attribute");
 require(allocate(five,Attribute::Agility),"the fourth point allocates");
 require(attributePoints(five)==0,"four allocations exhaust level 5 points");
 require(!allocate(five,Attribute::Vitality),"allocation with no points fails");
 require(five.attributes[attrIndex(Attribute::Vitality)]==2,"allocated points land on the attribute");
 CharacterLevel capper=atLevel(21);
 for(int i=0;i<20;i++) require(allocate(capper,Attribute::Vitality),"attribute fills to its cap of 20");
 require(!allocate(capper,Attribute::Vitality),"allocation past the per-attribute cap of 20 fails");
 require(allocate(capper,Attribute::Strength)==false,"level 21 has 20 points; all 20 spent, none left");
 CharacterLevel fresh=atLevel(1);
 require(attributePoints(fresh)==0,"level 1 has no discretionary points");
 require(!allocate(fresh,Attribute::Vitality),"level 1 cannot allocate");
 // Level titles.
 require(std::string(levelTitle(1))=="Inexperienced ramen adventurer","title at level 1");
 require(std::string(levelTitle(5))=="Beginning cook","title at level 5");
 require(std::string(levelTitle(10))=="Competent ramen fighter","title at level 10");
 require(std::string(levelTitle(15))=="Skilled culinary combatant","title at level 15");
 require(std::string(levelTitle(20))=="Advanced chef","title at level 20");
 require(std::string(levelTitle(30))=="Master of several techniques","title at level 30");
 require(std::string(levelTitle(40))=="Exceptionally powerful ramen specialist","title at level 40");
 require(std::string(levelTitle(50))=="Legendary ramen master","title at level 50");
 require(std::string(levelTitle(7))=="Beginning cook","level 7 takes the highest threshold at or below it");
 require(std::string(levelTitle(49))=="Exceptionally powerful ramen specialist","level 49 keeps the level 40 title");
 // Bowls.
 require(validBowls(),"bowl definitions are valid");
 require(bowlById("bogus")==nullptr,"unknown bowl id returns nullptr");
 const BowlDef* legendary=bowlById("legendary_worcester");
 require(legendary && legendary->slots==8 && legendary->capacity==17,"Legendary Worcester Bowl is 8 slots, 17 capacity");
 const BowlDef* ordinary=bowlById("ordinary_ceramic");
 require(ordinary && ordinary->slots==2 && ordinary->capacity==3,"Ordinary Ceramic Bowl is 2 slots, 3 capacity");
 require(bowlById("forged_iron")->slots==5 && bowlById("forged_iron")->capacity==9,"Forged Iron Bowl is 5 slots, 9 capacity");
 // Ingredients.
 require(validIngredients(),"ingredient definitions are valid");
 require(ingredientById("bogus")==nullptr,"unknown ingredient id returns nullptr");
 const IngredientDef* kombu=ingredientById("kombu");
 require(kombu && kombu->category==IngredientCategory::Topping && kombu->capacityCost==2,"Kombu is a Topping costing 2 capacity");
 require(ingredientById("double_soup")->category==IngredientCategory::Broth,"Double Soup is a Broth");
 // Techniques.
 require(validTechniques(),"technique definitions are valid");
 require(techniqueById("bogus")==nullptr,"unknown technique id returns nullptr");
 require(techniqueSlotsForLevel(1)==2,"2 technique slots at level 1");
 require(techniqueSlotsForLevel(13)==3,"3 technique slots at level 13");
 require(techniqueSlotsForLevel(25)==4,"4 technique slots at level 25");
 require(techniqueSlotsForLevel(37)==5,"5 technique slots at level 37");
 require(techniqueSlotsForLevel(50)==5,"5 technique slots at level 50");
 // Synergies.
 require(validSynergies(),"synergy definitions are valid");
 require(activeSynergies({"shoyu_tare","black_garlic_mayu"})==std::vector<std::string>{"dark_tare"},"Shoyu Tare + Black Garlic Mayu activates Dark Tare");
 require(activeSynergies({"shoyu_tare"}).empty(),"a single ingredient activates no synergy");
 require(activeSynergies({"shoyu_tare","black_garlic_mayu","chili_oil"})==std::vector<std::string>({"dark_tare","smoked_inferno"}),"three ingredients activate Dark Tare and Smoked Inferno in registry order");
 require(activeSynergies({"shoyu_tare","shoyu_tare","black_garlic_mayu"}).size()==1,"duplicate ingredients count once: Dark Tare activates once");
 require(activeSynergies({"double_soup","shoyu_tare","black_garlic_mayu","chashu"})==std::vector<std::string>({"dark_tare","midnight_tonkotsu","perfect_bowl"}),"the four Perfect Bowl ingredients activate Dark Tare and Midnight Tonkotsu, but Rich Foundation now needs Paitan, not Double Soup");
 require(activeSynergies({"shio_tare","double_soup"}).empty(),"Shio Tare + Double Soup no longer activates Crystal Broth: it needs Chintan");
 require(activeSynergies({"shio_tare","chintan_broth"})==std::vector<std::string>{"crystal_broth"},"Shio Tare + Chintan Broth activates Crystal Broth");
 require(activeSynergies({"paitan_broth","chashu"})==std::vector<std::string>{"rich_foundation"},"Paitan Broth + Chashu activates Rich Foundation");
 require(activeSynergies({"shoyu_tare","scallion_oil"})==std::vector<std::string>{"thundering_shoyu"},"Shoyu Tare + Scallion Oil activates Thundering Shoyu without Double Soup");
 // computeBuild: the level-1 baseline.
 CharacterLevel one=atLevel(1);
 BuildModifiers base=computeBuild(one,Loadout{});
 require(base.maxHealth==100,"level-1 starting build has 100 max health");
 require(base.eggDamagePercent==100 && base.walkPercent==100 && base.dodgeCooldownPercent==100,"level-1 starting build has 100% egg damage, walk, dodge cooldown");
 require(base.chargePercent==100 && base.stunPercent==100 && base.bossDamagePercent==100,"level-1 starting build has 100% charge, stun, boss damage");
 require(base.eggSpeedPercent==100 && base.synergyPercent==100,"level-1 starting build has 100% egg speed and synergy");
 require(base.pickupBonus==0 && base.healOnPickup==0,"level-1 starting build has no pickup bonus or heal");
 require(!base.chargeShield && base.chargeShieldPercent==0,"level-1 starting build has no charging shield");
 require(validBuild(base),"the level-1 baseline build is valid");
 // Attribute scaling: Vitality 20 at level 50.
 CharacterLevel tank=atLevel(50);
 tank.attributes[attrIndex(Attribute::Vitality)]=20;
 require(computeBuild(tank,Loadout{}).maxHealth>=180,"level-50 Vitality 20 gives at least 180 max health");
 // Slot limit: a 2-slot bowl counts only the first 2 ingredients.
 Loadout twoSlot{"ordinary_ceramic",{"shoyu_tare","shio_tare","miso_tare"},{}};
 BuildModifiers two=computeBuild(one,twoSlot);
 require(two.eggDamagePercent==110,"the first ingredient (Shoyu Tare) counts in a 2-slot bowl");
 require(two.eggSpeedPercent==110,"the second ingredient (Shio Tare) counts in a 2-slot bowl");
 require(two.stunPercent==100,"the third ingredient (Miso Tare) is ignored in a 2-slot bowl");
 // Capacity overflow drops from the end.
 Loadout overflow{"ordinary_ceramic",{"double_soup","shoyu_tare"},{}};
 BuildModifiers over=computeBuild(one,overflow);
 require(over.synergyPercent==125,"Double Soup (cost 3) fits the 3-capacity bowl and adds 25% synergy");
 require(over.eggDamagePercent==100,"Shoyu Tare is dropped from the end when capacity overflows");
 // Unknown ids are ignored.
 Loadout unknown{"ordinary_ceramic",{"nope","shoyu_tare"},{"also_nope"}};
 require(computeBuild(one,unknown).eggDamagePercent==110,"unknown ingredient and technique ids are ignored");
 Loadout unknownBowl{"not_a_bowl",{"shoyu_tare"},{}};
 require(computeBuild(one,unknownBowl).eggDamagePercent==110,"an unknown bowl id falls back to the starting bowl");
 // Boss-damage floor and the resistance ceiling.
 CharacterLevel maxed=atLevel(50);
 for(auto& a:maxed.attributes) a=20;
 Loadout fortress{"forged_iron",{"chashu","menma","miso_tare"},{"chashu_braise"}};
 BuildModifiers fort=computeBuild(maxed,fortress);
 require(fort.bossDamagePercent==37,"Chashu + Braised Fortress + Iron Chef + Chashu Braise + Forged Iron = 37% boss damage (synergy parts scale at 140% synergy from Culinary Mastery 20)");
 require(fort.bossDamagePercent>=30,"boss damage never goes below the 30% floor");
 Loadout fortressEq{"forged_iron",{"chashu","menma","miso_tare"},{"chashu_braise","ajitama_equilibrium"}};
 require(computeBuild(maxed,fortressEq).bossDamagePercent==30,"equilibrium scales the ingredient part of boss-damage reduction (38 -> 47, hitting the 30% floor)");
 // Synergy cap.
 Loadout synCap{"master_chef",{"kombu","double_soup"},{"double_soup_tech"}};
 require(computeBuild(maxed,synCap).synergyPercent==200,"synergy effectiveness caps at 200");
 // Equilibrium raises ingredient bonuses.
 Loadout plain{"ordinary_ceramic",{"shoyu_tare"},{}};
 Loadout eq{"ordinary_ceramic",{"shoyu_tare"},{"ajitama_equilibrium"}};
 require(computeBuild(one,plain).eggDamagePercent==110,"Shoyu Tare alone is +10% egg damage");
 require(computeBuild(one,eq).eggDamagePercent==112,"equilibrium raises the Shoyu Tare bonus to +12%");
 require(computeBuild(one,eq).equilibrium,"equilibrium flag is set when Ajitama Equilibrium is equipped");
 // The Perfect Bowl adds +2 to every attribute.
 Loadout perfect{"legendary_worcester",{"double_soup","shoyu_tare","black_garlic_mayu","chashu"},{}};
 Loadout noPerfect{"legendary_worcester",{"double_soup","shoyu_tare","black_garlic_mayu","nori"},{}};
 BuildModifiers withPerfect=computeBuild(one,perfect);
 BuildModifiers withoutPerfect=computeBuild(one,noPerfect);
 require(withPerfect.maxHealth==118,"Perfect Bowl: +2 Vitality (108) + Legendary bowl (10) = 118; Rich Foundation needs Paitan Broth + Chashu, so it does not fire on Double Soup");
 require(withoutPerfect.maxHealth==110,"without the fourth Perfect Bowl ingredient, max health is 100 + Legendary 10");
 require(withPerfect.eggDamagePercent==114,"Perfect Bowl: +2 Strength (+4%) and Shoyu Tare (+10%) = 114%");
 require(withoutPerfect.eggDamagePercent==110,"without Perfect Bowl, egg damage is 100 + Shoyu Tare 10%");
 // Flat bonuses, flags, and the charging shield.
 Loadout flags{"artisan",{"ajitama","chili_oil","black_garlic_mayu"},{"kaedama","noodle_fold","pressure_extraction","blanch_and_shock","tare_reduction","mise_en_place","broth_emulsification"}};
 // The Artisan bowl holds 4 ingredients at 7 capacity, so all three count (cost 6).
 BuildModifiers f=computeBuild(one,flags);
 require(f.healOnPickup==2,"Ajitama heals 2 HP on every egg pickup");
 require(f.chiliBurn,"Chili Oil sets the burn flag");
 require(f.garlicMark,"Black Garlic Mayu sets the garlic mark flag");
 require(f.pickupBonus==1,"Kaedama adds 1 egg per pickup");
 require(f.ricochet && f.pressureDouble && f.dodgeCuresPoison && f.tareReduction && f.miseEnPlace,"technique flags are set");
 require(f.chargeShield && f.chargeShieldPercent==25,"Broth Emulsification gives a 25% charging shield");
 Loadout noShield{"ordinary_ceramic",{},{}};
 require(computeBuild(one,noShield).chargeShieldPercent==0,"no technique and no Grand Emulsion means no shield");
 Loadout grand{"legendary_worcester",{"double_soup","black_garlic_mayu","chicken_fat_oil","kombu"},{}};
 BuildModifiers g=computeBuild(one,grand);
 require(g.chargeShield && g.chargeShieldPercent==40,"Grand Emulsion raises the charging shield to 40%");
 require(activeSynergies({"double_soup","black_garlic_mayu","chicken_fat_oil","kombu"})==std::vector<std::string>({"layered_umami","grand_emulsion"}),"the four Grand Emulsion ingredients also activate Layered Umami");
 // validBuild rejects out-of-range modifiers.
 BuildModifiers bad=base; bad.maxHealth=99;
 require(!validBuild(bad),"max health below 100 is invalid");
 bad=base; bad.bossDamagePercent=29;
 require(!validBuild(bad),"a percent below 30 is invalid");
 bad=base; bad.healOnPickup=6;
 require(!validBuild(bad),"heal on pickup above 5 is invalid");
 // Save / load roundtrip for four players.
 std::array<CharacterLevel,12> party{};
 party[0]=atLevel(1);
 party[1]=atLevel(5); party[1].attributes[attrIndex(Attribute::Strength)]=3; party[1].attributes[attrIndex(Attribute::Agility)]=1; party[1].xp=250; party[1].bossWins=2;
 party[2]=atLevel(20); party[2].attributes[attrIndex(Attribute::Vitality)]=10; party[2].attributes[attrIndex(Attribute::CulinaryMastery)]=9; party[2].xp=1999; party[2].bossWins=7; party[2].repeatWins=3;
 party[3]=atLevel(50); for(auto& a:party[3].attributes) a=7; party[3].xp=4900; party[3].bossWins=40; party[3].repeatWins=60;
 const std::string saved=saveLevels(party);
 require(saved.rfind("RTLEVEL 2 ",0)==0,"save starts with the RTLEVEL 2 magic and version");
 std::array<CharacterLevel,12> loaded{};
 require(loadLevels(saved,loaded),"a saved party loads back");
 for(int i=0;i<4;i++) {
  require(loaded[static_cast<std::size_t>(i)].level==party[static_cast<std::size_t>(i)].level,"roundtrip keeps the level");
  require(loaded[static_cast<std::size_t>(i)].xp==party[static_cast<std::size_t>(i)].xp,"roundtrip keeps XP");
  require(loaded[static_cast<std::size_t>(i)].attributes==party[static_cast<std::size_t>(i)].attributes,"roundtrip keeps attributes");
  require(loaded[static_cast<std::size_t>(i)].bossWins==party[static_cast<std::size_t>(i)].bossWins,"roundtrip keeps boss wins");
  require(loaded[static_cast<std::size_t>(i)].repeatWins==party[static_cast<std::size_t>(i)].repeatWins,"roundtrip keeps repeat wins");
 }
 require(validLevels(loaded),"a roundtripped party is valid");
 // Corruption is rejected transactionally: the destination is untouched.
 std::string corrupt=saved;
 const auto nl=corrupt.find('\n');
 corrupt[nl+1]=corrupt[nl+1]=='1'?'2':'1';
 std::array<CharacterLevel,12> sentinel{};
 sentinel[0].level=50; sentinel[0].xp=1234;
 require(!loadLevels(corrupt,sentinel),"a flipped payload character is rejected by the hash");
 require(sentinel[0].level==50 && sentinel[0].xp==1234,"a rejected load leaves the destination untouched");
 require(!loadLevels("",sentinel),"an empty record is rejected");
 std::string wrongVersion=saved; wrongVersion[8]='3';
 require(!loadLevels(wrongVersion,sentinel),"a wrong version is rejected");
 std::string wrongMagic=saved; wrongMagic[0]='X';
 require(!loadLevels(wrongMagic,sentinel),"a wrong magic is rejected");
 require(!loadLevels(std::string(2049,'x'),sentinel),"an oversize record is rejected");
 const auto payload=saved.substr(nl+1);
 const std::string trailing="RTLEVEL 1 "+std::to_string(mealHash(payload+" 999"))+"\n"+payload+" 999";
 require(!loadLevels(trailing,sentinel),"trailing data after the payload is rejected even with a valid hash");
 // validLevels rejects bad records.
 std::array<CharacterLevel,12> badParty{};
 badParty[0].level=51;
 require(!validLevels(badParty),"level 51 is invalid");
 badParty[0]=atLevel(10); badParty[0].attributes[attrIndex(Attribute::Vitality)]=21;
 require(!validLevels(badParty),"an attribute of 21 is invalid");
 badParty[0]=atLevel(5);
 for(auto& a:badParty[0].attributes) a=1; // sums to 7, level 5 allows 4
 require(!validLevels(badParty),"attributes summing past level-1 are invalid");
 badParty[0]=atLevel(50); badParty[0].xp=4901;
 require(!validLevels(badParty),"XP past 4900 at level 50 is invalid");
 // Four-player independence.
 std::array<CharacterLevel,12> four{};
 for(int i=0;i<4;i++) { four[static_cast<std::size_t>(i)]=atLevel(1+i*5); four[static_cast<std::size_t>(i)].attributes[attrIndex(Attribute::Vitality)]=i*3; }
 BuildModifiers b0=computeBuild(four[0],Loadout{});
 BuildModifiers b1=computeBuild(four[1],Loadout{});
 BuildModifiers b2=computeBuild(four[2],Loadout{});
 BuildModifiers b3=computeBuild(four[3],Loadout{});
 require(b0.maxHealth==100 && b1.maxHealth==112 && b2.maxHealth==124 && b3.maxHealth==136,"four players with different Vitality compute different max health");
 // The progression directive's level-1 vs level-50 loadout test.
 Loadout starter{"ordinary_ceramic",{"shoyu_tare","nori","menma"},{}};
 require(computeBuild(one,starter).dodgeCooldownPercent==90,"level 1 with the starting bowl: Nori counts (dodge -10%)");
 require(computeBuild(one,starter).stunPercent==100,"level 1 with the starting bowl: Menma, the 3rd ingredient, is ignored");
 CharacterLevel fifty=atLevel(50);
 Loadout legendaryLoadout{"legendary_worcester",{"double_soup","shoyu_tare","black_garlic_mayu","chashu","nori","menma","narutomaki","wood_ear"},{}};
 require(activeSynergies(legendaryLoadout.ingredientIds).size()>=1,"the legendary loadout activates synergies");
 bool perfectActive=false;
 for(const auto& s:activeSynergies(legendaryLoadout.ingredientIds)) if(s=="perfect_bowl") perfectActive=true;
 require(perfectActive,"the level-50 legendary loadout activates The Perfect Bowl");
 BuildModifiers leg=computeBuild(fifty,legendaryLoadout);
 require(leg.eggSpeedPercent==114,"all 8 legendary-bowl ingredients count: +2 Precision from Perfect Bowl (+4%) and Narutomaki (+10%)");
 require(leg.walkPercent==109,"all 8 legendary-bowl ingredients count: +2 Agility from Perfect Bowl (+4%) and Wood Ear Mushrooms (+5%)");
 require(leg.dodgeCooldownPercent==86,"all 8 legendary-bowl ingredients count: +2 Agility from Perfect Bowl (-4%) and Nori (-10%)");
 require(leg.maxHealth==118,"the level-50 legendary loadout with Perfect Bowl has 118 max health at Vitality 0 (+2 Vitality from Perfect Bowl, +10 Legendary bowl; Rich Foundation needs Paitan Broth)");
 std::cout<<"culinary checks="<<checks<<" PASS\n";
 return 0;
}
