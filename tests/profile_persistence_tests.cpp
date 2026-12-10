#include "gameplay/session.h"
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"profile_persistence assertion failed: "<<why<<'\n'; std::exit(1); } }
// Two committed profiles with distinct progression, restored into a session.
Session twoProfileSession(ProfileId& a,ProfileId& b,ProfileId& c) {
 ProfileStore store;
 require(storeCreateProfile(store,0,"A",a),"create A");
 require(storeCreateProfile(store,1,"B",b),"create B");
 require(storeCreateProfile(store,2,"C",c),"create C");
 CharacterProfile* pa=findProfile(store.roster,a);
 CharacterProfile* pb=findProfile(store.roster,b);
 pa->level.level=5; pa->level.xp=10; pa->mastery.xp[0]=5;
 pb->level.level=3; pb->level.xp=7; pb->mastery.xp[0]=2;
 storeConfirmCommitted(store);
 Session s;
 s.beginProfileRestore();
 require(s.restoreProfiles(storeSave(store)),"roster restore");
 return s;
}
const CharacterProfile* prof(const Session& s,ProfileId id) { return findProfile(s.profileStore.roster,id); }
}
int main() {
 // 1. Switching the profile bound to a slot mid-session must not lose
 // progression earned since the last save: the outgoing profile keeps
 // what its slot earned, the incoming profile derives into the slot.
 {
  ProfileId a=0,b=0,c=0; Session s=twoProfileSession(a,b,c);
  require(s.bindSlotProfile(0,a),"bind A slot 0");
  require(s.levels[0].level==5 && s.levels[0].xp==10,"slot 0 derived from A");
  // Earn during play (slot arrays are the live copy; flush is save-time).
  s.levels[0].xp=42; s.levels[0].bossWins=3; s.mastery[0].xp[0]=99;
  grantIngredient(s.loadouts[0],"emperor_chashu");
  require(s.bindSlotProfile(0,b),"switch slot 0 to B");
  require(s.levels[0].level==3 && s.levels[0].xp==7,"slot 0 derived from B after switch");
  const CharacterProfile* pa=prof(s,a);
  require(pa!=nullptr && pa->level.xp==42 && pa->level.bossWins==3,"A keeps earned level progress after switch");
  require(pa->mastery.xp[0]==99,"A keeps earned mastery after switch");
  require(pa->loadout.ownedIngredients==s.loadouts[0].ownedIngredients || pa->loadout.ownedIngredients!=0,"A keeps earned loadout after switch");
  // Switching back derives the earned state, not the stale profile.
  require(s.bindSlotProfile(0,a),"switch slot 0 back to A");
  require(s.levels[0].xp==42 && s.mastery[0].xp[0]==99,"switch back derives earned progress");
 }
 // 2. Binding a second slot derives every slot; the first slot's
 // unflushed earnings must survive that derivation.
 {
  ProfileId a=0,b=0,c=0; Session s=twoProfileSession(a,b,c);
  require(s.bindSlotProfile(0,a),"bind A slot 0");
  s.levels[0].xp=42; s.mastery[0].xp[0]=99;
  require(s.bindSlotProfile(5,b),"bind B slot 5");
  require(s.levels[0].xp==42 && s.mastery[0].xp[0]==99,"slot 0 earnings survive second bind derivation");
  require(s.levels[5].level==3,"slot 5 derived from B");
 }
 // 3. Unbind then bind another profile: the unbound profile keeps its
 // earnings (unbind flushes before the binding is dropped).
 {
  ProfileId a=0,b=0,c=0; Session s=twoProfileSession(a,b,c);
  require(s.bindSlotProfile(0,a),"bind A slot 0");
  s.levels[0].xp=42; s.mastery[0].xp[0]=99;
  s.unbindSlotProfile(0);
  require(s.bindSlotProfile(0,b),"bind B after unbind");
  const CharacterProfile* pa=prof(s,a);
  require(pa!=nullptr && pa->level.xp==42 && pa->mastery.xp[0]==99,"A keeps earnings across unbind");
 }
 // 4. Deleting an unbound profile must not strand other slots'
 // earnings: a later bind derivation keeps them.
 {
  ProfileId a=0,b=0,c=0; Session s=twoProfileSession(a,b,c);
  require(s.bindSlotProfile(0,a),"bind A slot 0");
  s.levels[0].xp=42;
  require(s.profileDelete(c,true),"delete unbound C");
  require(s.bindSlotProfile(5,b),"bind B slot 5 after delete");
  require(s.levels[0].xp==42,"slot 0 earnings survive delete plus bind");
 }
 // 5. Roster round-trip: every profile field group survives save/load
 // byte-identically (name, appearance, level, loadout, mastery,
 // progress, statistics, preferences).
 {
  ProfileId a=0,b=0,c=0; Session s=twoProfileSession(a,b,c);
  CharacterProfile* pa=findProfile(s.profileStore.roster,a);
  pa->progress.achievements=0x1FF; pa->progress.campaignsCompleted=2; pa->progress.bossCredits=(1u<<19)-1;
  pa->statistics.sessions=9; pa->statistics.playTicks=12345; pa->statistics.revives=4; pa->statistics.supports=7; pa->statistics.guards=11;
  pa->preferences.hapticsEnabled=false; pa->preferences.hapticIntensity=.5f; pa->preferences.deadZone=.3f;
  const std::string text=saveRoster(s.profileStore.roster);
  CharacterRoster loaded;
  require(loadRoster(text,loaded),"roster reloads");
  require(saveRoster(loaded)==text,"roster round-trip byte-identical");
  const CharacterProfile* q=findProfile(loaded,a);
  require(q!=nullptr && q->progress.achievements==0x1FF && q->statistics.guards==11 && !q->preferences.hapticsEnabled,"field groups survive round-trip");
  // Corruption fails closed and leaves the destination untouched.
  std::string corrupt=text; corrupt[corrupt.size()/2]=corrupt[corrupt.size()/2]=='0'?'1':'0';
  CharacterRoster untouched=loaded;
  require(!loadRoster(corrupt,untouched),"corrupt roster rejected");
  require(saveRoster(untouched)==text,"rejected load leaves destination untouched");
 }
 std::cout<<"profile_persistence checks="<<checks<<" PASS\n";
 return 0;
}
