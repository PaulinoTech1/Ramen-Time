#include "gameplay/jni_contract.h"
#include "gameplay/session.h"
#include "gameplay/character_profiles.h"
#include "gameplay/npc_memory.h"
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"jni_contract assertion failed: "<<why<<'\n'; std::exit(1); } }
}
int main() {
 // The contract itself: 12 players, stride 11 in, stride 10 out,
 // 19 globals after the per-player block.
 require(kMaxPlayers==12,"kMaxPlayers is 12");
 require(kPresenceMask==4095u,"presence mask is 12 bits");
 require(kFrameInputStride==13,"input stride is 13 floats (lockToggle, aimHold appended)");
 require(kFrameSnapshotStride==10,"snapshot stride is 10 floats");
 require(kFrameSnapshotGlobals==19,"snapshot carries 19 globals");
 require(kFrameInputSize==156,"input packet is 156 floats");
 require(kFrameSnapshotSize==139,"snapshot packet is 139 floats");
 require(kFrameSnapshotGlobalsBase==120,"globals base is 120");
 require(kFrameMaxSteps==6,"step clamp is 0-6");
 // The guard predicate: the native guard returns silently on
 // mismatch, so the predicate must reject every stale size. The
 // pre-expansion sizes (44/59) are the trap this test exists for.
 require(validFramePacket(156,139),"current sizes pass");
 require(!validFramePacket(132,139),"the pre-lock-on 132-float input fails");
 require(!validFramePacket(44,59),"pre-expansion sizes fail");
 require(!validFramePacket(44,139),"stale input fails");
 require(!validFramePacket(156,59),"stale snapshot fails");
 require(!validFramePacket(0,0),"empty packets fail");
 require(!validFramePacket(155,139),"one float short fails");
 require(!validFramePacket(157,139),"one float over fails");
 require(!validFramePacket(156,138),"one snapshot float short fails");
 require(!validFramePacket(156,140),"one snapshot float over fails");
 require(!validFramePacket(-1,139),"negative input fails");
 // Mask width: bit 11 is the last player bit; bit 12 is never a player.
 require((kPresenceMask&(1u<<11))!=0,"bit 11 is a player bit");
 require((kPresenceMask&(1u<<12))==0,"bit 12 is not a player bit");
 unsigned bits=0; for(int i=0;i<32;i++) if(kPresenceMask&(1u<<i)) ++bits;
 require(bits==12,"mask has exactly 12 bits");
 // Snapshot layout arithmetic: player 11 spans [110,119], globals [120,138].
 require(11*kFrameSnapshotStride==110,"player 11 starts at 110");
 require(11*kFrameSnapshotStride+9==119,"player 11 ends at 119");
 require(kFrameSnapshotGlobalsBase+0==120,"boss HP at 120");
 require(kFrameSnapshotGlobalsBase+2==122,"boss state at 122");
 require(kFrameSnapshotGlobalsBase+4==124,"phase at 124");
 require(kFrameSnapshotGlobalsBase+5==125,"result at 125");
 require(kFrameSnapshotGlobalsBase+6==126,"opening stage at 126");
 require(kFrameSnapshotGlobalsBase+10==130,"counter open at 130");
 require(kFrameSnapshotGlobalsBase+11==131,"first diner fullness at 131");
 require(kFrameSnapshotGlobalsBase+18==138,"last global at 138");
 // Gameplay size tripwires: every per-player array the sim indexes by
 // slot must be 12 wide, or the contract test fails the gate.
 {
  Arena a(true);
  require(a.players.size()==12,"arena players are 12");
  require(a.soy.size()==12,"arena soy is 12");
  require(a.build.size()==12,"arena builds are 12");
  require(a.masteryXp.size()==12,"arena mastery xp is 12");
  require(a.masteryCooldown.size()==12,"arena mastery cooldown is 12");
  require(sizeof(a.hazardCooldown)/sizeof(a.hazardCooldown[0])==12,"arena hazard cooldown is 12");
 }
 {
  DistrictWorld w;
  require(w.walkers.size()==12,"world walkers are 12");
  require(w.scooters.size()==12,"world scooters are 12");
  require(w.scooterHeld.size()==12,"world scooter held is 12");
  require(w.confirmHeld.size()==12,"world confirm held is 12");
 }
 {
  Session s;
  require(s.levels.size()==12,"session levels are 12");
  require(s.loadouts.size()==12,"session loadouts are 12");
  require(s.mastery.size()==12,"session mastery is 12");
  require(s.antidoteHeld.size()==12,"session antidote held is 12");
 }
 {
  QteSequence q;
  require(q.results.size()==12,"qte results are 12");
  require(q.prev.size()==12,"qte prev inputs are 12");
  require(q.holdArmed.size()==12,"qte hold armed is 12");
  require(q.holdTicksHeld.size()==12,"qte hold ticks are 12");
  require(q.mashCounts.size()==12,"qte mash counts are 12");
  require(q.everFailed.size()==12,"qte ever failed is 12");
  require(q.everDisconnected.size()==12,"qte ever disconnected is 12");
  require(q.promptTargets.size()==12,"qte prompt targets are 12");
  require(q.prompts.size()==5,"qte prompts stay 5 (Susano stages)");
 }
 {
  GoldenChicken b;
  require(sizeof(b.timesTargeted)/sizeof(b.timesTargeted[0])==12,"golden times targeted is 12");
  require(sizeof(b.closeTicks)/sizeof(b.closeTicks[0])==12,"golden close ticks is 12");
  require(sizeof(b.dodgedLast)/sizeof(b.dodgedLast[0])==12,"golden dodged last is 12");
  require(sizeof(b.mark2X)/sizeof(b.mark2X[0])==12,"golden mark2X is 12");
  require(sizeof(b.mark2Z)/sizeof(b.mark2Z[0])==12,"golden mark2Z is 12");
  require(sizeof(b.orbitAngle)/sizeof(b.orbitAngle[0])==4,"golden orbiters stay 4");
  require(sizeof(b.hazardX)/sizeof(b.hazardX[0])==4,"golden hazards stay 4");
  require(sizeof(b.fireballs)/sizeof(b.fireballs[0])==3,"golden fireballs stay 3");
 }
 {
  CampaignProgress p;
  require(p.owned.size()==12,"progress owned is 12");
  require(p.equipped.size()==12,"progress equipped is 12");
  require(p.cursor.size()==12,"progress cursor is 12");
  require(p.notice.size()==12,"progress notice is 12");
  require(p.confirmHeld.size()==12,"progress confirm held is 12");
  require(p.navHeld.size()==12,"progress nav held is 12");
 }
 {
  Restaurant r;
  require(r.diners.size()==12,"restaurant diners are 12");
  require(r.confirmHeld.size()==12,"restaurant confirm held is 12");
  require(r.navHeld.size()==12,"restaurant nav held is 12");
  require(r.dodgeHeld.size()==12,"restaurant dodge held is 12");
 }
 {
  MarketCat c;
  require(c.relationships.size()==12,"cat relationships are 12");
  require(c.cursor.size()==12,"cat cursor is 12");
  require(c.result.size()==12,"cat result is 12");
  require(c.confirmHeld.size()==12,"cat confirm held is 12");
  require(c.navHeld.size()==12,"cat nav held is 12");
 }
 // Identities: 12 fixed people, mirroring the profile templates exactly.
 require(kPlayerIdentities.size()==12,"player identities are 12");
 require(validPlayerIdentities(),"player identities are valid");
 for(int i=0;i<12;i++) {
  const auto& id=kPlayerIdentities[static_cast<std::size_t>(i)];
  const auto& t=kCharacterTemplates[static_cast<std::size_t>(i)];
  require(std::string(id.name)==t.name,"identity name matches template");
  require(id.r==t.r && id.g==t.g && id.b==t.b,"identity color matches template");
  require(std::string(id.blurb)==t.blurb,"identity blurb matches template");
 }
 require(std::string(playerName(11))=="Reed","slot 11 is Reed");
 require(playerName(12)[0]=='\0',"slot 12 has no name");
 require(playerLabel(11)=="P12 (Reed)","slot 11 label is P12 (Reed)");
 require(playerLabel(12).empty(),"slot 12 has no label");
 // NPC memory masks are 12-bit: player 11 sets a bit, 4096 is rejected.
 {
  NpcMemoryRecord rec{};
  require(sizeof(rec.introducedMask)==2,"introduced mask is 16-bit");
  require(sizeof(rec.helpedMask)==2,"helped mask is 16-bit");
  NpcMemoryStore store;
  require(recordFact(store,MemorySubject::Mara,NpcFact::Introduced,NpcKnowledgeSource::Direct,11,1),"player 11 can introduce");
  require(introducedTo(store,MemorySubject::Mara,11),"player 11 introduction sticks");
  require(!introducedTo(store,MemorySubject::Mara,10),"player 10 is not introduced by player 11");
  require(!recordFact(store,MemorySubject::Mara,NpcFact::Introduced,NpcKnowledgeSource::Direct,12,1),"player 12 is rejected");
  NpcMemoryRecord wide{};
  wide.introducedMask=4096;
  require(!validNpcMemoryRecord(wide),"mask 4096 is invalid");
  wide.introducedMask=4095;
  require(validNpcMemoryRecord(wide),"mask 4095 is valid");
 }
 // QTE target bound: 11 is a legal target, 12 is not.
 {
  QteSequence q;
  QtePrompt ok{}; ok.action=QteAction::Dodge; ok.targetPlayer=11;
  require(q.begin(&ok,1),"target player 11 begins");
  QteSequence q2;
  QtePrompt bad{}; bad.action=QteAction::Dodge; bad.targetPlayer=12;
  require(!q2.begin(&bad,1),"target player 12 is rejected");
  QteSequence q3;
  q3.setRescuePlayer(11);
  require(q3.rescuePlayer==11,"rescue player 11 sticks");
  q3.setRescuePlayer(12);
  require(q3.rescuePlayer==-1,"rescue player 12 clears");
 }
 // Phase J re-verification (2026-11-13): the packet sizes are not just
 // literals, they are DERIVED from the player count and strides, so a
 // future kMaxPlayers change that forgets a size fails here, not
 // silently at the JNI guard. The 156/139 values stay frozen (input grew 132->156 for R3 lock-on and L2 aim, 2026-11-16).
 require(kFrameInputSize==kMaxPlayers*kFrameInputStride,"156 = 12 players x 13-float stride");
 require(kFrameSnapshotSize==kMaxPlayers*kFrameSnapshotStride+kFrameSnapshotGlobals,"139 = 12 players x 10 floats + 19 globals");
 require(kFrameSnapshotGlobalsBase==kMaxPlayers*kFrameSnapshotStride,"globals base 120 = 12 players x 10 floats");
 require(kPresenceMask==(1u<<kMaxPlayers)-1u,"presence mask derives from the player count");
 require(kFrameSnapshotGlobalsBase+kFrameSnapshotGlobals==kFrameSnapshotSize,"globals end exactly at the packet end");
 // Tripwires for per-slot arrays added since Phase D (Phases E/H):
 // participation observation, slot bindings, and the active set.
 {
  Arena a(true);
  require(a.reviveCompletions.size()==12,"arena revive completions are 12");
  require(a.cureCompletions.size()==12,"arena cure completions are 12");
  require(a.guardBlocks.size()==12,"arena guard blocks are 12");
 }
 {
  Session s;
  require(s.lastOpeningRevives.size()==12,"session opening revive observations are 12");
  require(s.lastOpeningCures.size()==12,"session opening cure observations are 12");
  require(s.lastOpeningGuards.size()==12,"session opening guard observations are 12");
  require(s.lastRegionalRevives.size()==12,"session regional revive observations are 12");
  require(s.lastRegionalCures.size()==12,"session regional cure observations are 12");
  require(s.lastRegionalGuards.size()==12,"session regional guard observations are 12");
  require(s.slotBindings.slot.size()==12,"session slot bindings are 12");
 }
 require(kMaxSlotBindings==12,"slot binding cap is 12");
 require(kMaxSlotBindings==kMaxPlayers,"slot binding cap tracks the player count");
 {
  SlotBindings b;
  require(b.slot.size()==12,"slot bindings array is 12");
 }
 require(kMaxActiveProfiles==12,"active profile cap is 12");
 {
  ActiveProfiles active;
  require(active.ids.size()==12,"active profile ids are 12");
  require(active.guest.size()==12,"active profile guest flags are 12");
 }
 require(kCharacterTemplates.size()==12,"character templates are 12");
 // Video cutscenes (2026-11-16): the 156/139/13 frame contract is
 // UNCHANGED by the video phase. The video signal is three additive
 // JNI functions (videoRequest/videoEnded/setVideoArmed in native.cpp
 // + GameActivity.java), verified by the Android build and the device
 // smoke test; there is no host-visible JNI symbol table to assert
 // here, and NO snapshot slot was added or repurposed for video.
 // The video state lives outside the packet entirely: two transient
 // Session fields, defaulting to unarmed with nothing pending.
 require(kFrameInputSize==156 && kFrameSnapshotSize==139 && kFrameInputStride==13,"video era: the 156/139/13 frame contract is unchanged");
 require(kFrameSnapshotGlobals==19 && kFrameSnapshotGlobalsBase==120,"video era: no snapshot slot was added for video");
 require(kFrameSnapshotSize==kMaxPlayers*kFrameSnapshotStride+kFrameSnapshotGlobals,"video era: the snapshot size still derives from players x stride + globals");
 {
  Session s;
  require(!s.videoArmed,"video era: videoArmed defaults false");
  require(s.videoPending==0,"video era: videoPending defaults 0");
  s.videoArmed=true; s.videoPending=1;
  require(kFrameInputSize==156 && kFrameSnapshotSize==139,"video era: arming a video changes no contract constant");
  require(s.videoPending==1,"video era: the pending id is a plain Session field, not packet state");
 }
 std::cout<<"jni_contract checks="<<checks<<"\n";
 return 0;
}
