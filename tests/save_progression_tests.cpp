// Save/progression integration (expansion Phase H): legacy-write
// removal, v2 adoption policy, credit-log persistence, reward
// ownership + completion credit, campaign wiring, RTPROFILE 2, and
// adversarial restore/migrate sequences. All fixtures are synthetic
// save texts built by the real serializers; no device saves.
#include "gameplay/profile_routing.h"
#include "gameplay/session.h"
#include "gameplay/credit_log.h"
#include "gameplay/save_migration.h"
#include "gameplay/boss_encounter.h"
#include "gameplay/bosses/rail_conductor.h"
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"save_progression assertion failed: "<<why<<'\n'; std::exit(1); } }
using Inputs=std::array<Input,12>;
Inputs idleInputs() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
CharacterLevel atLevel(int level) { CharacterLevel c; c.level=level; return c; }
bool sameLevel(const CharacterLevel& a,const CharacterLevel& b) {
 return a.level==b.level && a.xp==b.xp && a.attributes==b.attributes && a.bossWins==b.bossWins && a.repeatWins==b.repeatWins;
}
bool sameLoadout(const PlayerLoadout& a,const PlayerLoadout& b) {
 return a.bowl==b.bowl && a.ingredients==b.ingredients && a.techniques==b.techniques && a.ownedBowls==b.ownedBowls && a.ownedIngredients==b.ownedIngredients && a.ownedTechniques==b.ownedTechniques;
}
bool sameProfile(const CharacterProfile& a,const CharacterProfile& b) {
 return a.id==b.id && a.displayName==b.displayName && a.appearance.r==b.appearance.r && a.appearance.g==b.appearance.g && a.appearance.b==b.appearance.b && a.appearance.symbol==b.appearance.symbol && a.appearance.silhouette==b.appearance.silhouette && sameLevel(a.level,b.level) && sameLoadout(a.loadout,b.loadout) && a.mastery.xp==b.mastery.xp && a.progress.achievements==b.progress.achievements && a.progress.campaignsCompleted==b.progress.campaignsCompleted && a.progress.bossCredits==b.progress.bossCredits && a.statistics.sessions==b.statistics.sessions && a.statistics.playTicks==b.statistics.playTicks && a.statistics.revives==b.statistics.revives && a.statistics.supports==b.statistics.supports && a.statistics.guards==b.statistics.guards && a.preferences.hapticsEnabled==b.preferences.hapticsEnabled && a.preferences.hapticIntensity==b.preferences.hapticIntensity && a.preferences.deadZone==b.preferences.deadZone;
}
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
// A governed session: roster restored, campaign id assigned, slots
// 0 and 1 bound to the two profiles.
void govern(Session& s,ProfileId& a,ProfileId& b) {
 ProfileStore store=twoProfileStore(a,b);
 s.beginProfileRestore();
 require(s.restoreProfiles(storeSave(store)),"roster restore for governed session");
 s.beginCampaignRestore();
 s.assignFreshCampaignId(123456789ull);
 require(s.campaign.campaignId!=0,"campaign id assigned");
 require(s.bindSlotProfile(0,a),"bind slot 0");
 require(s.bindSlotProfile(1,b),"bind slot 1");
 require(s.profileGoverned(),"governed");
}
std::string v1LevelsText(const std::array<CharacterLevel,12>& party) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(int i=0;i<4;i++) { const auto& c=party[static_cast<std::size_t>(i)]; s<<c.level<<' '<<c.xp<<' '; for(int a:c.attributes) s<<a<<' '; s<<c.bossWins<<' '<<c.repeatWins<<' '; }
 const auto payload=s.str(); return "RTLEVEL 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
