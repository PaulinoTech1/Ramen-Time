#pragma once
#include <algorithm>
#include <array>
namespace ramen {
inline constexpr int kMaxEggDamage=37; // Aged fully charged egg: floor(30*1.25).
enum class Soy { None,Light,Dark,Tamari,White,Aged,Garlic };
struct SoyInfo { const char* name; const char* effect; int price; };
inline constexpr std::array<SoyInfo,7> kSoy{{
 {"No sauce","Fight without a soy-sauce bonus",0},
 {"Light Shoyu","15% faster walking; shorter dodge cooldown",4},
 {"Dark Shoyu","35% less fire and burnt-egg damage",6},
 {"Tamari","35% less electric-egg damage",6},
 {"White Shoyu","40% shorter scream stun",5},
 {"Aged Shoyu","Eggs deal 25% more damage",6},
 {"Black Garlic Shoyu","Poison hurts half as often; teammate infection remains possible",6}
}};
inline bool validSoy(Soy s) { return static_cast<int>(s)>=0 && static_cast<int>(s)<7; }
inline int eggDamage(Soy s,int base) { return s==Soy::Aged?base*125/100:base; }
inline int resistantDamage(Soy s,int base,bool fire,bool electric) { return ((s==Soy::Dark&&fire)||(s==Soy::Tamari&&electric))?std::max(1,(base*65+99)/100):base; }
}
