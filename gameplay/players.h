#pragma once
#include <array>
#include <string>
namespace ramen {
// The four players are fixed, defined people, not a character creator and not
// blank slots. Nobody customizes them: each seat has a name, a color, a marker
// count, and one line of identity. The colors MUST match the renderer's
// per-slot colors exactly (native.cpp draws each player in their color with
// slot+1 white markers above their head); the names only label them.
struct PlayerIdentity { const char* name; float r,g,b; const char* blurb; };
inline constexpr std::array<PlayerIdentity,4> kPlayerIdentities{{
 {"June",.2f,.68f,.95f,"the regular, first in every morning"},
 {"Theo",1.f,.52f,.18f,"the night-shift cook's kid, here after close"},
 {"Wren",.7f,.4f,.9f,"the student, debating ramen between classes"},
 {"Sol",.3f,.82f,.5f,"the night owl, last bowl before 2:13 AM"},
}};
inline const char* playerName(unsigned slot) { return slot<4?kPlayerIdentities[slot].name:""; }
// HUD label keeps the P1..P4 slot tag (existing tests and players rely on it)
// and adds the fixed name: "P1 (June)".
inline std::string playerLabel(unsigned slot) {
 if(slot>=4) return "";
 return std::string("P")+std::to_string(slot+1)+" ("+kPlayerIdentities[slot].name+")";
}
inline bool validPlayerIdentities() {
 for(unsigned i=0;i<4;i++) {
  const auto& p=kPlayerIdentities[i];
  if(!p.name || !*p.name || !p.blurb || !*p.blurb) return false;
  if(p.r<0 || p.r>1 || p.g<0 || p.g>1 || p.b<0 || p.b>1) return false;
  for(unsigned j=i+1;j<4;j++) if(std::string(p.name)==kPlayerIdentities[j].name) return false;
 }
 return true;
}
}
