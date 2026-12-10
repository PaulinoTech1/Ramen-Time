// Boss roster depth pass 3: bosses as people, party-true voice.
// Every boss intro/outro must acknowledge a party instead of addressing
// one cook, solo lines stay byte-identical, and the chef at the counter
// must see the party standing there. Wipe/phase/sparring/chef-victory
// lines are backlog PR territory and are not duplicated here.
#include <iostream>
#include <set>
#include <string>
#include "gameplay/boss_dialogue.h"
#include "gameplay/boss_shops.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static unsigned maskForCount(int n) { return n>=12?4095u:((1u<<n)-1u); }
int main() {
 std::set<std::string> partyIntros,partyOutros;
 for(int i=0;i<kBossCount;i++) {
  const auto id=static_cast<BossId>(i);
  const std::string soloIn=bossIntroFor(id,makePartyView(1u));
  const std::string soloOut=bossOutroFor(id,makePartyView(1u));
  require(soloIn==bossIntroLine(id),"solo intro byte-identical");
  require(soloOut==bossOutroLine(id),"solo outro byte-identical");
  for(int n:{2,4,12}) {
   const auto view=makePartyView(maskForCount(n));
   const std::string in=bossIntroFor(id,view);
   const std::string out=bossOutroFor(id,view);
   require(in!=soloIn,"party intro differs from solo");
   require(out!=soloOut,"party outro differs from solo");
   require(!has(in,"{")&&!has(out,"{"),"no unrendered party token");
   require(in.rfind(std::string(bossDef(id)->displayName)+":",0)==0,"party intro speaker prefix");
   require(out.rfind(std::string(bossDef(id)->displayName)+":",0)==0,"party outro speaker prefix");
   require(!has(in,"number one")&&!has(out,"number one"),"no number-one claim in party lines");
   require(!has(in,"\xE2\x80\x94")&&!has(out,"\xE2\x80\x94"),"no em dash in party lines");
   if(n==4) { partyIntros.insert(in); partyOutros.insert(out); }
  }
  // Chef sees the party; one signature bowl stays one bowl.
  const std::string armSolo=bossShopOrderArmLine(id,true,1);
  const std::string armParty=bossShopOrderArmLine(id,true,4);
  require(armSolo==bossShopOrderArmLine(id,true),"solo chef arm unchanged");
  require(armParty!=armSolo,"party chef arm differs");
  require(has(armParty,"four of you"),"chef acknowledges party count");
  require(has(armParty,bossShopSpec(id).signatureBowl),"chef arm names signature bowl");
  const std::string armHidden=bossShopOrderArmLine(id,false,4);
  require(!has(armHidden,bossShopSpec(id).chefName),"undiscovered chef name hidden");
  require(!has(armHidden,bossShopSpec(id).shopName),"undiscovered shop name hidden");
 }
 require(static_cast<int>(partyIntros.size())==kBossCount,"party intros distinct per boss");
 require(static_cast<int>(partyOutros.size())==kBossCount,"party outros distinct per boss");
 // Geno canon: full title at both Geno counters, in the arm line.
 require(has(bossShopOrderArmLine(BossId::GoldenChicken,true,4),
   "Geno, Tenka Manmen no Hasha"),"Geno full title at Kuru Kuru counter");
 require(has(bossShopOrderArmLine(BossId::SusanoChicken,true,4),
   "Geno, Tenka Manmen no Hasha"),"Geno full title at Fifth Bowl counter");
 std::cout<<"boss_depth3 "<<checks<<" checks pass\n";
 return 0;
}
