// Pigs depth pass 3 (dual PR train 2026-12-10): spawn, callouts,
// rewards, party scaling, corrupt state for the three optional pigs
// (Chashu Emperor, Tonkotsu Titan, Truffle Tyrant).
// Gaps: the Emperor Chashu unlock line was keyed on loadout slot 0
// alone, so a participant in any other slot newly unlocking it heard
// nothing when slot 0 already owned it, and the grant itself went to
// all 12 loadouts including absent slots although the design grants
// present participants. A sparring re-win re-claimed "the gate it
// guarded stands open" long after the gate opened. Corrupt boss ids
// read/wrote past the boss table in the victory/start paths and the
// banner rendered " is beaten."; a presence-0 start created a fight
// with no human in it.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what){checks++;if(!ok){std::cout<<"FAIL: "<<what<<"\n";std::exit(1);}}
using namespace ramen;
static bool has(const std::string& s,const std::string& sub){return s.find(sub)!=std::string::npos;}
int main(){
 const BossId pigs[3]={BossId::ChashuEmperor,BossId::TonkotsuTitan,BossId::TruffleTyrant};
 const int base[3]={550,600,650};
 // Party scaling: solo base, +350 per extra player, clamped 1..12.
 for(int p=0;p<3;p++){
  require(scalingHealthFor(encounterScaling(pigs[p]),1)==base[p],"pig solo HP is the table base");
  require(scalingHealthFor(encounterScaling(pigs[p]),2)==base[p]+175,"pig duo HP adds one half-step");
  require(scalingHealthFor(encounterScaling(pigs[p]),4)==base[p]+525,"pig quad HP adds three half-steps");
  require(scalingHealthFor(encounterScaling(pigs[p]),12)==base[p]+525,"pig 12P HP matches a party of four");
  require(scalingHealthFor(encounterScaling(pigs[p]),0)==base[p],"pig HP clamps party size at 1");
  require(scalingHealthFor(encounterScaling(pigs[p]),99)==base[p]+525,"pig HP clamps party size at the four-player bar");
  require(bossVictoryXp(pigs[p])==600,"pig victory XP is 600");
 }
 // Callouts: 3 attacks per pig named; corrupt ordinals empty.
 for(int p=0;p<3;p++){
  for(int o=0;o<3;o++) require(has(telegraphCallout(pigs[p],o),"[!] "),"pig telegraph callout names the attack");
  require(telegraphCallout(pigs[p],-1).empty(),"pig callout empty below range");
  require(telegraphCallout(pigs[p],3).empty(),"pig callout empty above range");
  require(telegraphCallout(pigs[p],99).empty(),"pig callout empty far above range");
 }
 // Emperor Chashu reward: participant-derived unlock line and grant.
 {
  Session s; const int idx=ingredientIndex("emperor_chashu");
  grantIngredient(s.loadouts[0],"emperor_chashu"); // slot 0 already owns it
  s.regionalParticipantMask=(1u<<1);
  s.recordRegionalVictory(BossId::ChashuEmperor,(1u<<1));
  require(has(s.lastVictoryXpText,"Unlocked: Emperor Chashu"),"participant newly unlocking Emperor Chashu hears the unlock line");
  require((s.loadouts[1].ownedIngredients&(1u<<idx))!=0,"participant loadout gains Emperor Chashu");
  require((s.loadouts[5].ownedIngredients&(1u<<idx))==0,"absent slot does not gain Emperor Chashu");
 }
 {
  Session s; const int idx=ingredientIndex("emperor_chashu");
  s.regionalParticipantMask=(1u<<2)|(1u<<3); // participant who left before the win
  s.recordRegionalVictory(BossId::ChashuEmperor,(1u<<2));
  require(has(s.lastVictoryXpText,"Unlocked: Emperor Chashu"),"first Chashu win states the unlock");
  require((s.loadouts[3].ownedIngredients&(1u<<idx))!=0,"leaver participant banks Emperor Chashu");
  require((s.loadouts[0].ownedIngredients&(1u<<idx))==0,"non-participant slot 0 does not gain Emperor Chashu");
 }
 // Sparring re-win does not re-claim the gate opening.
 for(int p=0;p<3;p++){
  Session s;
  s.recordRegionalVictory(pigs[p],1u);
  // RT-13 grid: the Truffle Tyrant guards no gate, so only the gate pigs claim one.
  require(pigs[p]==BossId::TruffleTyrant || has(s.victoryBannerText(pigs[p],false,false),"gate it guarded stands open"),"first pig win names the opened gate");
  s.recordRegionalVictory(pigs[p],1u);
  const std::string banner=s.victoryBannerText(pigs[p],false,false);
  require(!has(banner,"stands open"),"sparring re-win does not re-claim the gate opening");
  require(has(banner,"is beaten."),"sparring re-win still names the beaten pig");
  require(!has(banner,"Seals"),"pig win never claims a seal");
 }
 // Corrupt state fails closed.
 {
  Session s;
  require(s.victoryBannerText(BossId::Count,false,false).empty(),"corrupt boss banner renders nothing");
  require(s.victoryBannerText(static_cast<BossId>(99),false,false).empty(),"far-corrupt boss banner renders nothing");
  require(!s.startRegionalFight(BossId::Count,1u),"corrupt boss fight does not start");
  require(!s.startRegionalFight(static_cast<BossId>(99),1u),"far-corrupt boss fight does not start");
  require(!s.regional.has_value(),"corrupt start leaves no fight");
  require(!s.startOpenWorldRematch(static_cast<BossId>(99),1u),"corrupt rematch does not start");
  int victories=0; for(const auto& r:s.bossProgress.bosses) victories+=r.victoryCount;
  s.recordRegionalVictory(BossId::Count,1u);
  int after=0; for(const auto& r:s.bossProgress.bosses) after+=r.victoryCount;
  require(after==victories,"corrupt victory record mutates nothing");
 }
 // No human, no fight: presence-0 starts refuse and discover nothing.
 for(int p=0;p<3;p++){
  Session s;
  require(!s.startRegionalFight(pigs[p],0u),"presence-0 pig fight does not start");
  require(!s.regional.has_value(),"presence-0 start leaves no fight");
  require(!s.bossProgress.bosses[static_cast<std::size_t>(pigs[p])].discovered,"presence-0 start discovers nothing");
  Session t;
  t.bossProgress.bosses[static_cast<std::size_t>(pigs[p])].defeated=true;
  require(!t.startOpenWorldRematch(pigs[p],0u),"presence-0 pig rematch does not start");
 }
 std::cout<<"pigs_depth3 "<<checks<<" checks pass\n";
}
