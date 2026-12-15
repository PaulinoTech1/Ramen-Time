// Dynamic Combat Evolution Stage B (Boss decision D4): pickup-feedback
// repair on existing contracts. This suite pins the pickup semantics
// the feedback reads: the delta equals the actual inventory delta
// (including cap clipping), the completion bit fires exactly once per
// pickup, ammunition never goes negative, a full player gets no
// pickup, the refill gate is respected, pickup state is per-player,
// and disconnect freezes rather than corrupts pickup state. There is
// no reload state machine, and nothing here invents one. The audio
// throttles cannot run on the JVM; the cue DECISIONS are pinned by
// PickupFeedbackPolicyChecks, the live-fight token by
// FightHudPolicyChecks and fight_hud_tests.cpp.
#include "gameplay/arena.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
static int checks=0;
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"pickup_feedback: "<<what<<"\n"; std::exit(1); } }
int main() {
 std::array<ramen::Input,12> in{}; in[0].connected=true; in[0].collect=true;
 std::array<ramen::Input,12> idle{}; idle[0].connected=true;
 std::array<ramen::Input,12> fire{}; fire[0].connected=true; fire[0].fire=true;
 // Combat grant: batch +5 (RT-10), completion bit, delta, freshness, gate.
 ramen::Arena a{true}; a.setPresence(1); a.players[0].inventory=0;
 a.clearEvents(); a.step(in);
 require(a.players[0].inventory==5,"combat pickup grants +5 (RT-10)");
 require((a.players[0].events&1)!=0,"combat pickup sets the completion bit");
 require(a.players[0].lastPickupDelta==5,"delta equals the actual grant");
 require(a.freshPickupDelta(0)==5,"fresh delta reads 5 within the window");
 require(a.players[0].refillTicks==15,"combat pickup arms the 15-tick refill gate");
 require(a.freshPickupDelta(1)==0,"a player who never picked up reads 0");
 require(a.freshPickupDelta(-1)==0 && a.freshPickupDelta(12)==0,"out-of-range slots read 0");
 // Cap clipping: the delta is the actual grant, not the batch.
 ramen::Arena b{true}; b.setPresence(1); b.players[0].inventory=21;
 b.clearEvents(); b.step(in);
 require(b.players[0].inventory==24,"combat pickup clips at the 24 cap");
 require(b.players[0].lastPickupDelta==3,"clipped delta is the actual 3, not the batch 5");
 require(b.freshPickupDelta(0)==3,"fresh delta reads the clipped 3");
 // Full: no pickup, no bit, no gate, delta untouched.
 ramen::Arena c{true}; c.setPresence(1); c.players[0].inventory=24;
 c.clearEvents(); c.step(in);
 require(c.players[0].inventory==24,"a full player gains nothing");
 require((c.players[0].events&1)==0,"a full player sets no completion bit");
 require(c.players[0].lastPickupDelta==0,"a full player leaves the delta untouched");
 require(c.players[0].refillTicks==0,"a full player does not arm the refill gate");
 // Refill gate: held collect grants on step 1, then nothing until the
 // gate opens on step 16 (15 ticks later).
 ramen::Arena d{true}; d.setPresence(1); d.players[0].inventory=0;
 d.clearEvents(); d.step(in);
 require(d.players[0].inventory==5 && d.players[0].refillTicks==15,"first grant arms the gate");
 for(int t=0;t<14;t++) { d.clearEvents(); d.step(in); }
 require(d.players[0].inventory==5,"no pickup while refillTicks>0");
 require(d.players[0].refillTicks==1,"the gate counts down one tick per step");
 d.clearEvents(); d.step(in);
 require(d.players[0].inventory==10,"the next pickup lands the tick the gate opens");
 require((d.players[0].events&1)!=0,"the second pickup sets the bit");
 // Combat pickup needs collect, no cancel, and a supply pile.
 ramen::Arena e{true}; e.setPresence(1); e.players[0].inventory=0;
 e.clearEvents(); e.step(idle);
 require(e.players[0].inventory==0,"combat pickup needs the collect input");
 std::array<ramen::Input,12> canc{}; canc[0].connected=true; canc[0].collect=true; canc[0].cancel=true;
 e.clearEvents(); e.step(canc);
 require(e.players[0].inventory==0,"cancel blocks the pickup");
 require(!e.nearSupply(0,-2),"the away position is away from every pile");
 e.players[0].x=0; e.players[0].z=-2;
 e.clearEvents(); e.step(in);
 require(e.players[0].inventory==0,"no pickup away from a supply pile");
 // pickupBonus: the delta is the actual grant, always single-digit.
 ramen::Arena f{true}; f.setPresence(1); f.build[0].pickupBonus=3; f.players[0].inventory=10;
 f.clearEvents(); f.step(in);
 require(f.players[0].inventory==18,"pickupBonus 3 grants 8 in combat");
 require(f.players[0].lastPickupDelta==8,"the delta is the full 8");
 ramen::Arena g{true}; g.setPresence(1); g.build[0].pickupBonus=3; g.players[0].inventory=20;
 g.clearEvents(); g.step(in);
 require(g.players[0].inventory==24 && g.players[0].lastPickupDelta==4,"a bonused grant clips at the cap with the actual delta");
 require(g.players[0].lastPickupDelta<=9,"the displayed delta is always a single digit");
 // Regional pickup: automatic, +5 (RT-10), cap 8, 1s cooldown gate.
 ramen::Arena h; h.setPresence(1); h.players[0].inventory=0;
 h.clearEvents(); h.step(idle);
 require(h.players[0].inventory==5,"regional pickup is automatic");
 require((h.players[0].events&1)!=0,"regional pickup sets the completion bit");
 require(h.players[0].lastPickupDelta==5,"regional delta is 5");
 for(int t=0;t<29;t++) h.step(idle);
 require(h.players[0].inventory==5,"the 1s pickup cooldown gates regional re-grants");
 for(int t=0;t<33;t++) h.step(idle);
 require(h.players[0].inventory==8 && h.players[0].lastPickupDelta==3,"the regional re-grant lands after the cooldown, clipped at the cap");
 ramen::Arena i; i.setPresence(1); i.players[0].inventory=8;
 i.clearEvents(); i.step(idle);
 require(i.players[0].inventory==8 && (i.players[0].events&1)==0,"a full regional player gets no pickup");
 // Empty throws: nothing consumed, no bit, no egg, never negative.
 ramen::Arena j{true}; j.setPresence(1); j.players[0].inventory=0;
 j.clearEvents(); j.step(fire);
 require(j.players[0].inventory==0,"an empty throw consumes nothing");
 require((j.players[0].events&2)==0,"an empty throw sets no throw bit");
 bool anyEgg=false; for(auto& egg:j.eggs) if(egg.active) anyEgg=true;
 require(!anyEgg,"an empty throw launches no egg");
 int floor=0; for(int t=0;t<120;t++) { j.step(fire); floor=std::min(floor,j.players[0].inventory); }
 require(floor==0 && j.players[0].inventory==0,"repeated empty throws never drive ammunition negative");
 ramen::Arena k{true}; k.setPresence(4095);
 std::array<ramen::Input,12> all{}; for(auto& x:all) { x.connected=true; x.fire=true; }
 int low=99; for(int t=0;t<120;t++) { k.step(all); for(auto& p:k.players) low=std::min(low,p.inventory); }
 require(low>=0,"twelve players firing never drive ammunition negative");
 ramen::Arena l{true}; l.setPresence(1); l.players[0].inventory=1;
 l.clearEvents(); l.step(fire);
 require(l.players[0].inventory==0 && (l.players[0].events&2)!=0 && (l.players[0].events&1)==0,"a throw with an egg consumes one, sets the throw bit, and sets no pickup bit");
 // Domain: pickups suppressed, throws limitless, inventory untouched.
 ramen::Arena m{true}; m.setPresence(1); m.domainActive=true; m.players[0].inventory=0;
 m.clearEvents(); m.step(in);
 require(m.players[0].inventory==0 && (m.players[0].events&1)==0,"pickups are suppressed under the Domain");
 m.clearEvents(); m.step(fire);
 require(m.players[0].inventory==0 && (m.players[0].events&2)!=0,"a Domain throw at zero eggs still launches, inventory untouched");
 bool domainEgg=false; for(auto& egg:m.eggs) if(egg.active) domainEgg=true;
 require(domainEgg,"the Domain throw produces a live egg");
 // Multiplayer independence: per-player grants, clips, deltas, bits.
 ramen::Arena n{true}; n.setPresence(4095);
 n.players[0].inventory=0; n.players[1].inventory=23;
 std::array<ramen::Input,12> two{}; for(auto& x:two) x.connected=true;
 two[0].collect=true; two[1].collect=true;
 n.clearEvents(); n.step(two);
 require(n.players[0].inventory==5 && n.players[0].lastPickupDelta==5,"player 0 picks up independently");
 require(n.players[1].inventory==24 && n.players[1].lastPickupDelta==1,"player 1 clips independently");
 require(n.players[2].inventory==12 && n.players[2].lastPickupDelta==0,"a player without the collect input is untouched");
 require(n.players[3].inventory==12 && n.players[3].lastPickupDelta==0,"a second idle player is untouched");
 require((n.players[0].events&1)!=0 && (n.players[1].events&1)!=0 && (n.players[2].events&1)==0,"completion bits are per-player");
 // Disconnect freezes the pickup state; reconnect resumes the gate.
 ramen::Arena o{true}; o.setPresence(1); o.players[0].inventory=0;
 o.clearEvents(); o.step(in);
 require(o.players[0].inventory==5 && o.players[0].refillTicks==15,"setup grant lands");
 std::array<ramen::Input,12> disc{};
 o.step(disc);
 require(o.players[0].inventory==5,"disconnect does not touch the inventory");
 require(o.players[0].lastPickupDelta==5,"disconnect does not touch the delta");
 require(o.players[0].refillTicks==15,"the refill gate freezes while disconnected");
 o.step(idle);
 require(o.players[0].refillTicks==14,"the refill gate resumes on reconnect");
 ramen::Arena p2{true}; p2.setPresence(1); p2.players[0].inventory=0; p2.players[0].health=0;
 p2.clearEvents(); p2.step(in);
 require(p2.players[0].inventory==0 && (p2.players[0].events&1)==0,"a downed player picks up nothing");
 // Freshness: 60-tick window, then stale; a rewind reads stale.
 ramen::Arena q; q.setPresence(1); q.players[0].inventory=0;
 q.step(idle);
 require(q.players[0].lastPickupTick==1,"the pickup stamps its tick");
 q.players[0].x=0; q.players[0].z=-2;
 for(int t=0;t<59;t++) q.step(idle);
 require(q.freshPickupDelta(0)==5,"the delta stays fresh inside the 60-tick window");
 q.step(idle);
 require(q.freshPickupDelta(0)==0,"the delta goes stale past the window");
 q.ticks=q.players[0].lastPickupTick-10;
 require(q.freshPickupDelta(0)==0,"a tick rewind reads stale, never fresh");
 // Exactly-once: the bit appears on the pickup step only, under the
 // Session clear discipline (clearEvents once per tick).
 ramen::Arena r{true}; r.setPresence(1); r.players[0].inventory=0;
 r.clearEvents(); r.step(in);
 require((r.players[0].events&1)!=0,"the bit appears on the pickup step");
 r.clearEvents(); r.step(idle);
 require((r.players[0].events&1)==0,"the bit clears and does not re-fire without a pickup");
 r.clearEvents(); r.step(in);
 require((r.players[0].events&1)==0,"a gated collect sets no bit");
 std::cout<<"pickup_feedback: "<<checks<<" checks passed\n";
 return 0;
}
