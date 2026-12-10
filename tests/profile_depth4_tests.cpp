#include "gameplay/session.h"
#include "gameplay/pause_menu.h"
#include <climits>
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"profile_depth4 assertion failed: "<<why<<'\n'; std::exit(1); } }
bool contains(const std::string& s,const std::string& needle) { return s.find(needle)!=std::string::npos; }
Session twoProfileSession(ProfileId& a,ProfileId& b) {
 ProfileStore store;
 require(storeCreateProfile(store,0,"A",a),"create A");
 require(storeCreateProfile(store,1,"B",b),"create B");
 storeConfirmCommitted(store);
 Session s;
 require(s.restoreProfiles(storeSave(store)),"roster restore");
 return s;
}
const CharacterProfile* prof(const Session& s,ProfileId id) { return findProfile(s.profileStore.roster,id); }
int countOccurrences(const std::string& s,const std::string& needle) {
 int n=0; for(std::size_t p=0;(p=s.find(needle,p))!=std::string::npos;p+=needle.size()) ++n; return n;
}
}
int main() {
 // Denominator: identity/host (bind, rebind over host, corrupt
 // hostSlot), roster mutators via the lobby (delete refusals, lobby
 // list), bindings (duplicate flush/drop/count, sessions producer),
 // character sheet (12 slots, corrupt loadout/mastery), stats ledger
 // (act credit ordinal, arena participation deltas), achievements
 // recorded (progress.achievements/preferences still stored with no
 // producer/consumer; untouched).
 // 1. Binding over the host's slot displaces the host profile: host
 // confirmation follows a bound slot, never the stale host id.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(0,a),"bind A slot 0");
  require(s.hostSlot==0 && s.hostProfileId==a && s.campaign.hostId==a,"first binding is host");
  require(s.bindSlotProfile(0,b),"rebind B over the host slot");
  require(s.slotBindings.slot[0]==b,"slot 0 now plays B");
  require(s.hostProfileId==b && s.hostSlot==0 && s.campaign.hostId==b,"host follows the bound occupant");
  require(s.hostConfirms(0) && !s.hostConfirms(1),"host confirmation stays on the bound host slot");
  // A refused bind (corrupt duplicate elsewhere) changes nothing:
  // no flush, no half-bind.
  ProfileId a2=0,b2=0; Session s2=twoProfileSession(a2,b2);
  require(s2.bindSlotProfile(1,a2),"bind A slot 1");
  s2.slotBindings.slot[2]=a2; // corrupt duplicate
  s2.levels[1].xp=42;
  require(!s2.bindSlotProfile(3,b2),"bind refused while duplicate elsewhere stands");
  require(prof(s2,a2)->level.xp==0,"refused bind does not flush");
  require(s2.slotBindings.slot[3]==kInvalidProfileId,"refused bind does not half-bind");
  require(s2.bindSlotProfile(2,b2),"rebinding one duplicate slot repairs and binds");
  require(validSlotBindings(s2.profileStore,s2.slotBindings),"bindings valid after repair rebind");
 }
 // 2. Corrupt hostSlot can neither lock out nor misassign host
 // confirmation; the effective host derives from the bindings.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(5,b),"bind B slot 5");
  s.hostSlot=99;
  require(s.hostConfirms(5) && !s.hostConfirms(0),"out-of-range hostSlot still confirms the bound host");
  require(s.storyHostSlot()==5,"story routing uses the bound host slot");
  s.hostSlot=3; // unbound slot
  require(s.hostConfirms(5) && !s.hostConfirms(3),"unbound hostSlot never confirms");
  s.hostProfileId=999999; // host id bound nowhere: lowest bound slot
  require(s.hostConfirms(5) && s.storyHostSlot()==5,"unbound host id falls to the lowest bound slot");
 }
 // 3. A refused delete flushes nothing: unknown id, invalid id, and
 // unconfirmed deletes all leave unflushed earnings in the slot.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(5,b),"bind B");
  s.levels[5].xp=42;
  require(!s.profileDelete(999999,true),"unknown delete refused");
  require(prof(s,b)->level.xp==0,"unknown delete does not flush");
  require(!s.profileDelete(kInvalidProfileId,true),"invalid delete refused");
  require(prof(s,b)->level.xp==0,"invalid delete does not flush");
  require(!s.profileDelete(b,false),"unconfirmed delete refused");
  require(prof(s,b)->level.xp==0,"unconfirmed delete does not flush");
  require(s.profileDelete(b,true),"confirmed delete of a real profile works");
  require(prof(s,b)==nullptr,"deleted profile is gone");
  require(s.slotBindings.slot[5]==kInvalidProfileId,"deleted binding dropped");
 }
 // 4. Duplicate bindings fail closed everywhere: flush once from the
 // first slot, drop keeps the first, count is distinct profiles, and
 // the sessions/playTicks producer accrues once per tick.
 {
  ProfileStore store; ProfileId c=0;
  require(storeCreateProfile(store,0,"C",c),"create C");
  storeConfirmCommitted(store);
  SlotBindings bind; bind.slot[0]=c; bind.slot[1]=c;
  std::array<CharacterLevel,12> lv{}; std::array<PlayerLoadout,12> lo{}; std::array<TechniqueMastery,12> ma{};
  for(auto& l:lo) l=startingLoadout();
  lv[0].xp=11; lv[1].xp=22;
  require(flushSlotProgression(store,bind,lv,lo,ma)==1,"duplicate binding flushes once");
  require(findProfile(store.roster,c)->level.xp==11,"first slot wins the flush");
  require(boundSlotCount(bind)==1,"duplicate binding counts one seat");
  require(dropInvalidBindings(store,bind)==1,"duplicate binding dropped");
  require(bind.slot[0]==c && bind.slot[1]==kInvalidProfileId,"first binding kept");
  require(validSlotBindings(store,bind),"bindings valid after duplicate drop");
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(0,a),"bind A");
  s.slotBindings.slot[1]=a; // corrupt duplicate
  std::array<Input,12> in{};
  s.step(in,3u);
  require(prof(s,a)->statistics.sessions==1,"duplicate binding counts one session");
  require(prof(s,a)->statistics.playTicks==1,"duplicate binding accrues one play tick");
 }
 // 5. The lobby list offers each profile once and never an id the
 // roster has not issued.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  s.profileStore.roster.profiles.push_back(s.profileStore.roster.profiles[0]); // duplicate id
  CharacterProfile future; require(makeTemplateProfile(2,50,"Future",future),"template future");
  s.profileStore.roster.profiles.push_back(future); // id past nextId
  const std::string list=s.profileListText();
  require(countOccurrences(list,"\nP\t")==2,"lobby lists each issued profile once");
  require(!contains(list,hexEncodeName("Future")),"unissued id never offered");
  require(contains(list,hexEncodeName("A")) && contains(list,hexEncodeName("B")),"issued profiles still listed");
 }
 // 6. Active-profile set fails closed on a corrupt count instead of
 // walking past the fixed array; designateHost refuses a corrupt
 // campaign.
 {
  ProfileStore store; ProfileId c=0;
  require(storeCreateProfile(store,0,"C",c),"create C");
  storeConfirmCommitted(store);
  ActiveProfiles active; active.count=99; active.ids[0]=c;
  require(!isProfileActive(active,c),"corrupt count is never active");
  require(!deactivateProfile(active,c),"corrupt count cannot deactivate");
  active.count=-3;
  require(!isProfileActive(active,c) && !deactivateProfile(active,c),"negative count fails closed");
  active.count=0;
  require(activateProfile(store,active,c,false),"valid activation still works");
  require(isProfileActive(active,c),"active profile reads active");
  require(deactivateProfile(active,c),"valid deactivation still works");
  CampaignSave corrupt; corrupt.campaignId=0;
  require(!designateHost(store,corrupt,c),"no host into a corrupt campaign");
  require(corrupt.hostId==kInvalidProfileId,"refused designation changes nothing");
  CampaignSave good; good.campaignId=7;
  require(designateHost(store,good,c) && good.hostId==c,"valid campaign takes a host");
 }
 // 7. Act-credit ordinal never overflows on a corrupt counter, and
 // arena participation deltas are bounded: a corrupt baseline cannot
 // loop billions of grants or push a counter past its cap.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(0,a),"bind A");
  s.campaign.campaignId=12345;
  findProfile(s.profileStore.roster,a)->statistics.revives=INT_MAX;
  s.grantActCredit(0,CreditKind::Revive); // must not overflow or grant
  require(prof(s,a)->statistics.revives==INT_MAX,"corrupt counter untouched by act grant");
  findProfile(s.profileStore.roster,a)->statistics.revives=99999;
  s.arena.reviveCompletions[0]=100000;
  std::array<int,12> lastRev{}; std::array<int,12> lastCure{}; std::array<int,12> lastGuard{};
  lastRev[0]=INT_MIN; // corrupt baseline
  s.observeArenaParticipation(s.arena,lastRev,lastCure,lastGuard);
  require(prof(s,a)->statistics.revives==100000,"participation grants saturate at the cap");
  require(lastRev[0]==100000,"baseline re-syncs to the arena counter");
 }
 // 8. Character sheet stays honest under corrupt loadout/mastery:
 // unknown bowl/ingredients/techniques render as none, never OOB.
 {
  std::array<CharacterLevel,12> lv{}; std::array<PlayerLoadout,12> lo{}; std::array<TechniqueMastery,12> ma{};
  for(auto& l:lo) l=startingLoadout();
  lo[0].bowl=999; lo[0].ingredients[0]=999; lo[0].ingredients[1]=-5;
  lo[0].techniques[0]=999; lo[0].ownedIngredients=~0u;
  ma[0].xp[0]=INT_MAX;
  const std::string text=characterText(lv,lo,ma);
  require(contains(text,"Bowl: (none)"),"corrupt bowl renders none");
  require(contains(text,"owned of"),"owned count stays bounded by the catalog");
  require(!contains(text,"999"),"corrupt indices never stated");
 }
 std::cout<<"profile_depth4 checks="<<checks<<" PASS\n";
 return 0;
}
