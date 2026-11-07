#pragma once
#include <algorithm>
#include <array>
#include <string>
namespace ramen {
inline constexpr int kMaxEggDamage=400; // Aged fully charged egg was 37; a maxed level-50 build scales it (eggDamagePercent, Tare Reduction, Dark Tare, Grand Emulsion, Pressure Extraction) to ~234, so the checkpoint bound is 400.
// Append-only: save records store soy ordinals. The 7 shop sauces are 0..6;
// the 11 quest sauces are 7..17. Quest sauces are earned by completing their
// quest, never bought: their price is 0 and `quest` names the quest that
// grants them. Every quest sauce is mechanically distinct from the shop
// sauces (see the effect notes); none duplicates an existing effect.
enum class Soy { None,Light,Dark,Tamari,White,Aged,Garlic,
 Dialectic,Convection,OpenBroth,Antivenom,Static,Midnight,Hearth,Storm,Resonant,Shellguard,Harmony };
struct SoyInfo { const char* name; const char* effect; int price; const char* quest; };
inline constexpr std::array<SoyInfo,18> kSoy{{
 {"No sauce","Fight without a soy-sauce bonus",0,""},
 {"Light Shoyu","15% faster walking; shorter dodge cooldown",4,""},
 {"Dark Shoyu","35% less fire and burnt-egg damage",6,""},
 {"Tamari","35% less electric-egg damage",6,""},
 {"White Shoyu","40% shorter scream stun",5,""},
 {"Aged Shoyu","Eggs deal 25% more damage",6,""},
 {"Black Garlic Shoyu","Poison hurts half as often; teammate infection remains possible",6,""},
 {"Dialectic Shoyu","Stun recovery runs twice as fast",0,"The Great Ramen Debate"},
 {"Convection Shoyu","Charged egg throws need a third less preparation",0,"The Perfect Pressure"},
 {"Open Broth Shoyu","A fully charged egg splashes for +5 on impact",0,"The Stolen Broth"},
 {"Antivenom Shoyu","Poison never stacks past one dose",0,"The Medicinal Bowl"},
 {"Static Shoyu","An electric hit fully charges your next egg",0,"Fourth Egg Syndrome"},
 {"Midnight Shoyu","Dodge window lasts longer",0,"The Restaurant at 2:13 AM"},
 {"Hearth Shoyu","50% less fire damage, half ash-hazard damage; walks 10% slower",0,"The Ramen That Saved the Restaurant"},
 {"Storm Shoyu","The boss's grab throws you half as far",0,"Noodles in the Storm"},
 {"Resonant Shoyu","Longer stun immunity after a scream",0,"The Broth Orchestra"},
 {"Shellguard Shoyu","30% less damage from egg-projectile attacks",0,"The Great Chicken Sit-In"},
 {"Harmony Shoyu","Dodging keeps your charge; 10% less boss damage",0,"The Last Bowl of Worcester"},
}};
inline bool validSoy(Soy s) { return static_cast<int>(s)>=0 && static_cast<int>(s)<18; }
inline Soy soyByName(const std::string& name) { for(int i=0;i<18;i++) if(name==kSoy[static_cast<std::size_t>(i)].name) return static_cast<Soy>(i); return Soy::None; }
inline int eggDamage(Soy s,int base) { return s==Soy::Aged?base*125/100:base; }
// Harmony is a flat 10% off all boss damage (adaptable defense). Hearth is
// stronger fire protection than Dark (50% vs 35%) with a walk-speed trade-off
// (see arena.h). Shellguard covers only egg-projectile attacks (PinballPeck,
// SpiralPeck), not fire or electric.
inline int resistantDamage(Soy s,int base,bool fire,bool electric,bool eggProjectile=false) {
 if(s==Soy::Harmony) base=std::max(1,base*90/100);
 if(s==Soy::Hearth && fire) return std::max(1,(base*50+99)/100);
 if(s==Soy::Shellguard && eggProjectile) return std::max(1,(base*70+99)/100);
 return ((s==Soy::Dark&&fire)||(s==Soy::Tamari&&electric))?std::max(1,(base*65+99)/100):base;
}
}
