#include "gameplay/session.h"
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"profile_depth2 assertion failed: "<<why<<'\n'; std::exit(1); } }
Session twoProfileSession(ProfileId& a,ProfileId& b) {
 ProfileStore store;
 require(storeCreateProfile(store,0,"A",a),"create A");
 require(storeCreateProfile(store,1,"B",b),"create B");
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
 // 1. Statistics producers: sessions count new bindings, playTicks
 // accrue only for a bound, present slot.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(0,a),"bind A");
  require(prof(s,a)->statistics.sessions==0,"bind alone counts no session yet");
  std::array<Input,12> in{};
  for(int i=0;i<10;i++) s.step(in,1u);
  require(prof(s,a)->statistics.sessions==1,"first played tick counts one session");
  require(prof(s,a)->statistics.playTicks==10,"present bound slot accrues play ticks");
  for(int i=0;i<5;i++) s.step(in,0u);
  require(prof(s,a)->statistics.playTicks==10,"absent bound slot accrues nothing");
  require(s.bindSlotProfile(0,b),"switch to B");
  s.step(in,1u);
  require(prof(s,b)->statistics.sessions==1,"switch plus play counts incoming session");
  require(prof(s,a)->statistics.sessions==1,"switch does not recount outgoing");
  require(s.bindSlotProfile(0,a),"switch back to A");
  s.step(in,1u);
  require(prof(s,a)->statistics.sessions==2,"returning plus play counts a new session");
 }
 // 2. A refused bind changes nothing: no flush of unflushed earnings
 // into the profile, no session counted, bindings untouched.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(0,a),"bind A slot 0");
  s.levels[0].xp=42;
  require(!s.bindSlotProfile(5,a),"duplicate id to second slot refused");
  require(prof(s,a)->level.xp==10,"refused bind does not flush earnings");
  require(prof(s,a)->statistics.sessions==0,"refused bind counts no session");
  require(s.slotBindings.slot[5]==kInvalidProfileId,"refused bind leaves bindings untouched");
  require(!s.bindSlotProfile(12,b),"out-of-range slot refused");
  require(prof(s,a)->level.xp==10,"out-of-range bind does not flush either");
 }
 // 3. Deleting the bound profile resets its slot to fresh defaults:
 // the deleted character does not keep playing from the slot arrays.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(0,a),"bind A");
  require(s.bindSlotProfile(5,b),"bind B");
  s.levels[0].xp=42;
  require(s.profileDelete(a,true),"delete bound A");
  require(s.levels[0].level==1 && s.levels[0].xp==0 && s.mastery[0].xp[0]==0,"deleted profile slot reset fresh");
  require(s.levels[5].level==3 && s.levels[5].xp==7,"surviving binding still derived");
 }
 // 4. Mid-session roster restore derives from the restored roster:
 // a later flush must not resurrect pre-restore slot progression.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  const std::string snapshot=storeSave(s.profileStore);
  require(s.bindSlotProfile(0,a),"bind A");
  s.levels[0].xp=42; s.mastery[0].xp[0]=99;
  require(s.restoreProfiles(snapshot),"restore earlier roster");
  require(s.levels[0].xp==10 && s.mastery[0].xp[0]==5,"restore derives restored progression into slot");
  s.flushSlotsToProfiles();
  require(prof(s,a)->level.xp==10,"flush after restore does not resurrect stale earnings");
 }
 // 5. Restore that drops every binding resets the dropped slots.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(0,a),"bind A");
  ProfileStore empty;
  require(s.restoreProfiles(storeSave(empty)),"restore empty roster");
  require(!s.profileGoverned(),"ungoverned after dropping restore");
  require(s.levels[0].level==1 && s.levels[0].xp==0,"dropped binding slot reset fresh");
 }
 std::cout<<"profile_depth2 checks="<<checks<<" PASS\n";
 return 0;
}
