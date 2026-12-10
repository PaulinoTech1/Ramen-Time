#include "gameplay/world.h"
#include "gameplay/ajitama_lore.h"
#include "gameplay/southbridge_npcs.h"
#include "gameplay/wave2_residents.h"
#include "gameplay/worcester_npcs.h"
#include <cstdio>
#include <set>
#include <string>
using namespace ramen;
static int checks=0,fails=0;
#define CHECK(c) do{++checks; if(!(c)){++fails; std::printf("FAIL %d: %s\n",__LINE__,#c);}}while(0)
static bool emDash(const std::string& s){ return s.find("\xE2\x80\x94")!=std::string::npos; }
int main(){
 // Denominator: 9 roster + 4 Southbridge + 8 Wave2 residents, 24 lore entries.
 CHECK(kNpcCount==9); CHECK(kSouthbridgeNpcCount==4); CHECK(kWave2ResidentCount==8);
 CHECK(kAjitamaLore.size()==24u); CHECK(validAjitamaLore());
 // No duplicate rotating lines, no em dashes.
 std::set<std::string> seen;
 for(const auto& d:kNpcDefs) for(const char* l:d.lines){ CHECK(seen.insert(l).second); CHECK(!emDash(l)); }
 for(const auto& d:kSouthbridgeNpcDefs) for(const char* l:d.lines){ CHECK(seen.insert(l).second); CHECK(!emDash(l)); }
 for(const auto& d:kWave2Residents){ for(const char* l:d.lines){ CHECK(seen.insert(l).second); CHECK(!emDash(l)); }
  CHECK(!emDash(d.liberatedLine)); CHECK(!emDash(d.settledLine)); }
 // Wave2 settled line on completion: distinct per resident, told once.
 std::set<std::string> wsettled;
 for(int i=0;i<kWave2ResidentCount;i++){
  Wave2ResidentsState c;
  const std::string settled=c.talk(i,true,true);
  CHECK(wsettled.insert(settled).second);
  CHECK(settled!=std::string(kWave2Residents[static_cast<std::size_t>(i)].liberatedLine));
  CHECK(c.talk(i,true,true)!=settled);
 }
 // Lore: silent pre-loss, tiers shift, per-NPC settled coda on completion
 // distinct across all 24 (not one generic line per opinion).
 std::set<std::string> settledLines;
 int shellShock=0;
 for(const auto& e:kAjitamaLore){
  if(e.eventName==AjitamaEventName::ShellShock) shellShock++;
  CHECK(ajitamaLoreLine(e.kind,e.key,false,14,true).empty());
  const std::string base=ajitamaLoreLine(e.kind,e.key,true,0);
  const std::string mid=ajitamaLoreLine(e.kind,e.key,true,3);
  const std::string late=ajitamaLoreLine(e.kind,e.key,true,7);
  const std::string settled=ajitamaLoreLine(e.kind,e.key,true,14,true);
  CHECK(base.size()<mid.size()); CHECK(mid!=late); CHECK(settled!=late);
  CHECK(settledLines.insert(settled).second);
  CHECK(!emDash(settled));
 }
 CHECK(shellShock>=10);
 std::printf("named_npc_depth3: %d checks, %d fails\n",checks,fails);
 return fails?1:0;
}
