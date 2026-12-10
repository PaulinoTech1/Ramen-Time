#pragma once
#include <array>
#include <string>
namespace ramen {
// The twelve players are fixed, defined people, not a character creator and not
// blank slots. Nobody customizes them: each seat has a name, a color, a number,
// and one line of identity. The colors MUST match the renderer's
// per-slot colors exactly (native.cpp draws each player in their color with
// their number above their head, player_number.h); the names only label them. The
// twelve MUST match kCharacterTemplates exactly (name, color, blurb);
// a test pins the agreement so the two tables cannot drift.
struct PlayerIdentity { const char* name; float r,g,b; const char* blurb; };
inline constexpr std::array<PlayerIdentity,12> kPlayerIdentities{{
 {"June",.2f,.68f,.95f,"the regular, first in every morning"},
 {"Theo",1.f,.52f,.18f,"the night-shift cook's kid, here after close"},
 {"Wren",.7f,.4f,.9f,"the student, debating ramen between classes"},
 {"Sol",.3f,.82f,.5f,"the night owl, last bowl before 2:13 AM"},
 {"Noor",.92f,.92f,.88f,"the late-night ramen courier, lantern lit"},
 {"Pax",.05f,.55f,.55f,"the amateur broth engineer, always measuring"},
 {"Ember",.9f,.15f,.2f,"the Worcester art-scene regular, first to the pop-up"},
 {"Nori",.12f,.42f,.28f,"the skeptical culinary student, grading every bowl"},
 {"Ciel",.62f,.86f,1.f,"the observant market wanderer, notebook in hand"},
 {"Lou",.9f,.3f,.6f,"the enthusiastic ramen reviewer, five stars pending"},
 {"Inez",.55f,.38f,.2f,"the quiet neighborhood regular, same stool daily"},
 {"Reed",.6f,.9f,.25f,"the experimental home chef, broth as hypothesis"},
}};
inline const char* playerName(unsigned slot) { return slot<12?kPlayerIdentities[slot].name:""; }
// HUD label keeps the P1..P12 slot tag (existing tests and players rely on it)
// and adds the fixed name: "P1 (June)".
inline std::string playerLabel(unsigned slot) {
 if(slot>=12) return "";
 return std::string("P")+std::to_string(slot+1)+" ("+kPlayerIdentities[slot].name+")";
}
// Perf depth 4: append form for per-frame guide lines; byte-identical
// to playerLabel, no temporary string.
inline void appendPlayerLabel(std::string& out,unsigned slot) {
 if(slot>=12) return;
 out+='P';
 if(slot+1>=10) out+=static_cast<char>('0'+(slot+1)/10);
 out+=static_cast<char>('0'+(slot+1)%10);
 out+=" (";
 out+=kPlayerIdentities[slot].name;
 out+=')';
}
// Companion speaker label for two-voice ambient dialogue (Feel Alive
// A29): the lowest-index present player other than the initiator, as
// "PLAYER N", matching the initiator's "PLAYER N" label in the same
// line. "" when the initiator is alone, so the companion line never
// speaks solo. The dialogue files used to hardcode PLAYER 2, which
// names the wrong player whenever the second present player is not
// slot 1 (e.g. P1 + P5 present: the companion is P5, not P2).
inline std::string companionLabel(unsigned presence,int initiator) {
 for(unsigned i=0;i<12;i++) if(static_cast<int>(i)!=initiator && (presence&(1u<<i))!=0) return "PLAYER "+std::to_string(i+1);
 return "";
}
inline bool validPlayerIdentities() {
 for(unsigned i=0;i<12;i++) {
  const auto& p=kPlayerIdentities[i];
  if(!p.name || !*p.name || !p.blurb || !*p.blurb) return false;
  if(p.r<0 || p.r>1 || p.g<0 || p.g>1 || p.b<0 || p.b>1) return false;
  for(unsigned j=i+1;j<12;j++) if(std::string(p.name)==kPlayerIdentities[j].name) return false;
 }
 return true;
}
}
