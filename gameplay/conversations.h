#pragma once
#include "winter_romance.h"
namespace ramen {
enum class NpcSpeaker { Cook, Mira, Eli, Tess, Bram, EmptyReading, Count };
inline constexpr int kChatSpeakers=6;
inline constexpr std::array<const char*,6> kChatNames{{"Kuru Kuru cook","Mira","Eli","Tess - bowl runner","Bram - noodle porter","The clean floor panel"}};
// Speech bubbles: every speaker has a distinct visual voice (glyph + color) and a
// distinct noise cue (blip pitch + length), so a conversation is recognizable by
// sight and by sound before a word is read. Tones describe how the line is
// delivered; the Android HUD styles the bubble from the tone tag.
enum class BubbleTone { Neutral, Excited, Shout, Whisper, Laugh, Thoughtful };
struct BubbleStyle { const char* glyph; const char* colorHex; float r,g,b; int cueHz; int cueMs; };
inline constexpr std::array<BubbleStyle,6> kChatBubbleStyles{{
 {"🍜","#FFD24A",1.f,.82f,.29f,660,90},  // Cook: warm gold, mid blip
 {"✨","#7FD4FF",.5f,.83f,1.f,880,70},   // Mira: bright blue, high quick blip
 {"📖","#B8E986",.72f,.91f,.52f,520,80}, // Eli: green, low blip
 {"🏃","#FF9E6B",1.f,.62f,.42f,740,60},  // Tess: orange, fastest blip
 {"🥾","#C9A0FF",.79f,.63f,1.f,440,100}, // Bram: purple, low slow blip
 {"🌫","#9AA5B1",.6f,.65f,.7f,330,120},  // Empty panel: grey, lowest blip
}};
// NPC profiles: who they are when nobody is talking to them. Home, routine,
// and one quirk each, so no two NPCs are interchangeable. The renderer draws
// each conversation actor in their bubble color (see native.cpp).
struct NpcProfile { const char* home; const char* schedule; const char* quirk; };
inline constexpr std::array<NpcProfile,6> kNpcProfiles{{
 {"Kuru Kuru counter","first pot at dawn, every morning","judges broth by steam posture"},
 {"Canal table","winter evenings, after the plant watering","remembers books she never finished"},
 {"Canal table","winter evenings, after the plant watering","rehearses greetings, then says hello"},
 {"Market, bowl route","lunch rush, 508 to the door","labels even the empty bowls"},
 {"Canal towpath","morning route, Kelley Square to Polar Park","counts noodles; they refuse the census"},
 {"the clean floor panel","after the fortune teller leaves","nobody is here"},
}};
inline constexpr std::array<std::array<BubbleTone,3>,6> kChatTones{{
 {{BubbleTone::Neutral,BubbleTone::Laugh,BubbleTone::Thoughtful}},
 {{BubbleTone::Thoughtful,BubbleTone::Excited,BubbleTone::Neutral}},
 {{BubbleTone::Laugh,BubbleTone::Neutral,BubbleTone::Thoughtful}},
 {{BubbleTone::Excited,BubbleTone::Laugh,BubbleTone::Neutral}},
 {{BubbleTone::Thoughtful,BubbleTone::Laugh,BubbleTone::Excited}},
 {{BubbleTone::Whisper,BubbleTone::Whisper,BubbleTone::Whisper}},
}};
inline const char* bubbleToneName(BubbleTone t) {
 switch(t) { case BubbleTone::Excited: return "EXCITED"; case BubbleTone::Shout: return "SHOUT"; case BubbleTone::Whisper: return "WHISPER"; case BubbleTone::Laugh: return "LAUGH"; case BubbleTone::Thoughtful: return "THOUGHTFUL"; default: return "NEUTRAL"; }
}
inline constexpr std::array<std::array<const char*,3>,6> kChatLines{{
 {{"COOK: Kuru Kuru makes the best ramen in the world. The rest of us compete for second. Now, what are you having?","COOK: Take your time with a warm bowl. The chicken never does, which explains a great deal.","COOK: A separate bowl means separate ingredients. The cat gets its own specially prepared bowl, never our human broth."}},
 {{"MIRA: The cook says Kuru Kuru is the best ramen in the world. I asked him how many bowls in the world he has tasted. He told me to mind the steam.","MIRA: We can share a table on Shrewsbury Ramen Street without agreeing about every topping. A useful discovery.","MIRA: Some evenings are just washing up and making room. I like those too."}},
 {{"ELI: I used to rehearse clever greetings. Hello turned out to work surprisingly well.","ELI: The plant is doing better. We stopped giving it advice and moved it toward the window.","ELI: Two people can carry a conversation. Neither needs to win it."}},
 {{"TESS: Bowl delivery across Woostah. Fragile cargo, powerful soup opinions.","TESS: I label the empty bowls too. Otherwise somebody asks what flavor the silence is.","TESS: If you need a quiet minute, the courtyard has room. I can carry these myself. The 508 lunch rush starts at noon, so take it now."}},
 {{"BRAM: My Woostah route runs from Kelley Ramen Square to Polar Ramen Park, then Kuru Kuru. The shops compare notes about second place. First is understood.","BRAM: I tried counting noodle lengths. The noodles refused to hold still for the census.","BRAM: Some days a familiar street and a warm meal are enough of a plan."}},
 {{"The woman has moved on. The floor panel is clean again.","There is nobody here offering another reading.","Only an empty floor panel remains. The street carries on."}}
}};
// Repeatable ambient lines use Narrative's existing one-page talk/acknowledgement input protocol.
// Only counters/heard-player masks persist; no romance/economy/combat outcomes or prophecy callback.
struct NpcChats {
 std::array<int,6> talks{};
 std::array<unsigned,6> heard{};
 Narrative turn;
 int speaker{-1},initiator{-1},variant{};
 const char* cookOverride{nullptr}; // NPC-memory line for the Kuru Kuru cook, set by Session when memory selects one; null means use the rotating line
 const char* momentTitle{nullptr}; // Batch G (R8): quest-3 moment title for Mira/Eli, set by Session at chat open from the last observed winter moment; null means use the rotating line
 bool active() const { return turn.active; }
 void close() { turn.close(); cookOverride=nullptr; momentTitle=nullptr; }
 static bool within(const DistrictWorld& w,unsigned player,float x,float z) {
  if(player>=12) return false; const auto& p=w.walkers[player]; const float dx=p.x-x,dz=p.z-z; return dx*dx+dz*dz<=1.44f;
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
  if(active() || id<0 || id>=6 || player<0 || player>=12) return false;
  speaker=id; initiator=player; const auto i=static_cast<std::size_t>(id);
  variant=talks[i]%3; talks[i]=std::min(100000,talks[i]+1); heard[i]|=1u<<static_cast<unsigned>(player);
  turn=Narrative{}; turn.emit(StoryEvent::CounterVisit); turn.talk(); return true;
 }
 bool request(const DistrictWorld& w,unsigned presence,bool romanceMet,bool alreadyRead) {
  for(unsigned i=0;i<12;i++) if((presence&(1u<<i))!=0) { const int id=nearby(w,i,romanceMet); if(id>=0 && (id!=5 || alreadyRead)) return open(id,static_cast<int>(i)); }
  return false;
 }
 // A10: chats no longer open on Dodge/Collect. The old route() hijacked
 // both buttons near a chat spot (the cook spot sits where players spawn
 // and return in the Market, so mounting the scooter or retreating kept
 // opening conversations instead). Chats now open on Confirm through the
 // Session interact routing loop, like roster talk, plus the NPC CHAT
 // touch button above; the guide prompts the press (chatPromptLines).
 void step(const std::array<Input,12>& in,unsigned presence) {
  auto neutral=in; for(auto& p:neutral) { p.z=0; p.collect=false; } // one-page acknowledgement; no hidden choices
  turn.step(neutral,presence);
 }
};
inline BubbleTone chatTone(int speaker,int variant) {
 if(speaker<0 || speaker>=6 || variant<0 || variant>=3) return BubbleTone::Neutral;
 return kChatTones[static_cast<std::size_t>(speaker)][static_cast<std::size_t>(variant)];
}
inline int chatCueHz(const NpcChats& c) {
 if(!c.active() || c.speaker<0 || c.speaker>=6) return 0;
 return kChatBubbleStyles[static_cast<std::size_t>(c.speaker)].cueHz;
}
inline int chatCueMs(const NpcChats& c) {
 if(!c.active() || c.speaker<0 || c.speaker>=6) return 0;
 return kChatBubbleStyles[static_cast<std::size_t>(c.speaker)].cueMs;
}
// One profile line per distinct NPC standing near any present player, so the
// district text names who is actually there instead of a generic crowd.
inline std::string nearbyProfiles(const NpcChats& c,const DistrictWorld& w,unsigned presence,bool romanceMet,bool alreadyRead) {
 std::string out; bool seen[6]{};
 for(unsigned i=0;i<12;i++) {
  if((presence&(1u<<i))==0) continue;
  const int id=c.nearby(w,i,romanceMet);
  if(id<0 || id>=6 || seen[id] || (id==5 && !alreadyRead)) continue;
  seen[id]=true;
  const auto& p=kNpcProfiles[static_cast<std::size_t>(id)];
  out+=std::string("Nearby: ")+kChatNames[static_cast<std::size_t>(id)]+" | "+p.home+" | "+p.schedule+" | "+p.quirk+"\n";
 }
 return out;
}
inline std::string chatText(const NpcChats& c) {
 if(!c.active()) return "";
 const auto& style=kChatBubbleStyles[static_cast<std::size_t>(c.speaker)];
 std::string line=(c.speaker==0 && c.cookOverride!=nullptr)?c.cookOverride:kChatLines[static_cast<std::size_t>(c.speaker)][static_cast<std::size_t>(c.variant)];
 if((c.speaker==1 || c.speaker==2) && c.momentTitle!=nullptr) line=std::string(c.speaker==1?"MIRA: ":"ELI: ")+c.momentTitle; // Batch G (R8): the moment title replaces the rotating line, same "MIRA: "/"ELI: " format as the authored lines
 std::string text=std::string("CONVERSATION | ")+kChatNames[static_cast<std::size_t>(c.speaker)]+" | "+style.colorHex+" | started by P"+std::to_string(c.initiator+1)+"\n["+bubbleToneName(chatTone(c.speaker,c.variant))+"] "+style.glyph+" "+line+"\nCross/R1/right-half tap: continue. Any connected player may continue.";
 if(c.speaker==0 && c.variant==2 && c.cookOverride==nullptr) text+=std::string("\n")+kCatSafetyNotice; return text;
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
 for(int i=0;i<6;i++) { auto& count=c.talks[static_cast<std::size_t>(i)]; auto& mask=c.heard[static_cast<std::size_t>(i)]; if(!(s>>count>>mask) || count<0 || count>100000 || (mask&~4095u) || ((count==0)!=(mask==0))) return false; int voices=0; for(unsigned bit=0;bit<12;bit++) voices+=(mask&(1u<<bit))?1:0; if(voices>count) return false; }
 s>>std::ws; if(!s.eof()) return false; c.close(); destination=c; return true;
}
}