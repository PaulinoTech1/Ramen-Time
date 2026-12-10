#include "gameplay/session.h"
#include "gameplay/pause_menu.h"
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"profile_depth3 assertion failed: "<<why<<'\n'; std::exit(1); } }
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
}
int main() {
 // 1. Host identity fails closed: the invalid id matches every unbound
 // slot, so naming it host must not move host confirmation to an
 // unbound slot.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(5,b),"bind B slot 5");
  require(s.hostSlot==5 && s.hostProfileId==b,"bound slot is host");
  require(!s.setHostProfile(kInvalidProfileId),"invalid id cannot be named host");
  require(s.hostSlot==5 && s.hostProfileId==b && s.campaign.hostId==b,"refused host naming changes nothing");
  require(s.hostConfirms(5) && !s.hostConfirms(0),"host confirmation stays with the bound host");
  require(!s.setHostProfile(999999u),"unknown id cannot be named host");
  require(s.setHostProfile(b),"bound id can be named host");
 }
 // 2. Unbinding a slot that holds no binding is a no-op: it must not
 // flush unflushed slot earnings into profiles as a side effect.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(5,b),"bind B");
  s.levels[5].xp=42;
  s.unbindSlotProfile(99);
  require(prof(s,b)->level.xp==0,"out-of-range unbind does not flush");
  s.unbindSlotProfile(-1);
  require(prof(s,b)->level.xp==0,"negative unbind does not flush");
  s.unbindSlotProfile(0);
  require(prof(s,b)->level.xp==0,"unbound-slot unbind does not flush");
  require(s.slotBindings.slot[5]==b,"no-op unbinds leave bindings untouched");
  s.unbindSlotProfile(5);
  require(prof(s,b)->level.xp==42,"real unbind still flushes earnings first");
  require(s.slotBindings.slot[5]==kInvalidProfileId,"real unbind clears the binding");
 }
 // 3. Roster mutators fail closed on a corrupt roster instead of
 // compounding it: a rewound nextId must not mint a duplicate id, and
 // the invalid id never renames or deletes a corrupt entry.
 {
  CharacterRoster r; ProfileId x=0;
  require(createProfile(r,0,"X",x),"create X");
  r.nextId=x; // corrupt: next create would duplicate x
  ProfileId y=777;
  require(!createProfile(r,1,"Y",y),"create on rewound nextId refused");
  require(y==777 && r.profiles.size()==1u,"refused create changes nothing");
  CharacterRoster r2; CharacterProfile p;
  require(makeTemplateProfile(0,1,"Z",p),"template Z");
  p.id=kInvalidProfileId; r2.profiles.push_back(p); r2.nextId=2;
  require(!renameProfile(r2,kInvalidProfileId,"Q"),"invalid id cannot rename");
  require(r2.profiles[0].displayName=="Z","refused rename changes nothing");
  require(!removeProfile(r2,kInvalidProfileId,true),"invalid id cannot delete");
  require(r2.profiles.size()==1u,"refused delete changes nothing");
  CharacterAppearance app;
  require(!setProfileAppearance(r2,kInvalidProfileId,app),"invalid id cannot restyle");
  // Duplicate ids: no mutator picks one arbitrarily.
  CharacterRoster r3; ProfileId d=0;
  require(createProfile(r3,0,"D",d),"create D");
  r3.profiles.push_back(r3.profiles[0]); r3.nextId=3;
  require(!renameProfile(r3,d,"E"),"duplicate id rename refused");
  require(!removeProfile(r3,d,true),"duplicate id delete refused");
  require(r3.profiles.size()==2u,"duplicate refusals change nothing");
 }
 // 4. The lobby list never offers a corrupt profile: invalid entries
 // are omitted, valid ones still list with their true level.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  CharacterProfile bad; require(makeTemplateProfile(2,50,"Bad",bad),"template bad");
  bad.level.level=999; s.profileStore.roster.profiles.push_back(bad);
  const std::string list=s.profileListText();
  require(!contains(list,"\t999\n"),"corrupt level never listed");
  require(!contains(list,hexEncodeName("Bad")),"corrupt profile omitted from lobby list");
  require(contains(list,hexEncodeName("A")),"valid profile still listed");
  require(contains(list,hexEncodeName("B")),"second valid profile still listed");
 }
 // 5. Character sheet honesty under corrupt slot state: level, XP,
 // attributes, and points read inside their valid ranges.
 {
  std::array<CharacterLevel,12> lv{}; std::array<PlayerLoadout,12> lo{}; std::array<TechniqueMastery,12> ma{};
  for(auto& l:lo) l=startingLoadout();
  lv[0].level=999; lv[0].xp=-50; lv[0].attributes[0]=-3; lv[0].attributes[1]=99;
  lv[1].level=0; lv[1].xp=99999;
  const std::string text=characterText(lv,lo,ma);
  require(contains(text,"P1 June | Lv 50 | XP 0 (max level)"),"over-range level and negative xp clamp on the sheet");
  require(!contains(text,"Lv 999") && !contains(text,"XP -50"),"corrupt values never stated");
  require(contains(text,"Vitality 0 Strength 20"),"attributes clamp to the valid range");
  require(contains(text,"P2 Theo | Lv 1 | XP 100/100 to Lv 2"),"under-range level and over-cap xp clamp on the sheet");
  require(!contains(text,"Points 1001"),"points never exceed the level budget");
 }
 // 6. Credit application fails closed on a corrupt profile: the event
 // is rejected unrecorded, so it can still apply after repair, and no
 // counter is pushed further out of range.
 {
  ProfileStore store; ProfileId c=0;
  require(storeCreateProfile(store,0,"C",c),"create C");
  storeConfirmCommitted(store);
  findProfile(store.roster,c)->statistics.revives=100001;
  std::vector<std::uint64_t> ids;
  CreditEvent e; e.eventId=1; e.profileId=c; e.kind=CreditKind::Revive;
  require(applyCredit(store,e,ids)==CreditResult::Rejected,"credit on corrupt profile rejected");
  require(ids.empty(),"rejected credit is not recorded");
  require(findProfile(store.roster,c)->statistics.revives==100001,"rejected credit changes no counter");
  findProfile(store.roster,c)->statistics.revives=100000;
  require(applyCredit(store,e,ids)==CreditResult::Applied,"same event applies after repair");
  require(findProfile(store.roster,c)->statistics.revives==100000,"counter saturates at the cap");
 }
 // 7. Sessions/playTicks producers clamp corrupt counters back into
 // the valid range instead of leaving an unloadable profile behind.
 {
  ProfileId a=0,b=0; Session s=twoProfileSession(a,b);
  require(s.bindSlotProfile(0,a),"bind A");
  CharacterProfile* p=findProfile(s.profileStore.roster,a);
  p->statistics.sessions=-5; p->statistics.playTicks=100000001;
  std::array<Input,12> in{};
  s.step(in,1u);
  require(prof(s,a)->statistics.sessions==1,"corrupt sessions clamp then count the session");
  require(prof(s,a)->statistics.playTicks==100000000,"corrupt playTicks clamp to the cap");
  require(validProfile(*prof(s,a)),"profile is valid again after the tick");
 }
 std::cout<<"profile_depth3 checks="<<checks<<" PASS\n";
 return 0;
}
