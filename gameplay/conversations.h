#pragma once
#include "winter_romance.h"
namespace ramen {
enum class NpcSpeaker { Cook, Mira, Eli, Tess, Bram, EmptyReading, Count };
inline constexpr int kChatSpeakers=6;
inline constexpr std::array<const char*,6> kChatNames{{"Steam Lantern cook","Mira","Eli","Tess - bowl runner","Bram - noodle porter","The clean floor panel"}};
inline constexpr std::array<std::array<const char*,3>,6> kChatLines{{
 {{"COOK: Every shop sells ramen. Competition is mostly about whose steam has the best posture.","COOK: Take your time with a warm bowl. The chicken never does, which explains a great deal.","COOK: A separate bowl means separate ingredients. The animal menu is make-believe, not our human broth."}},
 {{"MIRA: Eli remembered the book I couldn't finish. Then he admitted he couldn't finish it either.","MIRA: We can share a table without agreeing about every topping. A useful discovery.","MIRA: Some evenings are just washing up and making room. I like those too."}},
 {{"ELI: I used to rehearse clever greetings. Hello turned out to work surprisingly well.","ELI: The plant is doing better. We stopped giving it advice and moved it toward the window.","ELI: Two people can carry a conversation. Neither needs to win it."}},
 {{"TESS: Bowl delivery. Fragile cargo, powerful soup opinions.","TESS: I label the empty bowls too. Otherwise somebody asks what flavor the silence is.","TESS: If you need a quiet minute, the courtyard has room. I can carry these myself."}},
 {{"BRAM: The canal is buried, the ramen is everywhere, and my route is mostly remembering which way I came.","BRAM: I tried counting noodle lengths. The noodles refused to hold still for the census.","BRAM: Some days a familiar street and a warm meal are enough of a plan."}},
 {{"The woman has moved on. The floor panel is clean again.","There is nobody here offering another reading.","Only an empty floor panel remains. The street carries on."}}
}};
// Repeatable ambient lines use Narrative's existing one-page talk/acknowledgement input protocol.
// Only counters/heard-player masks persist; no romance/economy/combat outcomes or prophecy callback.
struct NpcChats {
 std::array<int,6> talks{};
 std::array<unsigned,6> heard{};
 Narrative turn;
 int speaker{-1},initiator{-1},variant{};
 std::array<bool,4> talkHeld{};
 bool active() const { return turn.active; }
 void close() { turn.close(); talkHeld.fill(true); }
 static bool within(const DistrictWorld& w,unsigned player,float x,float z) {
  if(player>=4) return false; const auto& p=w.walkers[player]; const float dx=p.x-x,dz=p.z-z; return dx*dx+dz*dz<=1.44f;
 }
 int nearby(const DistrictWorld& w,unsigned player,bool romanceMet) const {
  if(!w.exploring) return -1;
  if(w.area==AreaId::Market) {
   if(within(w,player,0,-2.4f)) return 0;
   if(within(w,player,5,2)) return 3;
   if(within(w,player,-5,2)) return 5;
  } else {
   if(romanceMet && WinterRomance::near(w,player)) return (talks[1]+talks[2])%2?2:1;
   if(within(w,player,3,2)) return 4;
  }
  return -1;
 }
 bool open(int id,int player) {
  if(active() || id<0 || id>=6 || player<0 || player>=4) return false;
  speaker=id; initiator=player; const auto i=static_cast<std::size_t>(id);
  variant=talks[i]%3; talks[i]=std::min(100000,talks[i]+1); heard[i]|=1u<<static_cast<unsigned>(player);
  turn=Narrative{}; turn.emit(StoryEvent::CounterVisit); turn.talk(); return true;
 }
 bool request(const DistrictWorld& w,unsigned presence,bool romanceMet,bool alreadyRead) {
  for(unsigned i=0;i<4;i++) if((presence&(1u<<i))!=0) { const int id=nearby(w,i,romanceMet); if(id>=0 && (id!=5 || alreadyRead)) return open(id,static_cast<int>(i)); }
  return false;
 }
 bool route(const std::array<Input,4>& in,unsigned presence,const DistrictWorld& w,bool romanceMet,bool alreadyRead) {
  for(unsigned i=0;i<4;i++) {
   const bool valid=(presence&(1u<<i)) && in[i].connected && !in[i].cancel;
   const int id=valid?nearby(w,i,romanceMet):-1;
   // Square keeps the couple's existing story; Circle/NPC CHAT adds their ambient conversation.
   const bool pressed=valid && (in[i].dodge || (in[i].collect && id!=1 && id!=2));
   const bool edge=pressed && !talkHeld[i]; talkHeld[i]=pressed;
   if(edge && id>=0 && (id!=5 || alreadyRead)) return open(id,static_cast<int>(i));
  }
  return false;
 }
 void step(const std::array<Input,4>& in,unsigned presence) {
  auto neutral=in; for(auto& p:neutral) { p.z=0; p.collect=false; } // one-page acknowledgement; no hidden choices
  turn.step(neutral,presence);
 }
};
inline std::string chatText(const NpcChats& c) {
 if(!c.active()) return "";
 std::string text=std::string("CONVERSATION | ")+kChatNames[static_cast<std::size_t>(c.speaker)]+" | started by P"+std::to_string(c.initiator+1)+"\n"+kChatLines[static_cast<std::size_t>(c.speaker)][static_cast<std::size_t>(c.variant)]+"\nCross/R1/right-half tap: continue. Any connected player may continue.";
 if(c.speaker==0 && c.variant==2) text+=std::string("\n")+kCatSafetyNotice; return text;
}
inline std::string saveChats(const NpcChats& c) {
 std::ostringstream out; out.imbue(std::locale::classic()); for(int i=0;i<6;i++) out<<c.talks[static_cast<std::size_t>(i)]<<' '<<c.heard[static_cast<std::size_t>(i)]<<' ';
 const auto p=out.str(); return "RTCHAT 1 "+std::to_string(mealHash(p))+"\n"+p;
}
inline bool loadChats(const std::string& text,NpcChats& destination) {
 if(text.size()>512) return false; const auto nl=text.find('\n'); if(nl==std::string::npos) return false;
 std::istringstream h(text.substr(0,nl)); h.imbue(std::locale::classic()); std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTCHAT" || version!=1) return false; h>>std::ws; if(!h.eof()) return false;
 const auto p=text.substr(nl+1); if(mealHash(p)!=hash) return false;
 std::istringstream s(p); s.imbue(std::locale::classic()); NpcChats c;
 for(int i=0;i<6;i++) { auto& count=c.talks[static_cast<std::size_t>(i)]; auto& mask=c.heard[static_cast<std::size_t>(i)]; if(!(s>>count>>mask) || count<0 || count>100000 || (mask&~15u) || ((count==0)!=(mask==0))) return false; int voices=0; for(unsigned bit=0;bit<4;bit++) voices+=(mask&(1u<<bit))?1:0; if(voices>count) return false; }
 s>>std::ws; if(!s.eof()) return false; c.close(); destination=c; return true;
}
}