std::string v1LoadoutsText(const std::array<PlayerLoadout,12>& party) {
 std::ostringstream s; s.imbue(std::locale::classic());
 for(int i=0;i<4;i++) { const auto& l=party[static_cast<std::size_t>(i)]; s<<l.bowl<<' '; for(int v:l.ingredients) s<<v<<' '; for(int t:l.techniques) s<<t<<' '; s<<l.ownedBowls<<' '<<l.ownedIngredients<<' '<<l.ownedTechniques<<' '; }
 const auto payload=s.str(); return "RTLOADOUT 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
std::string v1MasteryText(const std::array<TechniqueMastery,12>& party) {
 std::string out="RTMASTERY 1\n";
 for(int p=0;p<4;p++) { for(int i=0;i<13;i++) { if(i) out+=' '; out+=std::to_string(party[static_cast<std::size_t>(p)].xp[static_cast<std::size_t>(i)]); } out+='\n'; }
 return out;
}
void freshDefaults(std::array<CharacterLevel,12>& levels,std::array<PlayerLoadout,12>& loadouts,std::array<TechniqueMastery,12>& mastery) {
 levels={}; mastery={};
 for(int i=0;i<12;i++) loadouts[static_cast<std::size_t>(i)]=startingLoadout();
}
}
int main() {
 // 1. RTPROFILE 2: v2 writes, v1 loads with zeroed supports/guards,
 // canonicality is checked in the loaded version.
 {
  CharacterRoster roster; ProfileId id=0;
  require(createProfile(roster,0,"Noor",id),"create template profile");
  CharacterProfile* p=findProfile(roster,id);
  p->statistics.supports=7; p->statistics.guards=11; p->statistics.revives=3;
  require(validProfile(*p),"profile with act stats valid");
  const std::string v2=saveRoster(roster);
  require(v2.rfind("RTPROFILE 2 ",0)==0,"saveRoster writes v2");
  CharacterRoster back;
  require(loadRoster(v2,back),"v2 round-trips");
  const CharacterProfile* q=findProfile(back,id);
  require(q!=nullptr && q->statistics.supports==7 && q->statistics.guards==11 && q->statistics.revives==3,"v2 stats survive");
  const std::string v1=saveRosterVersion(roster,1);
  require(v1.rfind("RTPROFILE 1 ",0)==0,"v1 serializer writes v1");
  CharacterRoster v1back;
  require(loadRoster(v1,v1back),"v1 loads");
  const CharacterProfile* r=findProfile(v1back,id);
  require(r!=nullptr && r->statistics.supports==0 && r->statistics.guards==0 && r->statistics.revives==3,"v1 loads with zeroed act stats, revives kept");
  require(saveRoster(v1back).rfind("RTPROFILE 2 ",0)==0,"re-saving a v1 load writes v2");
  CharacterRoster v3back;
  std::string v3=v2; v3.replace(0,11,"RTPROFILE 3");
  require(!loadRoster(v3,v3back),"v3 header rejected");
  CharacterRoster bad;
  std::string noncanon=v1; noncanon.insert(noncanon.find('\n')+1," ");
  require(!loadRoster(noncanon,bad),"non-canonical v1 rejected");
  CharacterProfile over=*p; over.statistics.supports=100001;
  require(!validProfile(over),"supports above cap invalid");
  over=*p; over.statistics.guards=-1;
  require(!validProfile(over),"negative guards invalid");
  CharacterRoster trunc;
  std::string v2short=v1; v2short.replace(0,11,"RTPROFILE 2");
  require(!loadRoster(v2short,trunc),"v2 header over a v1 payload rejected");
 }
 // 2. Credit log codec + bound + event-id derivation.
 {
  CreditLog log;
  require(saveCreditLog(log).rfind("RTAPPLIED 1 ",0)==0,"empty log serializes with the RTAPPLIED magic");
  CreditLog empty;
  require(loadCreditLog(saveCreditLog(log),empty) && empty.ids.empty(),"empty log round-trips");
  creditLogRecord(log,11); creditLogRecord(log,22); creditLogRecord(log,11);
  require(log.ids.size()==2 && creditLogContains(log,11) && creditLogContains(log,22),"duplicate record is a no-op");
  creditLogRecord(log,0);
  require(log.ids.size()==2,"zero id never recorded");
  CreditLog back;
  require(loadCreditLog(saveCreditLog(log),back) && back.ids==log.ids,"log round-trips");
  CreditLog bad;
  require(!loadCreditLog("RTAPPLIED 1 999\n11\n",bad),"bad hash rejected");
  require(!loadCreditLog("RTAPPLIED 2 0\n",bad),"bad version rejected");
  require(!loadCreditLog(std::string(65537,'x'),bad),"oversize rejected");
  CreditLog big;
  for(std::uint64_t i=1;i<=2050;i++) creditLogRecord(big,i*2+1);
  require(big.ids.size()==kMaxCreditLogIds,"bound enforced at 2048");
  require(!creditLogContains(big,3) && creditLogContains(big,4101),"oldest evicted, newest retained");
  const std::uint64_t v1a=victoryCreditEventId(100,3,1,7),v1b=victoryCreditEventId(100,3,1,7);
  require(v1a==v1b && (v1a&1u)!=0,"victory id deterministic and odd");
  require(victoryCreditEventId(101,3,1,7)!=v1a,"campaign distinguishes victory ids");
  require(victoryCreditEventId(100,4,1,7)!=v1a,"boss distinguishes victory ids");
  require(victoryCreditEventId(100,3,2,7)!=v1a,"ordinal distinguishes victory ids");
  require(victoryCreditEventId(100,3,1,8)!=v1a,"recipient distinguishes victory ids");
  const std::uint64_t a1=actCreditEventId(100,7,CreditKind::Revive,1);
  require(a1!=v1a,"act and victory domains separated");
  require(actCreditEventId(100,7,CreditKind::Support,1)!=a1,"kind distinguishes act ids");
  require(actCreditEventId(100,7,CreditKind::Revive,2)!=a1,"ordinal distinguishes act ids");
  require(actCreditEventId(101,7,CreditKind::Revive,1)!=a1,"campaign distinguishes act ids");
  const std::uint64_t c1=deriveFreshCampaignId(1),c2=deriveFreshCampaignId(2);
  require(c1!=0 && (c1&1u)!=0 && c1!=c2,"fresh campaign ids nonzero, odd, distinct");
  require(deriveFreshCampaignId(1)==c1,"fresh campaign id deterministic");
 }
 // 3. applyCredit per-kind effects, idempotency, M-4 gate, saturation.
 {
  ProfileStore store; ProfileId a=0;
  require(storeCreateProfile(store,0,"A",a),"create for credit");
  std::vector<std::uint64_t> applied;
  CreditEvent uncommitted; uncommitted.eventId=101; uncommitted.profileId=a; uncommitted.kind=CreditKind::Damage; uncommitted.bossId=3;
  require(applyCredit(store,uncommitted,applied)==CreditResult::Rejected,"uncommitted profile cannot accrue");
  storeConfirmCommitted(store);
  require(applyCredit(store,uncommitted,applied)==CreditResult::Applied,"committed profile accrues");
  const CharacterProfile* p=findProfile(store.roster,a);
  require((p->progress.bossCredits&(1u<<3))!=0 && p->statistics.revives==0 && p->statistics.supports==0 && p->statistics.guards==0,"damage sets only the boss bit");
  require(applyCredit(store,uncommitted,applied)==CreditResult::AlreadyApplied,"replay is a no-op");
  CreditEvent revive; revive.eventId=102; revive.profileId=a; revive.kind=CreditKind::Revive; revive.bossId=-1;
  require(applyCredit(store,revive,applied)==CreditResult::Applied,"revive applies");
  require(p->statistics.revives==1 && p->progress.bossCredits==(1u<<3),"revive without boss context sets no bit");
  CreditEvent support; support.eventId=103; support.profileId=a; support.kind=CreditKind::Support; support.bossId=-1;
  CreditEvent guard; guard.eventId=104; guard.profileId=a; guard.kind=CreditKind::Guard; guard.bossId=-1;
  require(applyCredit(store,support,applied)==CreditResult::Applied && applyCredit(store,guard,applied)==CreditResult::Applied,"support and guard apply");
  require(p->statistics.supports==1 && p->statistics.guards==1,"act counters increment");
  CreditEvent complete; complete.eventId=105; complete.profileId=a; complete.kind=CreditKind::Damage; complete.bossId=14; complete.campaignCompleted=true;
  require(applyCredit(store,complete,applied)==CreditResult::Applied,"completion applies");
  require(p->progress.campaignsCompleted==1 && (p->progress.bossCredits&(1u<<14))!=0,"completion increments and sets the bit");
  require(applyCredit(store,complete,applied)==CreditResult::AlreadyApplied && p->progress.campaignsCompleted==1,"completion replay is a no-op");
  CreditEvent bad; bad.eventId=0; bad.profileId=a;
  require(applyCredit(store,bad,applied)==CreditResult::Rejected,"zero event id rejected");
  CharacterProfile* pm=findProfile(store.roster,a);
  pm->statistics.guards=100000;
  CreditEvent sat; sat.eventId=106; sat.profileId=a; sat.kind=CreditKind::Guard; sat.bossId=-1;
  require(applyCredit(store,sat,applied)==CreditResult::Applied && pm->statistics.guards==100000,"saturated counter stays capped, event recorded");
  require(applied.size()==6,"six events recorded");
 }
 // 4. Victory credit through Session: ownership, presence, completion
 // policy, inertness without campaign or bindings.
 {
  Session s; ProfileId a=0,b=0; govern(s,a,b);
  const std::uint64_t campaignId=s.campaign.campaignId;
  s.recordRegionalVictory(BossId::KettleWarden,0x3);
  const CharacterProfile* pa=findProfile(s.profileStore.roster,a);
  const CharacterProfile* pb=findProfile(s.profileStore.roster,b);
  require((pa->progress.bossCredits&1u)!=0 && (pb->progress.bossCredits&1u)!=0,"both present profiles gain the Kettle bit");
  require(pa->progress.campaignsCompleted==0 && pb->progress.campaignsCompleted==0,"regional victory never completes");
  require(s.creditLog.ids.size()==2,"two victory events recorded");
  s.recordRegionalVictory(BossId::KettleWarden,0x1);
  require(s.creditLog.ids.size()==3,"absent slot gains nothing on the repeat");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].victoryCount==2,"victory count advances");
  s.recordOpeningVictory(0x3);
  require((pa->progress.bossCredits&(1u<<14))!=0 && pa->progress.campaignsCompleted==0,"opening victory sets the Golden bit, never completes");
  s.recordRegionalVictory(BossId::GoldenChicken,0x3);
  require(pa->progress.campaignsCompleted==1 && pb->progress.campaignsCompleted==1,"rematch victory completes for every present profile");
  s.recordRegionalVictory(BossId::GoldenChicken,0x3);
  require(pa->progress.campaignsCompleted==2,"every rematch victory counts, including repeats");
  s.recordSusanoVictory(0x3);
  require((pa->progress.bossCredits&(1u<<18))!=0 && pa->progress.campaignsCompleted==2,"Susano victory sets the bit, never completes");
  require(s.campaign.campaignId==campaignId,"campaign id unchanged by victories");
  Session plain; ProfileId c=0,d=0;
  ProfileStore store=twoProfileStore(c,d);
  plain.beginProfileRestore();
  require(plain.restoreProfiles(storeSave(store)),"roster restore without campaign");
  require(plain.bindSlotProfile(0,c),"bind without campaign");
  plain.recordRegionalVictory(BossId::KettleWarden,0x1);
  require(plain.creditLog.ids.empty(),"no campaign id means no credit");
  Session unbound;
  unbound.beginCampaignRestore(); unbound.assignFreshCampaignId(999ull);
  unbound.recordRegionalVictory(BossId::KettleWarden,0x1);
  require(unbound.creditLog.ids.empty(),"no bindings means no credit");
 }
 // 5. Replay protection across save/restore: a checkpoint rollback
 // regenerates the same event id, and the restored log dedups it.
 {
  Session s; ProfileId a=0,b=0; govern(s,a,b);
  s.recordRegionalVictory(BossId::GoldenChicken,0x3);
  const std::string rosterText=saveRoster(s.profileStore.roster);
  const std::string logText=s.saveCreditLogText();
  const std::string campaignText=s.saveCampaignText();
  const std::size_t logSize=s.creditLog.ids.size();
  Session s2;
  s2.beginProfileRestore();
  require(s2.restoreProfiles(rosterText),"roster restore for replay");
  s2.beginCampaignRestore();
  require(s2.restoreCampaign(campaignText),"campaign restore for replay");
  require(s2.restoreCreditLog(logText),"credit log restore for replay");
  require(s2.bindSlotProfile(0,a) && s2.bindSlotProfile(1,b),"re-bind after restore");
  const CharacterProfile* pa2=findProfile(s2.profileStore.roster,a);
  require(pa2->progress.campaignsCompleted==1,"restored completion count");
  s2.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].victoryCount=0;
  s2.recordRegionalVictory(BossId::GoldenChicken,0x3);
  require(s2.creditLog.ids.size()==logSize,"replayed victory adds no events");
  require(pa2->progress.campaignsCompleted==1,"replayed completion does not double-count");
  require(s2.creditLog.ids.size()==2,"log holds exactly the two original grants");
 }
 // 6. Arena counters: real revive/cure/guard completions increment.
 {
  Arena arena(false); arena.allowRevive=true;
  arena.setPresence(0x3);
  arena.players[0].connected=true; arena.players[0].health=100; arena.players[0].x=0; arena.players[0].z=0;
  arena.players[1].present=true; arena.players[1].health=0; arena.players[1].x=0.5f; arena.players[1].z=0;
  auto in=idleInputs(); in[0].interact=true; in[0].x=0; in[0].z=0;
  for(int t=0;t<90;t++) { arena.clearEvents(); arena.step(in); }
  require(arena.reviveCompletions[0]==1,"real revive increments the counter");
  require(arena.players[1].health==50,"revived at half health");
  require(arena.cureCompletions[0]==0 && arena.guardBlocks[0]==0,"no spurious counters");
  Arena cure(false); cure.allowRevive=true;
  cure.setPresence(0x3);
  cure.players[0].connected=true; cure.players[0].health=100; cure.players[0].x=0; cure.players[0].z=0;
  cure.players[1].present=true; cure.players[1].health=80; cure.players[1].poisonDoses=2; cure.players[1].x=0.5f; cure.players[1].z=0;
  for(int t=0;t<90;t++) { cure.clearEvents(); cure.step(in); }
  require(cure.cureCompletions[0]==1,"real cure increments the counter");
  require(cure.players[1].poisonDoses==0,"cure clears doses");
  require(cure.reviveCompletions[0]==0,"cure is not a revive");
  Arena fight(true); fight.setPresence(1); fight.targetHealth=600; fight.phaseMaxHealth=600;
  fight.players[0].connected=true; fight.players[0].present=true;
  fight.players[0].x=0; fight.players[0].z=-2; fight.players[0].health=100;
  fight.build[0]=computePlayerBuild(atLevel(1),startingLoadout());
  fight.boss.state=BossState::Execute; fight.boss.attack=BossAttack::Cluck;
  fight.boss.timer=1; fight.boss.elapsed=0; fight.boss.hitMask=0; fight.boss.impact=true;
  auto guardIn=idleInputs(); guardIn[0].guard=true;
  fight.step(guardIn);
  require(fight.players[0].health<100,"cluck hit lands");
  require(fight.guardBlocks[0]==1,"guarded hit increments the counter");
  Arena open(true); open.setPresence(1); open.targetHealth=600; open.phaseMaxHealth=600;
  open.players[0].connected=true; open.players[0].present=true;
  open.players[0].x=0; open.players[0].z=-2; open.players[0].health=100;
  open.build[0]=computePlayerBuild(atLevel(1),startingLoadout());
  open.boss.state=BossState::Execute; open.boss.attack=BossAttack::Cluck;
  open.boss.timer=1; open.boss.elapsed=0; open.boss.hitMask=0; open.boss.impact=true;
  open.step(idleInputs());
  require(open.guardBlocks[0]==0,"unguarded hit increments nothing");
  RailConductorEncounter e{BossId::RailConductor,550,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  w.state=BossState::Execute; w.attack=RailAttack::DepartureWindow; w.timer=10; w.elapsed=59; w.hitMask=0; w.impact=false;
  w.laneX[0]=-3.f; w.laneX[1]=0; w.laneX[2]=3.f;
  p0.x=0; p0.z=3.5f;
  e.step(guardIn);
  require(e.arena.guardBlocks[0]==1,"regional guarded hit increments the encounter arena counter");
 }
 // 7. Observation wiring: deltas grant act credit, last-seen advances
 // without a campaign or bindings, regression re-syncs, regional
 // creation resets the baseline.
 {
  Session s; ProfileId a=0,b=0; govern(s,a,b);
  const CharacterProfile* pa=findProfile(s.profileStore.roster,a);
  s.arena.reviveCompletions[0]=1; s.arena.cureCompletions[0]=2; s.arena.guardBlocks[1]=3;
  s.observeParticipationCredit();
  require(pa->statistics.revives==1 && pa->statistics.supports==2,"opening revive/cure deltas grant");
  const CharacterProfile* pb=findProfile(s.profileStore.roster,b);
  require(pb->statistics.guards==3,"opening guard deltas grant");
  require((pa->progress.bossCredits)==0 && (pb->progress.bossCredits)==0,"acts set no boss bit");
  const std::size_t afterFirst=s.creditLog.ids.size();
  require(afterFirst==6,"six act events recorded");
  s.observeParticipationCredit();
  require(s.creditLog.ids.size()==afterFirst,"no new deltas means no new grants");
  s.arena.reviveCompletions[0]=3;
  s.observeParticipationCredit();
  require(pa->statistics.revives==3 && s.creditLog.ids.size()==afterFirst+2,"multi-delta grants one event per act");
  s.arena.reviveCompletions[0]=0;
  s.observeParticipationCredit();
  require(pa->statistics.revives==3 && s.creditLog.ids.size()==afterFirst+2,"counter regression re-syncs without granting");
  s.arena.reviveCompletions[0]=1;
  s.observeParticipationCredit();
  require(pa->statistics.revives==4,"credit resumes from the new baseline");
  Session stale; ProfileId c=0,d=0;
  ProfileStore store=twoProfileStore(c,d);
  stale.beginProfileRestore();
  require(stale.restoreProfiles(storeSave(store)),"roster restore for stale observation");
  stale.arena.reviveCompletions[0]=5;
  stale.observeParticipationCredit();
  require(stale.creditLog.ids.empty(),"ungoverned observation grants nothing");
  stale.beginCampaignRestore(); stale.assignFreshCampaignId(4242ull);
  require(stale.bindSlotProfile(0,c),"bind after stale observation");
  stale.observeParticipationCredit();
  const CharacterProfile* pc=findProfile(stale.profileStore.roster,c);
  require(pc->statistics.revives==0,"last-seen advanced ungoverned: no retroactive credit");
  stale.arena.reviveCompletions[0]=6;
  stale.observeParticipationCredit();
  require(pc->statistics.revives==1,"only post-bind deltas grant");
  Session nocamp; ProfileId e2=0,f2=0;
  ProfileStore store2=twoProfileStore(e2,f2);
  nocamp.beginProfileRestore();
  require(nocamp.restoreProfiles(storeSave(store2)),"roster restore without campaign");
  require(nocamp.bindSlotProfile(0,e2),"bind without campaign");
  nocamp.arena.guardBlocks[0]=4;
  nocamp.observeParticipationCredit();
  require(nocamp.creditLog.ids.empty(),"no campaign id means no act credit");
  nocamp.assignFreshCampaignId(777ull);
  nocamp.observeParticipationCredit();
  const CharacterProfile* pe=findProfile(nocamp.profileStore.roster,e2);
  require(pe->statistics.guards==0,"no retroactive credit after a late campaign id");
  Session regional; ProfileId g=0,h=0; govern(regional,g,h);
  regional.lastRegionalRevives[0]=9;
  require(regional.startRegionalFight(BossId::KettleWarden,0x3),"regional fight starts");
  require(regional.lastRegionalRevives[0]==0,"creation resets the regional baseline");
  regional.regional->arena().reviveCompletions[0]=2;
  regional.observeParticipationCredit();
  const CharacterProfile* pg=findProfile(regional.profileStore.roster,g);
  require(pg->statistics.revives==2,"regional arena deltas grant through the shared observer");
 }
 // 8. Campaign save/restore, fresh-id assignment, host mirror.
 {
  Session s;
  require(s.saveCampaignText().empty(),"no campaign means no record");
  s.assignFreshCampaignId(555ull);
  const std::uint64_t first=s.campaign.campaignId;
  require(first!=0,"fresh id assigned");
  s.assignFreshCampaignId(666ull);
  require(s.campaign.campaignId==first,"assign never overwrites");
  const std::string text=s.saveCampaignText();
  require(text.rfind("RTCAMPAIGN 1 ",0)==0,"campaign record magic");
  Session s2; ProfileId a=0,b=0;
  ProfileStore store=twoProfileStore(a,b);
  s2.beginProfileRestore();
  require(s2.restoreProfiles(storeSave(store)),"roster restore before campaign");
  s2.beginCampaignRestore();
  require(s2.restoreCampaign(text),"campaign round-trips");
  require(s2.campaign.campaignId==first,"campaign id survives");
  s2.beginCampaignRestore();
  require(s2.campaign.campaignId==0,"begin resets the campaign");
  CampaignSave withHost; withHost.campaignId=4242; withHost.hostId=a; withHost.migrationEventId=0;
  require(s2.restoreCampaign(saveCampaign(withHost)),"campaign with resolvable host restores");
  require(s2.campaign.hostId==a,"resolvable host preserved");
  CampaignSave staleHost; staleHost.campaignId=4343; staleHost.hostId=999; staleHost.migrationEventId=0;
  require(s2.restoreCampaign(saveCampaign(staleHost)),"campaign with stale host restores");
  require(s2.campaign.hostId==kInvalidProfileId,"unresolvable host dropped");
  Session s3;
  require(!s3.restoreCampaign("RTCAMPAIGN 1 999\n1 0 0\n"),"bad campaign hash rejected");
  require(s3.campaign.campaignId==0,"rejected campaign leaves the default");
  require(!s3.restoreCampaign("RTCAMPAIGN 2 0\n1 0 0\n"),"bad campaign version rejected");
  require(saveMigratedCampaignRecord(0).empty(),"zero migration event builds no record");
  const std::string migrated=saveMigratedCampaignRecord(31337);
  CampaignSave parsed;
  require(loadCampaign(migrated,parsed) && parsed.campaignId==31337 && parsed.migrationEventId==31337 && parsed.hostId==kInvalidProfileId,"migrated record carries the event id, undesignated host");
  Session s4; ProfileId x=0,y=0; govern(s4,x,y);
  require(s4.campaign.hostId==x,"first bind mirrors the host into the campaign");
  require(s4.setHostProfile(y),"name the second profile host");
  require(s4.campaign.hostId==y,"setHostProfile mirrors");
  s4.unbindSlotProfile(1);
  require(s4.campaign.hostId==x,"revalidation promotes the remaining binding");
  s4.unbindSlotProfile(0);
  require(s4.campaign.hostId==kInvalidProfileId,"no bindings means no host");
  require(!s4.setHostProfile(y),"cannot name an unbound host");
 }
 // 9. v2 adoption + mixed-version fail-closed (D13).
 {
  std::array<CharacterLevel,12> levels; std::array<PlayerLoadout,12> loadouts; std::array<TechniqueMastery,12> mastery;
  freshDefaults(levels,loadouts,mastery);
  levels[0].level=4; levels[0].xp=9; levels[3].level=2;
  mastery[0].xp[0]=5; mastery[3].xp[12]=7;
  const std::string v1L=v1LevelsText(levels),v1O=v1LoadoutsText(loadouts),v1M=v1MasteryText(mastery);
  Session s;
  s.beginLevelRestore(); s.beginLoadoutRestore(); s.beginMasteryRestore();
  require(s.restoreLevels(v1L) && s.restoreLoadouts(v1O) && s.restoreMastery(v1M),"all-v1 restores");
  require(s.levels[0].level==4 && s.levels[3].level==2,"v1 levels load");
  require(s.levels[4].level==1 && s.levels[11].level==1,"v1 slots 4-11 take fresh defaults");
  require(s.mastery[0].xp[0]==5 && s.mastery[4].xp[0]==0,"v1 mastery loads, slots 4-11 zero");
  require(s.saveLevelsText().rfind("RTLEVEL 2 ",0)==0,"first ungoverned save adopts v2");
  require(s.saveLoadoutsText().rfind("RTLOADOUT 2 ",0)==0,"loadouts adopt v2");
  require(s.saveMasteryText().rfind("RTMASTERY 2",0)==0,"mastery adopts v2");
  Session mixed;
  mixed.beginLevelRestore(); mixed.beginLoadoutRestore(); mixed.beginMasteryRestore();
  require(mixed.restoreLevels(v1L),"mixed: v1 levels restore");
  require(!mixed.restoreLoadouts(saveLoadouts(loadouts)),"mixed: v2 loadouts rejected after v1 levels");
  require(mixed.saveLevelsText().empty() && mixed.saveLoadoutsText().empty() && mixed.saveMasteryText().empty(),"mixed: writes suppressed");
  mixed.beginProfileRestore();
  require(mixed.saveLevelsText().empty(),"mismatch latch survives a profile restore");
  mixed.beginLevelRestore(); mixed.beginLoadoutRestore(); mixed.beginMasteryRestore();
  require(mixed.restoreLevels(v1L) && mixed.restoreLoadouts(v1O) && mixed.restoreMastery(v1M),"re-restore after a fresh sequence");
  require(!mixed.saveLevelsText().empty(),"writes re-enabled after a clean sequence");
  Session mixed2;
  mixed2.beginLevelRestore(); mixed2.beginLoadoutRestore(); mixed2.beginMasteryRestore();
  require(mixed2.restoreLevels(saveLevels(levels)),"mixed2: v2 levels restore");
  require(!mixed2.restoreLoadouts(v1O),"mixed2: v1 loadouts rejected after v2 levels");
  require(mixed2.saveLevelsText().empty(),"mixed2: writes suppressed");
  Session corrupt;
  corrupt.beginLevelRestore(); corrupt.beginLoadoutRestore(); corrupt.beginMasteryRestore();
  require(!corrupt.restoreLevels("RTLEVEL 2 999\ngarbage"),"corrupt levels rejected");
  require(corrupt.restoreLevels(v1L),"version tracking untouched by a corrupt record");
  require(corrupt.restoreLoadouts(v1O) && corrupt.restoreMastery(v1M),"v1 sequence after a corrupt attempt");
  require(Session::legacyRecordVersion("RTLEVEL 2 123\nx", "RTLEVEL")==2,"version reader levels");
  require(Session::legacyRecordVersion("RTMASTERY 1\nx","RTMASTERY")==1,"version reader mastery");
  require(Session::legacyRecordVersion("RTLEVEL X\n","RTLEVEL")==0,"version reader garbage");
  require(Session::legacyRecordVersion("","RTLEVEL")==0,"version reader empty");
  require(Session::legacyRecordVersion("RTLEVEL 2 1\n","RTLOADOUT")==0,"version reader wrong magic");
 }
 // 10. Migration never modifies an existing profile (H12).
 {
  std::array<CharacterLevel,12> levels; std::array<PlayerLoadout,12> loadouts; std::array<TechniqueMastery,12> mastery;
  freshDefaults(levels,loadouts,mastery);
  levels[0].level=6; levels[0].xp=20;
  grantBowl(loadouts[0],"reinforced_street");
  mastery[0].xp[3]=8;
  MigrationProposal proposal;
  require(proposeMigration(saveLevels(levels),saveLoadouts(loadouts),saveMastery(mastery),proposal),"proposal builds");
  CharacterRoster roster; ProfileId id=0;
  require(createProfile(roster,2,"Keeper",id),"pre-existing profile");
  CharacterProfile* keeper=findProfile(roster,id);
  keeper->level.level=9; keeper->level.xp=40; keeper->statistics.supports=5; keeper->progress.bossCredits=0x1f;
  grantIngredient(keeper->loadout,"emperor_chashu");
  const CharacterProfile before=*keeper;
  std::array<SlotConfirmation,12> confirmations{};
  confirmations[0].confirmed=true;
  MigrationCommit commit;
  require(confirmMigration(proposal,confirmations,roster,commit)==ConfirmResult::Ok,"migration confirms");
  const CharacterProfile* after=findProfile(commit.candidateRoster,id);
  require(after!=nullptr && sameProfile(*after,before),"pre-existing profile byte-identical after migration");
  require(commit.candidateRoster.profiles.size()==2,"migration adds exactly one new profile");
  require(commit.assignedIds[0]!=id,"confirmed slot gets a fresh id");
 }
 // 11. Adversarial sequence: deterministic interleaving of binds,
 // restores, victories, and saves. Invariants: suppression latches
 // exactly when a bind or a mismatch happened since the last
 // beginLevelRestore; credit ids stay unique; the roster stays
 // valid; counters never decrease except across a restore.
 {
  std::uint64_t rngState=0x12345678ull;
  auto nextRand=[&]() { rngState=rngState*6364136223846793005ull+1442695040888963407ull; return static_cast<unsigned>(rngState>>33); };
  std::array<CharacterLevel,12> levels; std::array<PlayerLoadout,12> loadouts; std::array<TechniqueMastery,12> mastery;
  freshDefaults(levels,loadouts,mastery);
  levels[0].level=3;
  const std::string goodLevels=saveLevels(levels),goodLoadouts=saveLoadouts(loadouts),goodMastery=saveMastery(mastery);
  const std::string v1L=v1LevelsText(levels);
  ProfileId a=0,b=0; ProfileStore store=twoProfileStore(a,b);
  const std::string rosterText=storeSave(store);
  Session s;
  bool expectSuppressed=false;
  int lastRevives=0,lastSupports=0,lastGuards=0;
  for(int step=0;step<2000;step++) {
   const unsigned op=nextRand()%10;
   if(op==0) { s.beginLevelRestore(); s.beginLoadoutRestore(); s.beginMasteryRestore(); expectSuppressed=false; }
   else if(op==1) { if(s.restoreLevels(nextRand()%3==0?v1L:goodLevels)) { /* adopted */ } else expectSuppressed=true; }
   else if(op==2) { if(!s.restoreLoadouts(goodLoadouts)) expectSuppressed=true; if(!s.restoreMastery(goodMastery)) expectSuppressed=true; }
   else if(op==3) { s.beginProfileRestore(); require(s.restoreProfiles(rosterText),"roster restore in sequence"); }
   else if(op==4) { if(s.bindSlotProfile(static_cast<int>(nextRand()%12),nextRand()%2==0?a:b)) expectSuppressed=true; }
   else if(op==5) { s.unbindSlotProfile(static_cast<int>(nextRand()%12)); }
   else if(op==6) { s.beginCampaignRestore(); s.assignFreshCampaignId(1000+static_cast<std::uint64_t>(step)); }
   else if(op==7) { s.recordRegionalVictory(BossId::KettleWarden,0x3); }
   else if(op==8) { s.arena.reviveCompletions[0]++; s.arena.guardBlocks[1]++; s.observeParticipationCredit(); }
   else { s.restoreLevels("corrupt"); s.restoreProfiles("corrupt"); s.restoreCreditLog("corrupt"); }
   if(s.profileGoverned()) expectSuppressed=true;
   require(s.saveLevelsText().empty()==expectSuppressed,"suppression latch matches the sequence");
   require(s.saveLoadoutsText().empty()==expectSuppressed,"loadout suppression latch matches");
   require(s.saveMasteryText().empty()==expectSuppressed,"mastery suppression latch matches");
   require(validRoster(s.profileStore.roster),"roster stays valid");
   const CharacterProfile* pa=findProfile(s.profileStore.roster,a);
   if(pa!=nullptr) {
    if(op!=3) {
     require(pa->statistics.revives>=lastRevives && pa->statistics.supports>=lastSupports && pa->statistics.guards>=lastGuards,"counters monotonic within an epoch");
    }
    lastRevives=pa->statistics.revives; lastSupports=pa->statistics.supports; lastGuards=pa->statistics.guards;
   }
  }
  require(s.creditLog.ids.size()<=kMaxCreditLogIds,"log stays bounded under adversarial load");
  for(std::size_t i=0;i<s.creditLog.ids.size();i++) for(std::size_t j=i+1;j<s.creditLog.ids.size();j++) require(s.creditLog.ids[i]!=s.creditLog.ids[j],"credit ids unique after the sequence");
 }
 std::cout<<"save_progression checks="<<checks<<" PASS\n";
 return 0;
}
