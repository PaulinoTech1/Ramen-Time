// Player-number representation (dots-to-numbers fix, Boss 2026-11-23).
// The overhead markers and counter-diner markers used to be slot+1 white
// dots (P12 had 12 dots), which read at 4 players and turned to clutter
// at 12. Every dot site now draws the player's NUMBER as a 7-segment
// glyph in the slot colour on a dark plate (player_number.h). This suite
// pins the mapping and the no-dot remainder at all three changed sites:
// both player-model builders (world + boss fight) and the counter.
// The number is decoded from the segment GEOMETRY alone (the digit shape
// carries the identity; colour is secondary, checked separately), so a
// colour-blind reader and this test agree on the player.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "gameplay/camera.h"
#include "gameplay/environment.h"
#include "gameplay/models.h"
#include "gameplay/player_number.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"player_number assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
float centreX(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minX+b.maxX)/2; }
float centreY(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minY+b.maxY)/2; }
float centreZ(const Mesh& mesh) { const auto b=meshBounds(mesh); return (b.minZ+b.maxZ)/2; }
float widthX(const Mesh& mesh) { const auto b=meshBounds(mesh); return b.maxX-b.minX; }
float minY(const Mesh& mesh) { return meshBounds(mesh).minY; }
float maxY(const Mesh& mesh) { return meshBounds(mesh).maxY; }
Player alivePlayer(int i=0) {
 Player p; p.present=true; p.connected=true; p.x=0; p.z=3.5f; p.health=100; p.facingX=0; p.facingZ=-1; (void)i; return p;
}
// Segment centres (dx, dy) from a digit centre, in the T, UR, LR, B, LL, UL, M order.
constexpr float kSegDX[7]={0.f,.08f,.08f,0.f,-.08f,-.08f,0.f};
constexpr float kSegDY[7]={.10f,.05f,-.05f,-.10f,-.05f,.05f,0.f};
int maskToDigit(int mask) {
 switch(mask) {
  case 0x3F: return 0; case 0x06: return 1; case 0x5B: return 2; case 0x4F: return 3;
  case 0x66: return 4; case 0x6D: return 5; case 0x7D: return 6; case 0x07: return 7;
  case 0x7F: return 8; case 0x6F: return 9; default: return -1;
 }
}
// Decode the glyph in parts[first .. first+count) centred at (cx, cy).
// The plate is parts[first] and is excluded from the segment scan (its
// centre coincides with the middle segment's). Geometry only unless
// matchColor is set, in which case a segment must also carry the colour.
int decodeGlyph(const Model& m,std::size_t first,int count,float cx,float cy,float r,float g,float b,bool matchColor) {
 const auto& plate=m.parts[first];
 const bool two=near(widthX(plate.mesh),.48f,0.01f);
 int value=0;
 for(int k=0;k<(two?2:1);k++) {
  const float cellX=two?cx+(k==0?-.11f:.11f):cx;
  int mask=0;
  for(int s=0;s<7;s++) {
   for(int n=1;n<count;n++) {
    const auto& part=m.parts[first+static_cast<std::size_t>(n)];
    if(near(centreX(part.mesh),cellX+kSegDX[s],0.01f) && near(centreY(part.mesh),cy+kSegDY[s],0.01f) &&
       (!matchColor || (part.r==r && part.g==g && part.b==b))) { mask|=1<<s; break; }
   }
  }
  const int d=maskToDigit(mask);
  if(d<0) return -1;
  value=value*10+d;
 }
 return value;
}
bool meshesIdentical(const Mesh& a,const Mesh& b) {
 if(a.vertices.size()!=b.vertices.size()) return false;
 for(std::size_t i=0;i<a.vertices.size();i++) {
  const auto& x=a.vertices[i]; const auto& y=b.vertices[i];
  if(x.x!=y.x || x.y!=y.y || x.z!=y.z || x.nx!=y.nx || x.ny!=y.ny || x.nz!=y.nz || x.u!=y.u || x.v!=y.v) return false;
 }
 return true;
}
bool modelIdentical(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) if(!meshesIdentical(a.parts[i].mesh,b.parts[i].mesh)) return false;
 return true;
}
bool noWhiteInBand(const Model& m,float lo=1.73f,float hi=2.00f) {
 for(const auto& part:m.parts)
  if(centreY(part.mesh)>=lo && centreY(part.mesh)<=hi && part.r==1.f && part.g==1.f && part.b==1.f) return false;
 return true;
}
} // namespace
int main() {
 // --- Helper unit: part counts, clamping, plate and segment geometry ---
 {
  static constexpr int parts[12]={3,6,6,5,6,7,4,8,7,9,5,8};
  for(int n=1;n<=12;n++) require(playerNumberPartCount(n)==parts[n-1],"playerNumberPartCount matches the digit's segment count plus its plate");
  require(playerNumberPartCount(0)==parts[0],"a number below 1 clamps to 1");
  require(playerNumberPartCount(13)==parts[11],"a number above 12 clamps to 12");
  Model m;
  appendPlayerNumber(m,2.f,1.85f,-1.f,1,.2f,.68f,.95f);
  require(m.parts.size()==3,"a bare \"1\" glyph is a plate plus 2 segments");
  const auto& plate=m.parts[0];
  require(plate.r==.12f && plate.g==.12f && plate.b==.12f,"the plate is dark for contrast");
  require(near(centreX(plate.mesh),2.f) && near(centreY(plate.mesh),1.85f) && near(centreZ(plate.mesh),-1.f),"the plate centers on the caller's point");
  require(near(widthX(plate.mesh),.26f,0.01f),"a one-digit plate is 0.26 wide");
  require(near(maxY(plate.mesh)-minY(plate.mesh),.30f,0.01f),"the plate is 0.30 tall");
  require(m.parts[1].r==.2f && near(m.parts[1].g,.68f) && near(m.parts[1].b,.95f),"the digits carry the caller's colour");
  require(near(centreZ(m.parts[1].mesh),-1.f+.01f),"the digits sit in front of the plate");
  // "1" is two vertical segments: upper-right at (+.08, 1.90), lower-right at (+.08, 1.80).
  require(near(centreX(m.parts[1].mesh),2.f+.08f) && near(centreY(m.parts[1].mesh),1.90f),"the upper-right segment sits at the digit's top right");
  require(near(centreX(m.parts[2].mesh),2.f+.08f) && near(centreY(m.parts[2].mesh),1.80f),"the lower-right segment sits at the digit's bottom right");
  Model m12;
  appendPlayerNumber(m12,0.f,1.85f,0.f,12,.6f,.9f,.25f);
  require(m12.parts.size()==8,"a bare \"12\" glyph is a plate plus 7 segments");
  require(near(widthX(m12.parts[0].mesh),.48f,0.01f),"a two-digit plate is 0.48 wide");
  require(decodeGlyph(m12,0,8,0.f,1.85f,.6f,.9f,.25f,false)==12,"a bare \"12\" decodes from geometry alone");
  // Every digit's segment set, decoded from geometry alone.
  static constexpr int masks[10]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
  for(int d=0;d<10;d++) {
   Model md;
   appendPlayerNumber(md,0.f,1.85f,0.f,d==0?10:d,1.f,1.f,1.f);
   const int count=playerNumberPartCount(d==0?10:d);
   const int got=decodeGlyph(md,0,count,0.f,1.85f,1.f,1.f,1.f,false);
   require(got==(d==0?10:d),"every digit decodes from its segment geometry");
   int segs=0; for(int s=0;s<7;s++) if((masks[d]>>s)&1) ++segs;
   // Digit 0 is exercised as the ones digit of "10": 2 + 6 segments.
   require(count==(d==0?1+2+6:1+segs),"the part count is the plate plus the number's segments");
   if(d==8) {
    float lo=10.f, hi=-10.f;
    for(int n=1;n<count;n++) { lo=std::min(lo,minY(md.parts[static_cast<std::size_t>(n)].mesh)); hi=std::max(hi,maxY(md.parts[static_cast<std::size_t>(n)].mesh)); }
    require(near(hi-lo,.24f,0.01f),"a full digit spans 0.24 tall including its thickness");
   }
  }
 }
 // --- Overhead, both builders, all 12 slots, fight + exploration ---
 {
  for(int i=0;i<12;i++) {
   float r,g,b; playerColor(i,r,g,b);
   for(bool fight:{true,false}) {
    const auto m=buildPlayerModel(i,alivePlayer(),0,fight);
    const std::size_t first=fight?15:12;
    require(m.parts.size()==static_cast<std::size_t>((fight?15:12)+playerNumberPartCount(i+1)),"the anime model carries the number glyph");
    require(decodeGlyph(m,first,playerNumberPartCount(i+1),0.f,1.85f,r,g,b,false)==i+1,"the anime number decodes from geometry alone");
    require(decodeGlyph(m,first,playerNumberPartCount(i+1),0.f,1.85f,r,g,b,true)==i+1,"the anime number digits carry the player colour");
    require(m.parts[first].r==.12f,"the anime number plate is dark");
    require(near(centreY(m.parts[first].mesh),1.85f,0.01f),"the anime number sits at the authored height");
    require(noWhiteInBand(m),"no white dot remains above an anime player's head");
    const auto l=buildLegacyPlayerModel(i,alivePlayer(),0,fight);
    const std::size_t lfirst=fight?14:11;
    require(l.parts.size()==static_cast<std::size_t>((fight?14:11)+playerNumberPartCount(i+1)),"the legacy model carries the number glyph");
    require(decodeGlyph(l,lfirst,playerNumberPartCount(i+1),0.f,1.85f,r,g,b,false)==i+1,"the legacy number decodes from geometry alone");
    require(decodeGlyph(l,lfirst,playerNumberPartCount(i+1),0.f,1.85f,r,g,b,true)==i+1,"the legacy number digits carry the player colour");
    require(noWhiteInBand(l),"no white dot remains above a legacy player's head");
   }
  }
  // Two-digit numbers are centred on the player, and the digits clear
  // the health bar even for the tall variants (Theo, Noor, Ciel).
  for(int i=9;i<12;i++) {
   const auto m=buildPlayerModel(i,alivePlayer(),0,true);
   require(near(centreX(m.parts[15].mesh),0.f,0.01f),"a two-digit plate centers on the player");
   float lowest=10.f;
   for(int n=1;n<playerNumberPartCount(i+1);n++) lowest=std::min(lowest,minY(m.parts[15+static_cast<std::size_t>(n)].mesh));
   require(lowest>maxY(m.parts[12].mesh),"the digits clear the health bar top");
  }
  for(int i:{1,4,8}) {
   const auto m=buildPlayerModel(i,alivePlayer(),0,true);
   float lowest=10.f;
   for(int n=1;n<playerNumberPartCount(i+1);n++) lowest=std::min(lowest,minY(m.parts[15+static_cast<std::size_t>(n)].mesh));
   require(lowest>maxY(m.parts[12].mesh),"a tall variant's digits clear its lifted health bar");
  }
 }
 // --- Counter: every seat, lone and full, with join/leave/rejoin ---
 {
  Restaurant r;
  for(int i=0;i<12;i++) {
   float pr,pg,pb; playerColor(i,pr,pg,pb);
   const auto lone=buildCounterModel(r,1u<<static_cast<unsigned>(i));
   require(decodeGlyph(lone,15,playerNumberPartCount(i+1),kCounterSeatX[static_cast<std::size_t>(i)],1.85f,pr,pg,pb,false)==i+1,"a lone diner's number decodes from geometry alone");
   require(decodeGlyph(lone,15,playerNumberPartCount(i+1),kCounterSeatX[static_cast<std::size_t>(i)],1.85f,pr,pg,pb,true)==i+1,"a lone diner's digits carry the diner colour");
   require(near(centreY(lone.parts[15].mesh),1.85f,0.01f),"a lone diner's number sits at the authored height, no tiers");
   require(noWhiteInBand(lone),"no white dot remains above a lone diner");
  }
  // Join one by one: every joined diner's number still decodes.
  unsigned presence=0;
  for(int i=0;i<12;i++) {
   presence|=(1u<<static_cast<unsigned>(i));
   const auto m=buildCounterModel(r,presence);
   std::size_t at=11;
   for(int j=0;j<=i;j++) {
    float pr,pg,pb; playerColor(j,pr,pg,pb);
    require(decodeGlyph(m,at+4,playerNumberPartCount(j+1),kCounterSeatX[static_cast<std::size_t>(j)],1.85f,pr,pg,pb,false)==j+1,"a joining diner's number still decodes");
    at+=static_cast<std::size_t>(6+playerNumberPartCount(j+1));
   }
  }
  // Leave all but P12, then P1 rejoins: the survivors keep their numbers.
  {
   const auto m=buildCounterModel(r,1u<<11);
   float pr,pg,pb; playerColor(11,pr,pg,pb);
   require(decodeGlyph(m,15,playerNumberPartCount(12),kCounterSeatX[11],1.85f,pr,pg,pb,false)==12,"P12 keeps \"12\" after everyone else leaves");
   const auto m2=buildCounterModel(r,(1u<<11)|(1u<<0));
   float q0,q1,q2; playerColor(0,q0,q1,q2);
   require(decodeGlyph(m2,15,playerNumberPartCount(1),kCounterSeatX[0],1.85f,q0,q1,q2,false)==1,"P1 rejoins as \"1\"");
   require(decodeGlyph(m2,15+static_cast<std::size_t>(6+playerNumberPartCount(1)),playerNumberPartCount(12),kCounterSeatX[11],1.85f,pr,pg,pb,false)==12,"P12 is still \"12\" after P1 rejoins");
  }
  // Fullness and tray parts do not disturb the glyph: a fed, half-full
  // diner's number still decodes, and the fill sits after the glyph.
  {
   auto fed=r; fed.diners[11].fullness=50; fed.diners[11].tray[0]=1;
   const auto m=buildCounterModel(fed,1u<<11);
   float pr,pg,pb; playerColor(11,pr,pg,pb);
   require(decodeGlyph(m,15,playerNumberPartCount(12),kCounterSeatX[11],1.85f,pr,pg,pb,false)==12,"a fed diner's number still decodes");
   require(m.parts.size()==static_cast<std::size_t>(11+6+playerNumberPartCount(12)+1),"a fed diner adds one tray part after the glyph");
  }
 }
 // --- Mid-fight state does not disturb the number; disconnect does not dim it ---
 {
  auto p=alivePlayer(); p.poisonDoses=2; p.charging=true; p.chargeTime=.5f; p.dodgeTime=5; p.dodgeX=1; p.dodgeZ=0;
  const auto m=buildPlayerModel(0,p,0,true);
  float r,g,b; playerColor(0,r,g,b);
  require(decodeGlyph(m,15,playerNumberPartCount(1),0.f,1.85f,r,g,b,false)==1,"the number still decodes mid-fight with status parts present");
  auto q=alivePlayer(); q.connected=false;
  const auto dm=buildPlayerModel(0,q,0,true);
  require(near(dm.parts[0].r,.2f*.35f,0.01f),"a disconnected player's body dims");
  require(decodeGlyph(dm,15,playerNumberPartCount(1),0.f,1.85f,r,g,b,true)==1,"a disconnected player's number stays undimmed, like the old markers");
  require(modelIdentical(m,buildPlayerModel(0,p,0,true)),"the number build is deterministic");
 }
 // --- Downed players carry no number ---
 {
  auto p=alivePlayer(); p.health=0;
  const auto m=buildPlayerModel(0,p,0,true);
  require(m.parts.size()==5,"a downed player is still the 5-part model");
  require(noWhiteInBand(m),"a downed player has no number glyph at head height");
 }
 // --- Digits cannot overlap at the enforced separation ---
 {
  // Two-digit glyphs are the widest case: digit centres pitch 0.22 apart
  // and each digit spans 0.10 half-width (segment offset 0.08 + half-width
  // 0.02), so the glyph spans x ±0.21 and two glyphs overlap in screen x
  // only when |dx| < 0.42. Vertically the digits span y ±0.12 at depth
  // ±0.0225, and the oblique projection (tiltY 0.8, tiltZ 0.55) puts two
  // glyphs in the same screen band only when |dz| < 0.3941. The largest
  // squared distance at which both hold is 0.3317, below the 0.64^2 =
  // 0.4096 the separation rule enforces in every fight — so two digits
  // can never overlap (device finding 2026-11-24, Kettle Warden P10/P12).
  // The dark plates can still touch in a thin diagonal wedge; plates are
  // one colour, so no identity is lost there.
  const float digitHalfX=kPlayerNumberPitch/2+.08f+.02f;
  const float digitHalfY=.10f+.02f;
  const auto frame=gameplayCameraFrame();
  const float screenHalfY=digitHalfY*frame.tiltY+kPlayerNumberDigitHZ*frame.tiltZ;
  const float maxDx=2*digitHalfX, maxDz=2*screenHalfY/frame.tiltZ;
  require(near(digitHalfX,.21f),"the widest two-digit glyph spans x ±0.21");
  require(near(maxDz,.3941f,0.001f),"two glyphs share a screen band only when |dz| < 0.3941");
  require(maxDx*maxDx+maxDz*maxDz<.4096f,"the digit-overlap region lies inside the 0.64 separation: digits can never overlap in a fight");
 }
 std::cout<<"player_number tests: "<<checks<<" checks passed\n";
}
