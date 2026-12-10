#pragma once
#include "restaurant.h"
namespace ramen {
// A minimal persistent in-game clock. One in-game minute per 60 game ticks
// (one real second), so a full day is 24 real minutes and the 12:00-17:00
// afternoon window is 5 real minutes. The day counter is the world's day;
// it is NOT the winter romance visit counter and NOT the restaurant counter
// visit count, which are separate concepts. The Domain charge system (RTDOMAIN)
// has its own worldDay field; when that system is wired into Session, its
// day is synced from this clock. Until then the two are independent.
struct WorldClock {
 int day{1};
 int minuteOfDay{480}; // 08:00 at the start of a new game.
 int tickInMinute{};
 // Depth 5: derivations clamp corrupt fields; clockText printed
 // "Day -3, 0-2:0-5" and step() overflowed INT_MAX tick/day.
 int hour() const { return std::clamp(minuteOfDay,0,1439)/60; }
 int minute() const { return std::clamp(minuteOfDay,0,1439)%60; }
 void step() {
  day=std::clamp(day,1,100000);
  minuteOfDay=std::clamp(minuteOfDay,0,1439);
  tickInMinute=std::clamp(tickInMinute,0,59);
  if(++tickInMinute>=60) { tickInMinute=0; minuteOfDay++; if(minuteOfDay>=1440) { minuteOfDay=0; day=std::min(100000,day+1); } }
 }
 bool isAfternoon() const { const int h=hour(); return h>=12 && h<17; }
};
// Feel Alive A13: the clock line for the guide head. Day + zero-padded
// 24-hour time, e.g. "Day 1, 08:00". A pure derivation from the persisted
// clock; no save change.
inline std::string clockText(const WorldClock& c) {
 const auto pad=[](int v) { return (v<10?"0":"")+std::to_string(v); };
 return "Day "+std::to_string(std::clamp(c.day,1,100000))+", "+pad(c.hour())+":"+pad(c.minute());
}
// NPC presence windows (NPC schedules depth): the single derivation for
// every windowed named NPC (roster + Southbridge locals). Start inclusive,
// end exclusive, in-game hours. Presence, prompts, and away text all read
// this, so they can never disagree about who is here.
inline bool hourWindowPresent(int startHour,int endHour,int hour) {
 // Depth 6: a corrupt window (negative/inverted/over-day) read as
 // present or fabricated a return hour; only authored-shape windows
 // (0<=start<end<=24) at a real hour can be present.
 return startHour>=0 && endHour>startHour && endHour<=24 &&
  hour>=startHour && hour<endHour;
}
// The away line for a windowed NPC outside their window: empty while
// present, otherwise names the NPC and the return hour (today before the
// window, tomorrow after it), so nobody vanishes without explanation.
inline std::string scheduleAwayText(const char* name,int startHour,int endHour,int hour) {
 // Depth 6: null name crashed string construction and a corrupt
 // window fabricated "Back at 99:00"; both fail closed to silence.
 // A corrupt hour clamps into the day, like clockText.
 if(name==nullptr || !*name) return "";
 if(startHour<0 || endHour<=startHour || endHour>24) return "";
 hour=std::clamp(hour,0,23);
 if(hourWindowPresent(startHour,endHour,hour)) return "";
 const std::string back=(startHour<10?"0":"")+std::to_string(startHour)+":00";
 return std::string(name)+" is not here now. Back "+(hour<startHour?"at ":"tomorrow at ")+back+".";
}
// Deterministic per-day variation in [-30, 30] minutes, so the Stuggle
// Brother's arrival/departure times vary slightly between valid days and
// reproduce exactly in tests. salt separates arrival from departure.
inline int dayVariation(int day,int salt) {
 unsigned v=static_cast<unsigned>(day)*1103515245u+12345u+static_cast<unsigned>(salt)*40503u;
 return static_cast<int>((v>>16)%61u)-30;
}
inline bool validWorldClock(const WorldClock& c) { return c.day>=1 && c.day<=100000 && c.minuteOfDay>=0 && c.minuteOfDay<1440 && c.tickInMinute>=0 && c.tickInMinute<60; }
inline std::string saveWorldClock(const WorldClock& c) {
 const auto payload=std::to_string(c.day)+" "+std::to_string(c.minuteOfDay)+" "+std::to_string(c.tickInMinute);
 return "RTCLOCK 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
inline bool loadWorldClock(const std::string& text,WorldClock& destination) {
 if(text.size()>1024) return false;
 const auto newline=text.find('\n'); if(newline==std::string::npos) return false;
 std::istringstream h(text.substr(0,newline)); h.imbue(std::locale::classic());
 std::string magic; int version{}; std::uint32_t hash{};
 if(!(h>>magic>>version>>hash) || magic!="RTCLOCK" || version!=1) return false;
 h>>std::ws; if(!h.eof()) return false;
 const auto payload=text.substr(newline+1); if(mealHash(payload)!=hash) return false;
 std::istringstream s(payload); s.imbue(std::locale::classic());
 WorldClock c; if(!(s>>c.day>>c.minuteOfDay>>c.tickInMinute)) return false;
 s>>std::ws; if(!s.eof() || !validWorldClock(c)) return false;
 if(saveWorldClock(c)!=text) return false; // canonicality, like RTSLOT
 destination=c; return true;
}
}
