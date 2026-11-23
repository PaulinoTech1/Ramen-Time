#include "gameplay/session.h"
#include <iostream>
#include <cstdlib>
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"players assertion failed: "<<why<<'\n'; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
}
int main() {
 using namespace ramen;
 // The four players are fixed, defined people: no customization, no blank
 // slots, no two players sharing a name, color, or identity.
 require(validPlayerIdentities(),"four fixed player identities are valid");
 for(unsigned i=0;i<4;i++) {
  require(std::string(playerName(i))==kPlayerIdentities[i].name,"playerName returns the fixed name");
  require(playerLabel(i).find("P"+std::to_string(i+1))!=std::string::npos,"HUD label keeps the P1..P4 slot tag");
  require(playerLabel(i).find(kPlayerIdentities[i].name)!=std::string::npos,"HUD label adds the fixed name");
  for(unsigned j=i+1;j<4;j++) {
   require(std::string(kPlayerIdentities[i].name)!=kPlayerIdentities[j].name,"no two players share a name");
   require(kPlayerIdentities[i].r!=kPlayerIdentities[j].r || kPlayerIdentities[i].g!=kPlayerIdentities[j].g || kPlayerIdentities[i].b!=kPlayerIdentities[j].b,"no two players share a color");
  }
  for(int n=0;n<6;n++) require(std::string(kPlayerIdentities[i].name)!=kChatNames[static_cast<std::size_t>(n)],"no player name collides with an NPC name");
 }
 require(std::string(playerName(12)).empty() && playerLabel(12).empty(),"out-of-range player slot has no name");
 // Renderer colors are pinned here: the native renderer draws each player in
 // their color with their number above their head (player_number.h). If
 // these drift, the 3D figure no longer matches the identity.
 require(kPlayerIdentities[0].r==.2f && kPlayerIdentities[0].g==.68f && kPlayerIdentities[0].b==.95f,"June is the blue player");
 require(kPlayerIdentities[1].r==1.f && kPlayerIdentities[1].g==.52f && kPlayerIdentities[1].b==.18f,"Theo is the orange player");
 require(kPlayerIdentities[2].r==.7f && kPlayerIdentities[2].g==.4f && kPlayerIdentities[2].b==.9f,"Wren is the purple player");
 require(kPlayerIdentities[3].r==.3f && kPlayerIdentities[3].g==.82f && kPlayerIdentities[3].b==.5f,"Sol is the green player");
 // NPCs are unique people, not one teal figure: distinct bubble color (also
 // the 3D figure color), distinct blip, distinct home, routine, and quirk.
 for(int n=0;n<6;n++) {
  const auto& s=kChatBubbleStyles[static_cast<std::size_t>(n)];
  const auto& p=kNpcProfiles[static_cast<std::size_t>(n)];
  require(s.glyph && *s.glyph && s.colorHex && *s.colorHex && s.cueHz>0 && s.cueMs>0,"every NPC has a glyph, a color, and a blip");
  require(p.home && *p.home && p.schedule && *p.schedule && p.quirk && *p.quirk,"every NPC has a home, a routine, and a quirk");
  for(int m=n+1;m<6;m++) {
   const auto& o=kChatBubbleStyles[static_cast<std::size_t>(m)];
   require(s.r!=o.r || s.g!=o.g || s.b!=o.b,"no two NPCs share a figure color");
   require(s.cueHz!=o.cueHz || s.cueMs!=o.cueMs,"no two NPCs share a blip");
   require(std::string(p.quirk)!=kNpcProfiles[static_cast<std::size_t>(m)].quirk,"no two NPCs share a quirk");
  }
 }
 require(kChatBubbleStyles[0].r==1.f && kChatBubbleStyles[0].g==.82f && kChatBubbleStyles[0].b==.29f,"Cook is gold");
 require(kChatBubbleStyles[3].r==1.f && kChatBubbleStyles[3].g==.62f && kChatBubbleStyles[3].b==.42f,"Tess is orange");
 require(kChatBubbleStyles[4].r==.79f && kChatBubbleStyles[4].g==.63f && kChatBubbleStyles[4].b==1.f,"Bram is purple");
 // Nearby profiles name who is actually standing there.
 Session s=ready();
 s.world.walkers[0]={5,2};
 const auto tess=nearbyProfiles(s.chats,s.world,15,false,false);
 require(tess.find("Tess")!=std::string::npos && tess.find("bowl route")!=std::string::npos,"district text names Tess and her route when she is near");
 s.world.walkers[0]={-5,2};
 require(nearbyProfiles(s.chats,s.world,15,false,false).empty(),"the empty panel is not listed before the fortune teller is met");
 require(nearbyProfiles(s.chats,s.world,15,false,true).find("clean floor panel")!=std::string::npos,"the empty panel is listed after she has moved on");
 std::cout<<"players checks="<<checks<<" PASS\n";
 return 0;
}
