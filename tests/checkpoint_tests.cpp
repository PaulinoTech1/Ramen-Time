#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
void require(bool v) { if(!v) { std::cerr<<"checkpoint assertion failed\n"; std::exit(1); } }
int main() {
 ramen::Arena a(true); a.finalPhase=2; a.setPresence(15);
 std::array<ramen::Input,12> inputs{}; for(auto& i:inputs) { i.connected=true; i.fire=true; }
 for(int t=0;t<80;t++) a.step(inputs);
 a.players[2].health=0; a.players[0].inventory=7; a.boss.enterPhoenix(); a.targetHealth=432;
 a.boss.orbActive=true; a.boss.orbX=1.25f; a.boss.orbLife=45;
 a.players[1].charging=true; a.players[1].chargeTicks=33;
 const auto text=ramen::saveArenaState(a); ramen::Arena b;
 require(ramen::loadArenaState(text,b)); require(ramen::saveArenaState(b)==text);
 require(b.players[2].health==0 && b.targetHealth==432 && b.boss.phase==2 && b.boss.orbActive);
 // Resume the complete simulation (including RNG, eggs, timers) deterministically.
 for(int t=0;t<600;t++) { a.step(inputs); b.step(inputs); require(ramen::saveArenaState(a)==ramen::saveArenaState(b)); }
 // Schema 2 also preserves concurrently added Phase III poison/ordinary state.
 ramen::Arena phase3(true); phase3.finalPhase=3; phase3.boss.enterPoltriumph();
 phase3.players[0].poisonDoses=2; phase3.players[0].poisonTicks=17;
 phase3.boss.selfStunned=true; phase3.poltriumphDefeated=true; phase3.defeatTick=123;
 phase3.boss.ordinary=true; phase3.boss.attack=ramen::BossAttack::Charge;
 auto phase3Text=ramen::saveArenaState(phase3); ramen::Arena recovered;
 require(ramen::loadArenaState(phase3Text,recovered)); require(ramen::saveArenaState(recovered)==phase3Text);
 require(recovered.players[0].poisonDoses==2 && recovered.players[0].poisonTicks==17 && recovered.boss.selfStunned && recovered.boss.ordinary && recovered.defeatTick==123);
 // Schema 1 checkpoints still load with new status fields defaulted.
 ramen::Arena legacy(true); ramen::StateWriter oldWriter; oldWriter.version=1; ramen::fields(oldWriter,legacy);
 const auto oldPayload=oldWriter.stream.str();
 require(ramen::loadArenaState("RTARENA 1 "+std::to_string(ramen::stateHash(oldPayload))+"\n"+oldPayload,recovered));
 require(recovered.players[0].poisonDoses==0 && !recovered.boss.ordinary && recovered.finalPhase==1);
 const auto before=ramen::saveArenaState(b);
 std::string corrupt=text; corrupt.back()='x'; require(!ramen::loadArenaState(corrupt,b));
 require(!ramen::loadArenaState(text.substr(0,text.size()/2),b));
 require(!ramen::loadArenaState("RTARENA 99 0\n",b));
 require(!ramen::loadArenaState(std::string(70000,'x'),b));
 a.players[0].inventory=2147483647; require(!ramen::loadArenaState(ramen::saveArenaState(a),b));
 require(ramen::saveArenaState(b)==before);
 // New attacks (Boss 2026-11-12): Triple Volley volleys and the Ember
 // Ring attack value load under RTARENA 5 with no version bump; the
 // attack bound is 21 (TripleVolley) and 22 is rejected. First-fight
 // attacks (Boss 2026-11-19) append 22-27, so the bound is 27
 // (VenomFrenzy) and 28 is rejected.
 ramen::Arena volleyFight(true); volleyFight.finalPhase=3; volleyFight.setPresence(1);
 volleyFight.boss.phase=1; volleyFight.boss.state=ramen::BossState::Execute; volleyFight.boss.attack=ramen::BossAttack::TripleVolley;
 volleyFight.boss.volley[0]={0,0,0,0,0.1f,0.3f,30,true};
 require(ramen::loadArenaState(ramen::saveArenaState(volleyFight),b));
 require(b.boss.attack==ramen::BossAttack::TripleVolley && b.boss.volley[0].active && b.boss.volley[0].life==30);
 volleyFight.boss.attack=ramen::BossAttack::Cluck;
 require(!ramen::loadArenaState(ramen::saveArenaState(volleyFight),b));
 ramen::Arena ringFight(true); ringFight.finalPhase=3; ringFight.setPresence(1);
 ringFight.boss.phase=2; ringFight.boss.state=ramen::BossState::Execute; ringFight.boss.attack=ramen::BossAttack::EmberRing;
 require(ramen::loadArenaState(ramen::saveArenaState(ringFight),b));
 require(b.boss.attack==ramen::BossAttack::EmberRing);
 // 28 WingSweep and 29 ArenaCluck were appended for the hardened opening fight (Boss 2026-12-08): they load; 30 is still out of range.
 for(int v:{28,29}) { ramen::Arena appended(true); appended.boss.attack=static_cast<ramen::BossAttack>(v); require(ramen::loadArenaState(ramen::saveArenaState(appended),b) && static_cast<int>(b.boss.attack)==v); }
 ramen::Arena beyond(true); beyond.boss.attack=static_cast<ramen::BossAttack>(30);
 require(!ramen::loadArenaState(ramen::saveArenaState(beyond),b));
 // The same cancellation used by JNI drops physical holds without changing encounter progress.
 for(int i=0;i<4;i++) { b.cancelActions(i); b.players[i].connected=false; }
 b.clearEvents(); require(!b.players[1].charging && b.targetHealth>=0);
 std::cout<<"Checkpoint: exact roundtrip, 600-tick deterministic continuation, Phase II/orb/downed state, Phase III poison/ordinary/self-stun/defeat state, schema-1 migration, corruption/truncation/version/size/range rejection, transactional failure and stale-hold cancellation PASS\n";
}