#include "gameplay/profile_routing.h"
#include "gameplay/session.h"
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"profile_routing assertion failed: "<<why<<'\n'; std::exit(1); } }
bool sameLevel(const CharacterLevel& a,const CharacterLevel& b) {
 return a.level==b.level && a.xp==b.xp && a.attributes==b.attributes && a.bossWins==b.bossWins && a.repeatWins==b.repeatWins;
}
bool sameLoadout(const PlayerLoadout& a,const PlayerLoadout& b) {
 return a.bowl==b.bowl && a.ingredients==b.ingredients && a.techniques==b.techniques && a.ownedBowls==b.ownedBowls && a.ownedIngredients==b.ownedIngredients && a.ownedTechniques==b.ownedTechniques;
}
bool sameMastery(const TechniqueMastery& a,const TechniqueMastery& b) { return a.xp==b.xp; }
bool sameArrays(const std::array<CharacterLevel,12>& a,const std::array<CharacterLevel,12>& b,const std::array<PlayerLoadout,12>& c,const std::array<PlayerLoadout,12>& d,const std::array<TechniqueMastery,12>& e,const std::array<TechniqueMastery,12>& f) {
 for(int i=0;i<12;i++) if(!sameLevel(a[static_cast<std::size_t>(i)],b[static_cast<std::size_t>(i)]) || !sameLoadout(c[static_cast<std::size_t>(i)],d[static_cast<std::size_t>(i)]) || !sameMastery(e[static_cast<std::size_t>(i)],f[static_cast<std::size_t>(i)])) return false;
 return true;
}
// A store with two committed profiles carrying distinct, valid
// progression. Profile A: level 5, 10 XP, 2 boss wins, granted bowl +
// ingredient, mastery XP. Profile B: level 3, 7 XP, 1 boss win,
// starting loadout, different mastery XP.
ProfileStore twoProfileStore(ProfileId& a,ProfileId& b) {
 ProfileStore store;
 require(storeCreateProfile(store,0,"A",a),"create A");
 require(storeCreateProfile(store,1,"B",b),"create B");
 CharacterProfile* pa=findProfile(store.roster,a);
 CharacterProfile* pb=findProfile(store.roster,b);
 require(pa!=nullptr && pb!=nullptr,"find created profiles");
 pa->level.level=5; pa->level.xp=10; pa->level.bossWins=2;
 grantBowl(pa->loadout,"reinforced_street"); grantIngredient(pa->loadout,"emperor_chashu");
 pa->mastery.xp[0]=5; pa->mastery.xp[1]=3;
 pb->level.level=3; pb->level.xp=7; pb->level.bossWins=1;
 pb->mastery.xp[0]=2; pb->mastery.xp[12]=9;
 require(validProfile(*pa) && validProfile(*pb),"mutated profiles stay valid");
 storeConfirmCommitted(store);
 require(storeIsCommitted(store,a) && storeIsCommitted(store,b),"both ids committed");
 return store;
}
void freshDefaults(std::array<CharacterLevel,12>& levels,std::array<PlayerLoadout,12>& loadouts,std::array<TechniqueMastery,12>& mastery) {
 levels={}; mastery={};
 for(int i=0;i<12;i++) loadouts[static_cast<std::size_t>(i)]=startingLoadout();
}
}
int main() {
 // 1. Bind rules.
 {
  ProfileId a=0,b=0; ProfileStore store=twoProfileStore(a,b);
  SlotBindings bindings;
  require(!profileGoverned(bindings),"empty bindings not governed");
  require(boundSlotCount(bindings)==0,"empty count 0");
  require(!bindSlot(store,bindings,-1,a),"slot -1 rejected");
  require(!bindSlot(store,bindings,12,a),"slot 12 rejected");
  require(!bindSlot(store,bindings,0,kInvalidProfileId),"invalid id rejected");
  ProfileId pending=0;
  require(storeCreateProfile(store,2,"P",pending),"create pending id");
  require(!storeIsCommitted(store,pending),"pending id uncommitted");
  require(!bindSlot(store,bindings,0,pending),"pending id rejected (M-4)");
  require(bindSlot(store,bindings,0,a),"bind slot 0");
  require(!bindSlot(store,bindings,5,a),"duplicate id rejected");
  require(bindSlot(store,bindings,5,b),"bind slot 5");
  require(profileGoverned(bindings),"governed after binds");
  require(boundSlotCount(bindings)==2,"count 2");
  require(validSlotBindings(store,bindings),"valid set");
  unbindSlot(bindings,0);
  require(bindings.slot[0]==kInvalidProfileId,"unbind clears");
  require(bindSlot(store,bindings,0,a),"rebind after unbind");
  unbindSlot(bindings,-1); unbindSlot(bindings,12);
  require(boundSlotCount(bindings)==2,"out-of-range unbind no-op");
  SlotBindings dup; dup.slot[0]=a; dup.slot[1]=a;
  require(!validSlotBindings(store,dup),"raw duplicate invalid");
  SlotBindings pend; pend.slot[0]=pending;
  require(!validSlotBindings(store,pend),"raw pending invalid");
 }
 // 2. Drop-invalid re-validation after a restore rewind.
 {
  ProfileId a=0,b=0; ProfileStore store=twoProfileStore(a,b);
  SlotBindings bindings;
  require(bindSlot(store,bindings,0,a) && bindSlot(store,bindings,5,b),"bind both");
  ProfileStore rewound;
  require(storeCreateProfile(rewound,0,"A",a),"rewound store has only A");
  storeConfirmCommitted(rewound);
  require(dropInvalidBindings(rewound,bindings)==1,"one binding dropped");
  require(bindings.slot[0]==a && bindings.slot[5]==kInvalidProfileId,"survivor kept, other dropped");
 }
 // 3. Derive: bound slots from profiles, unbound fresh defaults.
 {
  ProfileId a=0,b=0; ProfileStore store=twoProfileStore(a,b);
  SlotBindings bindings;
  require(bindSlot(store,bindings,0,a) && bindSlot(store,bindings,5,b),"bind");
  std::array<CharacterLevel,12> levels; std::array<PlayerLoadout,12> loadouts; std::array<TechniqueMastery,12> mastery;
  freshDefaults(levels,loadouts,mastery);
  levels[0].level=9; // sentinel: derivation must overwrite, not merge
  require(deriveSlotProgression(store,bindings,levels,loadouts,mastery),"derive ok");
  const CharacterProfile* pa=findProfile(store.roster,a);
  const CharacterProfile* pb=findProfile(store.roster,b);
  require(sameLevel(levels[0],pa->level) && sameLoadout(loadouts[0],pa->loadout) && sameMastery(mastery[0],pa->mastery),"slot 0 from A");
  require(sameLevel(levels[5],pb->level) && sameLoadout(loadouts[5],pb->loadout) && sameMastery(mastery[5],pb->mastery),"slot 5 from B");
  for(int i=0;i<12;i++) if(i!=0 && i!=5) {
   require(levels[static_cast<std::size_t>(i)].level==1 && levels[static_cast<std::size_t>(i)].xp==0,"unbound slot fresh level");
   require(sameLoadout(loadouts[static_cast<std::size_t>(i)],startingLoadout()),"unbound slot starting loadout");
   require(sameMastery(mastery[static_cast<std::size_t>(i)],TechniqueMastery{}),"unbound slot zero mastery");
  }
  SlotBindings empty;
  std::array<CharacterLevel,12> keepLevels=levels; std::array<PlayerLoadout,12> keepLoadouts=loadouts; std::array<TechniqueMastery,12> keepMastery=mastery;
  require(!deriveSlotProgression(store,empty,levels,loadouts,mastery),"derive with no bindings refuses");
  require(sameArrays(levels,keepLevels,loadouts,keepLoadouts,mastery,keepMastery),"empty derive changes nothing");
  SlotBindings bad; bad.slot[0]=999999;
  require(!deriveSlotProgression(store,bad,levels,loadouts,mastery),"derive with unknown id fails closed");
  require(sameArrays(levels,keepLevels,loadouts,keepLoadouts,mastery,keepMastery),"failed derive changes nothing");
 }
 // 4. Session: bind derives; legacy restores inert when governed.
 {
  ProfileId a=0,b=0; ProfileStore store=twoProfileStore(a,b);
  const std::string rosterText=storeSave(store);
  Session s;
  s.beginProfileRestore();
  require(s.restoreProfiles(rosterText),"session roster restore");
  require(s.bindSlotProfile(0,a),"session bind slot 0");
  require(s.profileGoverned(),"session governed");
  const CharacterProfile* pa=findProfile(s.profileStore.roster,a);
  require(sameLevel(s.levels[0],pa->level),"session slot 0 derived");
  require(s.levels[1].level==1,"session unbound slot default");
  // Legacy texts (valid but different, and corrupt) are inert.
  std::array<CharacterLevel,12> legacyLevels; std::array<PlayerLoadout,12> legacyLoadouts; std::array<TechniqueMastery,12> legacyMastery;
  freshDefaults(legacyLevels,legacyLoadouts,legacyMastery);
  legacyLevels[0].level=7; legacyLevels[0].xp=3;
  const std::string levelsText=saveLevels(legacyLevels);
  const std::string loadoutsText=saveLoadouts(legacyLoadouts);
  const std::string masteryText=saveMastery(legacyMastery);
  s.beginLevelRestore(); s.beginLoadoutRestore(); s.beginMasteryRestore();
  require(sameLevel(s.levels[0],pa->level),"begin calls preserve derived state when governed");
  require(s.restoreLevels(levelsText),"legacy levels inert-accept");
  require(s.restoreLoadouts(loadoutsText),"legacy loadouts inert-accept");
  require(s.restoreMastery(masteryText),"legacy mastery inert-accept");
  require(sameLevel(s.levels[0],pa->level),"valid legacy text ignored when governed");
  require(s.restoreLevels("garbage"),"corrupt legacy text inert-accept");
  require(s.restoreLoadouts("garbage"),"corrupt loadouts inert-accept");
  require(s.restoreMastery("garbage"),"corrupt mastery inert-accept");
  require(sameLevel(s.levels[0],pa->level),"corrupt legacy text ignored when governed");
  // A profile restore clears bindings; legacy path governs again.
  s.beginProfileRestore();
  require(!s.profileGoverned(),"bindings cleared by profile restore");
  require(s.restoreLevels(levelsText),"legacy levels apply when ungoverned");
  require(s.levels[0].level==7 && s.levels[0].xp==3,"legacy values applied");
  require(!s.restoreLevels("garbage"),"corrupt legacy rejected when ungoverned");
 }
 // 5. Restore order (a): legacy first, then bind.
 {
  ProfileId a=0,b=0; ProfileStore store=twoProfileStore(a,b);
  std::array<CharacterLevel,12> legacyLevels; std::array<PlayerLoadout,12> legacyLoadouts; std::array<TechniqueMastery,12> legacyMastery;
  freshDefaults(legacyLevels,legacyLoadouts,legacyMastery);
  legacyLevels[0].level=8;
  Session s;
  s.beginLevelRestore();
  require(s.restoreLevels(saveLevels(legacyLevels)),"legacy restore first");
  require(s.levels[0].level==8,"legacy state live before bind");
  s.beginProfileRestore();
  require(s.restoreProfiles(storeSave(store)),"roster restore");
  require(s.bindSlotProfile(0,a),"bind after legacy restore");
  require(s.levels[0].level==5,"bind overwrites legacy state");
 }
 // 6. Flush: slot progression returns to profiles; round-trip holds.
 {
  ProfileId a=0,b=0; ProfileStore store=twoProfileStore(a,b);
  Session s;
  s.beginProfileRestore();
  require(s.restoreProfiles(storeSave(store)),"roster restore for flush");
  require(s.bindSlotProfile(0,a) && s.bindSlotProfile(5,b),"bind both for flush");
  s.levels[0].level=6; s.levels[0].xp=4; s.levels[0].bossWins=3;
  s.loadouts[0].bowl=bowlIndex("reinforced_street"); // owned by A via the grant above
  s.loadouts[0].ingredients[1]=ingredientIndex("emperor_chashu"); // owned by A; still 2 equipped
  s.mastery[0].xp[0]=8;
  const std::string nameBefore=findProfile(s.profileStore.roster,a)->displayName;
  s.flushSlotsToProfiles();
  const CharacterProfile* pa=findProfile(s.profileStore.roster,a);
  const CharacterProfile* pb=findProfile(s.profileStore.roster,b);
  require(pa->level.level==6 && pa->level.xp==4 && pa->level.bossWins==3,"flush updates A level");
  require(pa->mastery.xp[0]==8,"flush updates A mastery");
  require(pa->loadout.bowl==bowlIndex("reinforced_street") && pa->loadout.ingredients[1]==ingredientIndex("emperor_chashu"),"flush updates A loadout");
  require(pa->displayName==nameBefore,"flush never touches name");
  require(pb->level.level==3 && pb->level.xp==7,"flush keeps B at derived state");
  require(validProfile(*pa) && validProfile(*pb),"flushed profiles stay valid");
  // Round-trip: save, restore into a fresh session, derive, same state.
  const std::string text=storeSave(s.profileStore);
  Session t;
  t.beginProfileRestore();
  require(t.restoreProfiles(text),"round-trip restore");
  require(t.bindSlotProfile(0,a),"round-trip bind");
  require(t.levels[0].level==6 && t.levels[0].xp==4 && t.levels[0].bossWins==3,"round-trip slot state");
  require(t.mastery[0].xp[0]==8,"round-trip mastery");
  // Flush with an invalid slot mutation skips that slot only.
  Session u;
  u.beginProfileRestore();
  require(u.restoreProfiles(text),"flush-skip restore");
  require(u.bindSlotProfile(0,a) && u.bindSlotProfile(5,b),"flush-skip bind");
  u.levels[0].level=999; // invalid: above kMaxLevel
  u.levels[5].level=4;
  u.flushSlotsToProfiles();
  require(findProfile(u.profileStore.roster,a)->level.level==6,"invalid slot skipped by flush");
  require(findProfile(u.profileStore.roster,b)->level.level==4,"valid slot still flushed");
  // Flush ungoverned is a no-op.
  Session v;
  v.beginProfileRestore();
  require(v.restoreProfiles(text),"ungoverned restore");
  const std::string before=storeSave(v.profileStore);
  v.levels[0].level=9;
  v.flushSlotsToProfiles();
  require(storeSave(v.profileStore)==before,"ungoverned flush no-op");
  // Flush skips a bound id removed from the roster.
  Session w;
  w.beginProfileRestore();
  require(w.restoreProfiles(text),"removed-id restore");
  require(w.bindSlotProfile(0,a),"removed-id bind");
  require(removeProfile(w.profileStore.roster,a,true),"remove bound profile");
  w.levels[0].level=9;
  w.flushSlotsToProfiles();
  require(findProfile(w.profileStore.roster,a)==nullptr,"removed profile stays removed");
 }
 // 7. Ungoverned legacy load stays byte-identical.
 {
  std::array<CharacterLevel,12> levels; std::array<PlayerLoadout,12> loadouts; std::array<TechniqueMastery,12> mastery;
  freshDefaults(levels,loadouts,mastery);
  levels[0].level=4; levels[0].xp=11; levels[3].level=2;
  const std::string levelsText=saveLevels(levels);
  const std::string loadoutsText=saveLoadouts(loadouts);
  const std::string masteryText=saveMastery(mastery);
  Session s;
  s.beginLevelRestore(); s.beginLoadoutRestore(); s.beginMasteryRestore();
  require(s.restoreLevels(levelsText) && s.restoreLoadouts(loadoutsText) && s.restoreMastery(masteryText),"ungoverned restores");
  require(saveLevels(s.levels)==levelsText,"levels round-trip byte-identical");
  require(saveLoadouts(s.loadouts)==loadoutsText,"loadouts round-trip byte-identical");
  require(saveMastery(s.mastery)==masteryText,"mastery round-trip byte-identical");
 }
 // 8. bossFightActive predicate across states.
 {
  Session fresh;
  require(!fresh.bossFightActive(),"fresh session: no fight");
  Session walk;
  walk.opening.stage=OpeningStage::Entrance;
  require(!walk.bossFightActive(),"opening walk: no fight");
  Session fight;
  fight.opening.stage=OpeningStage::Fight;
  require(fight.bossFightActive(),"fight stage, undecided: fight active");
  Session defeat;
  defeat.opening.stage=OpeningStage::Fight;
  defeat.progress.result=RunResult::Defeat;
  require(!defeat.bossFightActive(),"defeat decided: no fight");
  Session victory;
  victory.opening.stage=OpeningStage::Fight;
  victory.progress.result=RunResult::Victory;
  require(!victory.bossFightActive(),"victory decided: no fight");
  Session beaten;
  beaten.opening.stage=OpeningStage::Fight;
  beaten.arena.targetHealth=0;
  require(!beaten.bossFightActive(),"boss HP zero: no fight");
  Session exploring;
  exploring.opening.stage=OpeningStage::Fight;
  exploring.world.enter(1);
  require(!exploring.bossFightActive(),"exploring: no fight");
  Session regional;
  require(regional.startRegionalFight(BossId::KettleWarden,1),"start regional");
  require(regional.bossFightActive(),"regional encounter: fight active");
  Session regionalExplore;
  require(regionalExplore.startRegionalFight(BossId::KettleWarden,1),"start regional 2");
  regionalExplore.world.enter(1);
  require(!regionalExplore.bossFightActive(),"exploring beats regional holder");
 }
 // 9. XP awards stay presence-gated under flapping presence.
 {
  Session s;
  s.awardXp(1,100,false);
  require(s.levels[0].xp>0 || s.levels[0].level>1,"slot 0 awarded");
  require(s.levels[1].level==1 && s.levels[1].xp==0,"absent slot 1 not awarded");
  require(s.levels[2].level==1 && s.levels[2].xp==0,"absent slot 2 not awarded");
  const int xp0=s.levels[0].xp, lv0=s.levels[0].level;
  s.awardXp(0x2,100,false); // only slot 1 present now
  require(s.levels[1].xp>0 || s.levels[1].level>1,"slot 1 awarded when present");
  require(s.levels[0].xp==xp0 && s.levels[0].level==lv0,"slot 0 untouched when absent");
  const int xp1=s.levels[1].xp, lv1=s.levels[1].level;
  s.awardXp(0,100,false);
  require(s.levels[0].xp==xp0 && s.levels[0].level==lv0 && s.levels[1].xp==xp1 && s.levels[1].level==lv1,"empty presence awards nothing");
 }
 // 10. Governed saves (G-047 A-E1): a partial bind followed by a save
 // preserves unbound slots' legacy record values; bound slots mirror
 // the live (profile-derived) arrays.
 {
  std::array<CharacterLevel,12> legacyLevels; std::array<PlayerLoadout,12> legacyLoadouts; std::array<TechniqueMastery,12> legacyMastery;
  freshDefaults(legacyLevels,legacyLoadouts,legacyMastery);
  for(int i=0;i<12;i++) {
   legacyLevels[static_cast<std::size_t>(i)].level=1+i; legacyLevels[static_cast<std::size_t>(i)].xp=i; legacyLevels[static_cast<std::size_t>(i)].bossWins=i; legacyLevels[static_cast<std::size_t>(i)].attributes[0]=i;
   legacyMastery[static_cast<std::size_t>(i)].xp[0]=i+1; legacyMastery[static_cast<std::size_t>(i)].xp[5]=i;
  }
  grantBowl(legacyLoadouts[3],"reinforced_street");
  grantIngredient(legacyLoadouts[7],"emperor_chashu");
  Session s;
  s.beginLevelRestore(); s.beginLoadoutRestore(); s.beginMasteryRestore();
  require(s.restoreLevels(saveLevels(legacyLevels)) && s.restoreLoadouts(saveLoadouts(legacyLoadouts)) && s.restoreMastery(saveMastery(legacyMastery)),"legacy restores for governed save");
  require(s.saveLevelsText()==saveLevels(s.levels),"ungoverned levels save identical");
  require(s.saveLoadoutsText()==saveLoadouts(s.loadouts),"ungoverned loadouts save identical");
  require(s.saveMasteryText()==saveMastery(s.mastery),"ungoverned mastery save identical");
  ProfileId a=0,b=0; ProfileStore store=twoProfileStore(a,b);
  s.beginProfileRestore();
  require(s.restoreProfiles(storeSave(store)),"roster restore for governed save");
  require(s.bindSlotProfile(0,a),"partial bind slot 0");
  require(s.profileGoverned(),"governed after partial bind");
  require(s.levels[1].level==1 && s.levels[1].xp==0,"unbound slot reset in memory by derive");
  const CharacterProfile* pa=findProfile(s.profileStore.roster,a);
  std::array<CharacterLevel,12> savedLevels; std::array<PlayerLoadout,12> savedLoadouts; std::array<TechniqueMastery,12> savedMastery;
  require(loadLevels(s.saveLevelsText(),savedLevels),"governed levels save parses");
  require(loadLoadouts(s.saveLoadoutsText(),savedLevels,savedLoadouts),"governed loadouts save parses");
  require(loadMastery(s.saveMasteryText(),savedMastery),"governed mastery save parses");
  require(sameLevel(savedLevels[0],pa->level),"bound slot mirrors profile level");
  require(sameLoadout(savedLoadouts[0],pa->loadout),"bound slot mirrors profile loadout");
  require(sameMastery(savedMastery[0],pa->mastery),"bound slot mirrors profile mastery");
  for(int i=1;i<12;i++) {
   require(sameLevel(savedLevels[static_cast<std::size_t>(i)],legacyLevels[static_cast<std::size_t>(i)]),"unbound slot legacy level preserved");
   require(sameLoadout(savedLoadouts[static_cast<std::size_t>(i)],legacyLoadouts[static_cast<std::size_t>(i)]),"unbound slot legacy loadout preserved");
   require(sameMastery(savedMastery[static_cast<std::size_t>(i)],legacyMastery[static_cast<std::size_t>(i)]),"unbound slot legacy mastery preserved");
  }
  require(s.levels[1].level==1,"governed save does not mutate live arrays");
  // A second bind must not disturb the snapshot: slots 0 and 5 mirror,
  // every other slot still keeps its legacy values.
  require(s.bindSlotProfile(5,b),"second bind slot 5");
  const CharacterProfile* pb=findProfile(s.profileStore.roster,b);
  require(loadLevels(s.saveLevelsText(),savedLevels),"governed levels save parses after second bind");
  require(sameLevel(savedLevels[0],pa->level) && sameLevel(savedLevels[5],pb->level),"both bound slots mirror after second bind");
  for(int i=0;i<12;i++) if(i!=0 && i!=5) require(sameLevel(savedLevels[static_cast<std::size_t>(i)],legacyLevels[static_cast<std::size_t>(i)]),"unbound slot legacy level preserved after second bind");
  // Unbinding everything returns to ungoverned saves (live arrays).
  s.unbindSlotProfile(0); s.unbindSlotProfile(5);
  require(!s.profileGoverned(),"ungoverned after unbind all");
  require(s.saveLevelsText()==saveLevels(s.levels),"ungoverned save after unbind writes live arrays");
 }
 // 11. Governed save with no prior restore: snapshots are fresh
 // defaults, so the governed save equals the live arrays exactly.
 {
  ProfileId a=0,b=0; ProfileStore store=twoProfileStore(a,b);
  Session s;
  s.beginProfileRestore();
  require(s.restoreProfiles(storeSave(store)),"roster restore, no legacy");
  require(s.bindSlotProfile(0,a),"bind with no legacy restore");
  require(s.saveLevelsText()==saveLevels(s.levels),"no-restore governed levels save equals live arrays");
  require(s.saveLoadoutsText()==saveLoadouts(s.loadouts),"no-restore governed loadouts save equals live arrays");
  require(s.saveMasteryText()==saveMastery(s.mastery),"no-restore governed mastery save equals live arrays");
 }
 std::cout<<"profile_routing checks="<<checks<<" PASS\n";
 return 0;
}
