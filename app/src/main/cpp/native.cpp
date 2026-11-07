#include <jni.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include "gameplay/simulation.h"
#include "gameplay/arena.h"
#include <array>
#include <mutex>
#include "gameplay/checkpoint.h"
#include "gameplay/opening.h"
#include "gameplay/session.h"
#include "gameplay/egg_scatter.h"
#include "gameplay/farewell.h"
namespace {
ramen::Simulation simulation;
ramen::Arena makeArena() { return ramen::makeOpeningFight(); }
// Phase 9: one Session owns opening -> fight -> ramen counter flow (gameplay/session.h); guarded by arenaMutex.
ramen::Session session;
ramen::Profiler profiler; // Off by default, diagnostic-only, guarded by arenaMutex.
ramen::Arena& arena=session.arena;
std::mutex arenaMutex;
ramen::MarketOpening& opening=session.opening; // Phase 8: Worcester Public Market opening precedes the fight
ramen::Restaurant& meal=session.meal;        // Phase 9: ramen counter, food tray, hunger
ramen::ProfileScenario profileScenario(unsigned presence) {
 if(session.fortuneBlocking()) return ramen::ProfileScenario::Opening;
 if(!session.opening.fightReady()) return ramen::ProfileScenario::Opening;
 if(session.world.exploring) return ramen::ProfileScenario::Streaming;
 if(session.meal.counterOpen) return ramen::ProfileScenario::Counter;
 int players=0; for(unsigned i=0;i<4;i++) if((presence&(1u<<i))!=0) ++players;
 if(players==4 && !ramen::fightOver(session.arena)) return ramen::ProfileScenario::GoldenChickenFour;
 if(session.outdoors() && session.weather.raining()) return ramen::ProfileScenario::Rain;
 return players==4?ramen::ProfileScenario::FourPlayer:ramen::ProfileScenario::Courtyard;
}
GLuint program{},vao{},vbo{},rainVao{},rainVbo{};
GLint tint{};
float aspect=1;
GLuint shader(GLenum type,const char* source) {
 GLuint s=glCreateShader(type); glShaderSource(s,1,&source,nullptr); glCompileShader(s);
 GLint ok=0; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
 if(!ok) { char message[1024]; glGetShaderInfoLog(s,1024,nullptr,message); __android_log_print(ANDROID_LOG_ERROR,"RamenTime","%s",message); glDeleteShader(s); return 0; }
 return s;
}
// Fixed oblique camera: world units in a bounded 16 by 12 metre arena.
void box(float x,float y,float z,float sx,float sy,float sz,float r,float g,float b) {
// The camera frame (M5): the renderer's oblique projection, parameterized.
// At the gameplay frame this reproduces the original constants exactly
// (pan 0, tilt .8/.55, offset -1.6, zoom 1); a cinematic frame pans,
// zooms, and tilts around that baseline. Set once per rendered frame
// from session.camera.frame().
ramen::CameraFrame currentCameraFrame{ramen::gameplayCameraFrame()};
 constexpr int faces[]={0,1,2,0,2,3,4,6,5,4,7,6,0,4,5,0,5,1,3,2,6,3,6,7,1,5,6,1,6,2,0,3,7,0,7,4};
 const float corners[8][3]={{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
 std::array<float,144> vertices{};
 for(int i=0;i<36;++i) {
  const auto& c=corners[faces[i]];
  float wx=x+c[0]*sx,wy=y+c[1]*sy,wz=z+c[2]*sz;
  const float halfZ=std::max(6.4f,9.f/aspect)/currentCameraFrame.zoom;
  vertices[i*4]=(wx-currentCameraFrame.panX)/(halfZ*aspect); vertices[i*4+1]=(wy*currentCameraFrame.tiltY-(wz-currentCameraFrame.panZ)*currentCameraFrame.tiltZ+currentCameraFrame.offsetY)/halfZ;
  vertices[i*4+2]=(-(wz-currentCameraFrame.panZ)*currentCameraFrame.tiltY-wy*currentCameraFrame.tiltZ)/20;
  constexpr float shades[]={.7f,.85f,.6f,1.f,.75f,.65f};
  vertices[i*4+3]=shades[i/6];
 }
 glUniform3f(tint,r,g,b); glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(vertices),vertices.data()); glDrawArrays(GL_TRIANGLES,0,36);
}
// One bounded geometry batch; decorative eggs never enter physics or inventory pools.
std::array<float,ramen::kDecorativeEggs*144> eggVertices{};
void drawEggScatter(float progress) {
 constexpr int faces[]={0,1,2,0,2,3,4,6,5,4,7,6,0,4,5,0,5,1,3,2,6,3,6,7,1,5,6,1,6,2,0,3,7,0,7,4};
 constexpr float corners[8][3]={{-1,-1,-1},{1,-1,-1},{1,1,-1},{-1,1,-1},{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}};
 const float halfZ=std::max(6.4f,9.f/aspect);
 for(int egg=0;egg<ramen::kDecorativeEggs;egg++) {
  const auto e=ramen::scatterEgg(egg,progress);
  for(int v=0;v<36;v++) { const auto& c=corners[faces[v]]; const float x=e.x+c[0]*.07f,y=e.y+c[1]*.11f,z=e.z+c[2]*.07f;
   const int j=egg*144+v*4; eggVertices[j]=x/(halfZ*aspect); eggVertices[j+1]=(y*.8f-z*.55f-1.6f)/halfZ; eggVertices[j+2]=(-z*.8f-y*.55f)/20; eggVertices[j+3]=v<12?.85f:.7f;
  }
 }
 glUniform3f(tint,.98f,.91f,.74f); glBufferSubData(GL_ARRAY_BUFFER,0,sizeof(eggVertices),eggVertices.data()); glDrawArrays(GL_TRIANGLES,0,ramen::kDecorativeEggs*36);
}
// Original placeholder market geometry; not a reconstruction of the real market.
void drawMarketHall() {
 box(0,-.22f,0,8,.2f,6,.25f,.27f,.29f);
 const float wet=static_cast<float>(session.localWeather().wetness)/1000.f;
 if(wet>0.f) {
  // Exposed courtyard darkens and retains simple sheen while drying; no reflections.
  box(0,-.015f,2.25f,8,.004f,3.75f,.25f-.08f*wet,.27f-.06f*wet,.29f-.03f*wet);
  for(int i=0;i<3;i++) box(-5.f+5.f*float(i),.035f,1.5f+float(i),.55f*wet,.003f,.16f*wet,.23f,.31f,.39f);
 }
 for(int x=-7;x<8;x+=2) for(int z=-5;z<6;z+=2) if(((x+z)/2)%2==0) {
  const float tileWet=session.localWeather().surfaceWetness(float(x),float(z));
  box(float(x),0,float(z),.98f,.015f,.98f,.31f-.1f*tileWet,.32f-.08f*tileWet,.33f-.04f*tileWet);
 }
 box(0,.6f,-5.8f,8,.65f,.15f,.19f,.25f,.29f);
 for(int x=-6;x<=6;x+=4) {
  box(float(x),.65f,-5,1.6f,.65f,.6f,.28f,.15f,.09f);
  box(float(x),1.35f,-5,1.7f,.08f,.7f,.8f,.62f,.35f);
  box(float(x),2.6f,-5.4f,1.5f,.3f,.12f,.55f,.12f,.1f);
  box(float(x),3.5f,-5.3f,.16f,.25f,.16f,1,.72f,.3f);
 }
}
// The woman and fallen ramen exist only during this one main-story encounter.
void drawFortune() {
 drawMarketHall();
 const auto& f=session.fortune;
 const float throwProgress=f.page==0?std::clamp(static_cast<float>(f.lineTicks)/static_cast<float>(ramen::kOpeningMinLineTicks),0.f,1.f):1.f;
 const float departure=f.page==2?std::min(3.f,static_cast<float>(f.lineTicks)*.04f):0.f;
 box(0,.04f,-1.4f,1.8f,.02f,1.1f,.44f,.4f,.32f);
 box(1.f+departure,.8f,-2.3f,.3f,.6f,.25f,.42f,.24f,.55f);
 box(1.f+departure,1.6f,-2.3f,.22f,.22f,.22f,.8f,.65f,.53f);
 box(.6f+departure,1.05f,-2.1f,.28f,.1f,.22f,.68f,.22f,.12f);
 for(int i=0;i<12;i++) {
  const float x=(static_cast<float>(i%4)-1.5f)*.65f*throwProgress;
  const float z=-1.4f+(static_cast<float>(i/4)-1.f)*.45f*throwProgress;
  box(x,.1f+(1.f-throwProgress)*.9f,z,.15f,.025f,.035f,.95f,.76f,.36f);
 }
}
void drawEggPiles(float fill) {
 for(int i=0;i<ramen::Arena::kSupplyCount;i++) {
  float sx=ramen::Arena::supplyX(i),sz=ramen::Arena::supplyZ(i);
  if(i>=4) box(sx,.03f,sz,.85f,.035f,.8f,.55f,.45f,.22f);
  for(int egg=0;egg<6;egg++) if(float(egg)<fill*6) box(sx+(float(egg%3)-1)*.28f,.22f+float(egg/3)*.16f,sz+(egg/3==0?-.18f:.18f),.1f,.14f,.1f,.97f,.91f,.72f);
 }
}
// Phase 8 opening scene: fictional ramen counter, the forced four-ajitama order, then the Golden Chicken drops in.
void drawOpening(const ramen::MarketOpening& o,unsigned presence) {
 if(o.walking()) {
  const bool inside=o.stage==ramen::OpeningStage::InsideMarket;
  if(inside) drawMarketHall(); else {
   box(0,0,0,7,.03f,5,.26f,.29f,.31f); box(0,.04f,2,7,.04f,1,.55f,.55f,.51f);
   box(-4,1.5f,-4.4f,2.7f,1.5f,.35f,.5f,.25f,.14f); box(4,1.5f,-4.4f,2.7f,1.5f,.35f,.5f,.25f,.14f);
   box(0,3.1f,-4.4f,6.7f,.25f,.4f,.76f,.58f,.32f); box(0,.05f,-3.5f,1.15f,.04f,.4f,.3f,.78f,.8f);
   for(int k=-3;k<=3;k++) box(float(k)*2,.08f,3,.6f,.02f,.05f,1,.85f,.45f);
  }
  if(inside) {
   box(0,.55f,-3.6f,2.6f,.55f,.4f,.36f,.2f,.11f); box(0,1.13f,-3.6f,2.75f,.05f,.48f,.82f,.66f,.42f);
   box(0,1.5f,-4.2f,.24f,.6f,.2f,.92f,.87f,.75f);
   for(float tx:{-4.f,4.f}) for(float tz:{-1.f,1.f}) { box(tx,.5f,tz,.75f,.08f,.5f,.62f,.4f,.22f); box(tx,.22f,tz,.12f,.22f,.12f,.3f,.22f,.15f); }
   box(0,.04f,4.4f,1.2f,.025f,.2f,.3f,.78f,.8f);
  }
  constexpr float c[4][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f}};
  for(unsigned i=0;i<4;i++) if(presence&(1u<<i)) {
   const auto& p=o.walkers[i]; box(p.x,.6f,p.z,.23f,.5f,.23f,c[i][0],c[i][1],c[i][2]); box(p.x,1.25f,p.z,.2f,.2f,.2f,.85f,.72f,.56f);
   for(unsigned n=0;n<=i;n++) box(p.x+(float(n)-float(i)/2)*.14f,1.65f,p.z,.04f,.06f,.04f,1,1,1);
  }
  return;
 }
 drawMarketHall();
 const float progress=o.entranceProgress();
 box(0,.55f,-3.6f,2.6f,.55f,.4f,.36f,.2f,.11f); box(0,1.13f,-3.6f,2.75f,.05f,.48f,.82f,.66f,.42f);
 box(0,2.25f,-4.15f,1.6f,.25f,.06f,.75f,.14f,.1f);
 box(0,.95f,-4.25f,.3f,.55f,.25f,.92f,.92f,.9f); box(0,1.72f,-4.25f,.22f,.22f,.22f,.85f,.7f,.55f); box(0,2.04f,-4.25f,.25f,.12f,.25f,1,1,1);
 box(0,1.27f,-3.45f,.38f,.1f,.32f,.65f,.15f,.1f);
 for(int k=0;k<o.ajitama;k++) {
  float ex=-.24f+.16f*float(k),ey=1.42f,ez=-3.45f;
  if(progress>.66f) { const float s=(progress-.66f)/.34f,a=float(k)*1.57f+.8f; ex+=std::cos(a)*5*s; ez+=std::sin(a)*2*s+4*s; ey=std::max(.15f,1.42f+2*s-3.3f*s*s); }
  box(ex,ey,ez,.08f,.07f,.08f,1,.78f,.25f);
 }
 constexpr float colors[4][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f}};
 const float retreat=std::clamp((progress-.2f)/.5f,0.f,1.f);
 for(int i=0;i<4;i++) {
  if((presence&(1u<<i))==0) continue;
  const auto& c=colors[i]; const float qx=-1.8f+1.2f*float(i),qz=-2.3f;
  const float x=qx+(ramen::Arena::pad(i)-qx)*retreat,z=qz+(3.5f-qz)*retreat;
  box(x,.65f,z,.27f,.5f,.25f,c[0],c[1],c[2]); box(x,1.3f,z,.23f,.22f,.23f,.85f,.72f,.56f);
  box(x-.16f,.18f,z,.1f,.18f,.18f,.1f,.13f,.18f); box(x+.16f,.18f,z,.1f,.18f,.18f,.1f,.13f,.18f);
  for(int n=0;n<=i;n++) box(x+(float(n)-float(i)/2)*.15f,1.85f,z,.045f,.07f,.045f,1,1,1);
 }
 if(progress>.33f) {
  const float d=std::min(1.f,(progress-.33f)/.34f),h=5.5f*(1-d)*(1-d);
  constexpr float x=0,z=-2;
  box(x,1+h,z,.72f,.8f,.65f,.85f,.56f,.12f); box(x,2+h,z+.2f,.37f,.45f,.37f,1,.78f,.23f); box(x,1.9f+h,z+.75f,.2f,.13f,.3f,1,.32f,.1f);
  box(x-.24f,2.18f+h,z+.57f,.065f,.075f,.06f,.03f,.03f,.03f); box(x+.24f,2.18f+h,z+.57f,.065f,.075f,.06f,.03f,.03f,.03f); box(x,2.55f+h,z+.2f,.1f,.16f,.23f,.8f,.1f,.07f);
  const float flap=std::sin(progress*60)*.4f*(1-d);
  box(x-1.25f,1.2f+h+flap,z,.3f,.1f,.4f,.95f,.68f,.2f); box(x+1.25f,1.2f+h+flap,z,.3f,.1f,.4f,.95f,.68f,.2f);
 }
 if(progress>.66f) { drawEggScatter((progress-.66f)/.34f); drawEggPiles((progress-.66f)/.34f); }
}
// Phase 9 ramen counter (fictional STEAM LANTERN RAMEN COUNTER): party at the counter, trays and fullness bars.
void drawCustomer() {
 // The single quest cat now uses persistent Phase 11 state; customer story owns its beats.
 const auto& n=session.story;
 if(n.visits==0) return;
 box(4.1f,.65f,-2.8f,.28f,.5f,.25f,.38f,.4f,.43f);
 box(4.1f,1.3f,-2.8f,.23f,.22f,.23f,.78f,.64f,.5f);
 box(4.1f,1.1f,-3.5f,.65f,.05f,.4f,.42f,.28f,.16f);
 box(4.1f,1.22f,-3.5f,.18f,.08f,.18f,.8f,.78f,.68f);
 if(n.catPresent()) {
  const float dx=session.cat.offsetX(session.catWeather(),n.active),dz=session.cat.offsetZ(session.catWeather(),n.active);
  box(4.7f,2.4f,-2.9f,.9f,.04f,.65f,.25f,.3f,.32f); // fictional warm-tile shelter canopy
  box(4.8f+dx,.23f,-2.7f+dz,.32f,.19f,.16f,.5f,.48f,.43f);
  box(4.55f+dx,.45f,-2.7f+dz,.15f,.15f,.15f,.55f,.52f,.47f);
  box(4.5f+dx,.64f,-2.8f+dz,.06f,.09f,.06f,.55f,.52f,.47f);
  box(4.5f+dx,.64f,-2.6f+dz,.06f,.09f,.06f,.55f,.52f,.47f);
  if(n.stage>=5) box(4.5f,.06f,-2.1f,.18f,.05f,.18f,.3f,.7f,.8f); // distinct fictional cat bowl
 }
}
void drawCounter(const ramen::Restaurant& r,unsigned presence) {
 drawMarketHall(); drawCustomer();
 box(0,.55f,-3.6f,2.6f,.55f,.4f,.36f,.2f,.11f); box(0,1.13f,-3.6f,2.75f,.05f,.48f,.82f,.66f,.42f);
 box(0,2.25f,-4.15f,1.6f,.25f,.06f,.75f,.14f,.1f);
 for(int k=0;k<ramen::kFoodCount;k++) box(-1.2f+.6f*float(k),2.25f,-4.08f,.22f,.12f,.02f,.95f,.9f,.75f); // menu board
 box(0,.95f,-4.25f,.3f,.55f,.25f,.92f,.92f,.9f); box(0,1.72f,-4.25f,.22f,.22f,.22f,.85f,.7f,.55f); box(0,2.04f,-4.25f,.25f,.12f,.25f,1,1,1);
 constexpr float colors[4][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f}};
 constexpr float food[ramen::kFoodCount][3]={{1,.78f,.25f},{.45f,.25f,.12f},{.9f,.55f,.2f},{.92f,.88f,.75f},{.55f,.75f,.35f}};
 for(int i=0;i<4;i++) {
  if((presence&(1u<<i))==0) continue;
  const auto& c=colors[i]; const auto& d=r.diners[static_cast<std::size_t>(i)]; const float x=-1.8f+1.2f*float(i),z=-2.3f;
  box(x,.65f,z,.27f,.5f,.25f,c[0],c[1],c[2]); box(x,1.3f,z,.23f,.22f,.23f,.85f,.72f,.56f);
  box(x-.16f,.18f,z,.1f,.18f,.18f,.1f,.13f,.18f); box(x+.16f,.18f,z,.1f,.18f,.18f,.1f,.13f,.18f);
  for(int n=0;n<=i;n++) box(x+(float(n)-float(i)/2)*.15f,1.85f,z,.045f,.07f,.045f,1,1,1);
  box(x,2.1f,z,.4f,.03f,.05f,.15f,.12f,.1f); box(x-.4f+.4f*float(d.fullness)/100.f,2.11f,z+.01f,.4f*float(d.fullness)/100.f,.035f,.055f,.95f,.6f,.15f);
  int slot=0; for(int k=0;k<ramen::kFoodCount;k++) for(int n=0;n<d.tray[static_cast<std::size_t>(k)];n++,slot++) box(x-.25f+.1f*float(slot),1.25f,-3.3f,.045f,.05f,.045f,food[k][0],food[k][1],food[k][2]);
 }
}
}
namespace {
void drawDistrict(unsigned presence) {
 const auto& world=session.world;
 const float wet=static_cast<float>(session.localWeather().wetness)/1000.f;
 box(0,-.22f,0,8,.2f,6,.27f,.28f,.29f);
 box(0,-.01f,2.25f,8,.004f,3.75f,.27f-.08f*wet,.28f-.06f*wet,.29f-.03f*wet);
 if(world.area==ramen::AreaId::Market) {
  // Original courtyard scale and customer/cat location, simplified walk-mode furniture.
  box(0,.3f,-5.8f,8,.3f,.12f,.19f,.25f,.29f);
  box(0,.55f,-3.6f,2.6f,.55f,.4f,.36f,.2f,.11f);
  box(0,1.13f,-3.6f,2.75f,.05f,.48f,.82f,.66f,.42f);
  drawCustomer();
 } else {
  // Hand-authored Green-to-Harding link; blue paving is the buried canal's trace.
  box(0,.005f,0,1.35f,.008f,5.8f,.17f,.18f,.19f);
  box(-3,.012f,0,3,.01f,.75f,.32f,.31f,.29f);
  box(2.4f,.025f,0,.07f,.012f,5.7f,.2f,.48f,.63f);
  box(2.4f,.035f,3.2f,.55f,.018f,.4f,.27f,.4f,.48f); // interpretive canal marker, NOT open water
  box(0,.018f,5.45f,1.2f,.02f,.22f,.62f,.48f,.27f); // Kelley Square direction marker
  // Bounded persistent-story actors at the fictional Copper Spoon table; no new district/interior.
  box(-3,.45f,2.2f,1.15f,.08f,.45f,.38f,.24f,.16f);
  box(-3,1.9f,2.5f,1.45f,.08f,.9f,.35f,.28f,.22f); // shelter, not snowfall/climate simulation
  for(int person=0;person<2;person++) {
   const float x=-3.55f+1.1f*static_cast<float>(person);
   box(x,.8f,2.8f,.23f,.4f,.2f,person?.6f:.2f,.28f,person?.48f:.65f);
   box(x,1.4f,2.8f,.2f,.22f,.2f,.78f,.62f,.48f);
   box(x,.59f,2.1f,.18f,.07f,.18f,.92f,.85f,.62f);
  }
  if(session.winter.progress.stage>=3) {
   const auto& cat=session.winter.stray; const float x=-3.f+cat.offsetX(session.catWeather()),z=3.1f+cat.offsetZ(session.catWeather());
   box(x,.22f,z,.24f,.18f,.15f,.6f,.55f,.45f); box(x+.2f,.43f,z,.14f,.14f,.13f,.6f,.55f,.45f);
   box(x+.15f,.6f,z,.04f,.07f,.07f,.6f,.55f,.45f); box(x+.27f,.6f,z,.04f,.07f,.07f,.6f,.55f,.45f);
  }
 }
 for(const auto& slot:world.details) for(int i=0;i<slot.count;i++) {
  const auto& p=slot.props[static_cast<std::size_t>(i)]; box(p.x,p.y,p.z,p.sx,p.sy,p.sz,p.r,p.g,p.b);
 }
 for(int id=0;id<ramen::kWorldChunks;id++) if(world.lod[static_cast<std::size_t>(id)]==ramen::WorldLod::Low) box(ramen::DistrictWorld::chunkX(id),.9f,ramen::DistrictWorld::buildingZ(id),2.1f,.9f,.7f,.35f,.26f,.22f);
 // Both street gates (west/east) when they exist; interiors have none.
 const auto& areaDef=ramen::kAreas[static_cast<std::size_t>(world.area)];
 const float gates[2]={areaDef.westGateX,areaDef.eastGateX};
 for(int gi=0;gi<2;gi++) { const auto side=gi==0?areaDef.west:areaDef.east; if(side==ramen::AreaId::Count) continue; const float gate=gates[gi]; box(gate,.025f,0,.5f,.025f,.8f,.2f,.75f,.8f); box(gate,.8f,-.9f,.08f,.8f,.08f,.2f,.75f,.8f); box(gate,.8f,.9f,.08f,.8f,.08f,.2f,.75f,.8f); }
 // Only the active area's small conversation actors are drawn.
 const bool market=world.area==ramen::AreaId::Market;
 const float npcX=market?5.f:3.f;
 const auto& npcStyle=market?ramen::kChatBubbleStyles[3]:ramen::kChatBubbleStyles[4];
 box(npcX,.7f,2,.25f,.5f,.23f,npcStyle.r,npcStyle.g,npcStyle.b); box(npcX,1.4f,2,.2f,.22f,.2f,.8f,.66f,.52f);
 box(npcX+.4f,.7f,2,.2f,.08f,.2f,.8f,.58f,.2f);
 if(market) {
  const auto& cookStyle=ramen::kChatBubbleStyles[0];
  box(0,.9f,-3.3f,.3f,.5f,.23f,cookStyle.r,cookStyle.g,cookStyle.b); box(0,1.65f,-3.3f,.22f,.22f,.22f,.8f,.66f,.52f);
  if(session.fortune.complete()) box(-5,.025f,2,.65f,.02f,.5f,.48f,.46f,.42f); // empty panel; the woman never returns
 }
 constexpr float colors[4][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f}};
 for(int i=0;i<4;i++) if((presence&(1u<<i))!=0) {
  const auto& p=world.walkers[static_cast<std::size_t>(i)]; const auto& c=colors[i];
  box(p.x,.65f,p.z,.27f,.5f,.25f,c[0],c[1],c[2]); box(p.x,1.3f,p.z,.23f,.22f,.23f,.85f,.72f,.56f);
  for(int n=0;n<=i;n++) box(p.x+(float(n)-float(i)/2)*.15f,1.85f,p.z,.045f,.07f,.045f,1,1,1);
 }
}
void drawRain() {
 if(!session.outdoors() || session.weather.particleCount()==0) return;
 const auto batch=ramen::rainBatch(session.weather,aspect);
 glBindVertexArray(rainVao); glBindBuffer(GL_ARRAY_BUFFER,rainVbo);
 glBufferSubData(GL_ARRAY_BUFFER,0,static_cast<GLsizeiptr>(batch.count*4*sizeof(float)),batch.vertices.data());
 glUniform3f(tint,.42f,.62f,.82f);
 // Keep normal occlusion, but rain streaks must not write depth over combat telegraphs.
 glDepthMask(GL_FALSE); glDrawArrays(GL_LINES,0,batch.count); glDepthMask(GL_TRUE);
 glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
}
}extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_MainActivity_initialize(JNIEnv*,jobject) {
 // Previous context resources are reclaimed with their EGL context.
 const char* vs="#version 300 es\nlayout(location=0) in vec3 p; layout(location=1) in float shade; out float brightness; void main(){brightness=shade; gl_Position=vec4(p,1.0);}";
 const char* fs="#version 300 es\nprecision mediump float; uniform vec3 tint; in float brightness; out vec4 color; void main(){color=vec4(tint*brightness,1.0);}";
 GLuint v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs);
 if(!v || !f) { if(v) glDeleteShader(v); if(f) glDeleteShader(f); return false; }
 program=glCreateProgram(); glAttachShader(program,v); glAttachShader(program,f); glLinkProgram(program); glDeleteShader(v); glDeleteShader(f);
 GLint ok; glGetProgramiv(program,GL_LINK_STATUS,&ok); if(!ok) return false;
 tint=glGetUniformLocation(program,"tint");
 glGenVertexArrays(1,&vao); glBindVertexArray(vao); glGenBuffers(1,&vbo); glBindBuffer(GL_ARRAY_BUFFER,vbo);
 glBufferData(GL_ARRAY_BUFFER,ramen::kDecorativeEggs*144*sizeof(float),nullptr,GL_DYNAMIC_DRAW);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr); glEnableVertexAttribArray(0);
 glVertexAttribPointer(1,1,GL_FLOAT,GL_FALSE,4*sizeof(float),reinterpret_cast<const void*>(3*sizeof(float))); glEnableVertexAttribArray(1); glEnable(GL_DEPTH_TEST);
 glGenVertexArrays(1,&rainVao); glBindVertexArray(rainVao); glGenBuffers(1,&rainVbo); glBindBuffer(GL_ARRAY_BUFFER,rainVbo);
 glBufferData(GL_ARRAY_BUFFER,ramen::kRainMax*8*sizeof(float),nullptr,GL_DYNAMIC_DRAW);
 glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,4*sizeof(float),nullptr); glEnableVertexAttribArray(0);
 glVertexAttribPointer(1,1,GL_FLOAT,GL_FALSE,4*sizeof(float),reinterpret_cast<const void*>(3*sizeof(float))); glEnableVertexAttribArray(1);
 glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
 return glGetError()==GL_NO_ERROR;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_MainActivity_resize(JNIEnv*,jobject,jint w,jint h) { glViewport(0,0,w,h); aspect=h>0?float(w)/float(h):1; }
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_MainActivity_frame(JNIEnv*,jobject,jfloat x,jfloat z,jboolean fire,jint steps) {
 for(int i=0;i<std::clamp(int(steps),0,6);++i) simulation.step(x,z,fire && i==0);
 glClearColor(.04f,.07f,.1f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT); glUseProgram(program); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
 box(0,-.2f,0,8,.2f,6,.22f,.25f,.28f);
 box(0,.02f,3,1,.03f,1,.8f,.7f,.4f);
 box(simulation.x,.6f,simulation.z,.3f,.6f,.3f,.2f,.65f,.9f);
 if(simulation.health>0) {
  box(0,1,-2,.8f,1,.6f,.9f,.65f,.15f); box(0,2,-2.2f,.4f,.5f,.4f,1,.75f,.2f);
  box(0,1.9f,-2.8f,.2f,.15f,.3f,1,.3f,.1f);
  box(0,3,-2,float(simulation.health)/100,.08f,.08f,.8f,.1f,.1f);
 }
 for(const auto& e:simulation.eggs) if(e.active) box(e.x,.5f+2*e.age-2*e.age*e.age,e.z,.12f,.16f,.12f,.95f,.9f,.75f);
 return simulation.inventory*1000+simulation.health;
}

extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_initialize(JNIEnv* env,jobject object) {
 return Java_com_ramentime_game_MainActivity_initialize(env,object);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_resize(JNIEnv* env,jobject object,jint w,jint h) {
 Java_com_ramentime_game_MainActivity_resize(env,object,w,h);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_resetArena(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); if(!session.fortuneBlocking()) arena=makeArena(); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_frame(JNIEnv* env,jobject,jfloatArray controls,jint presence,jint collectMask,jint steps,jfloatArray output) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(env->GetArrayLength(controls)!=40 || env->GetArrayLength(output)!=55) return;
 profiler.setScenario(profileScenario(static_cast<unsigned>(presence)&15u));
 const auto inputStart=profiler.start();
 std::array<float,40> raw{}; env->GetFloatArrayRegion(controls,0,40,raw.data());
 if(env->ExceptionCheck()) return;
 std::array<ramen::Input,4> inputs{};
 for(int i=0;i<4;++i) inputs[i]={raw[i*10],raw[i*10+1],raw[i*10+2],raw[i*10+3],raw[i*10+4]>.5f,raw[i*10+5]>.5f,raw[i*10+6]>.5f,raw[i*10+7]>.5f,raw[i*10+8]>.5f,raw[i*10+9]>.5f,(collectMask&(1<<i))!=0};
 session.prepareArenaFrame(inputs,static_cast<unsigned>(presence)&15u); arena.clearEvents();
 profiler.finish(ramen::ProfileMetric::Input,inputStart);
 for(int tick=0;tick<std::clamp(int(steps),0,6);++tick) {
  session.step(inputs,static_cast<unsigned>(presence)&15u,&profiler); // opening -> fight -> ramen counter (Phase 9)
  for(auto& input:inputs) { input.fire=false; input.dodge=false; input.cancel=false; input.collect=false; }
 }
 const auto renderStart=profiler.start();
 currentCameraFrame=session.camera.frame(); // the cinematic camera for this rendered frame (M5)
 glClearColor(.025f,.035f,.055f,1); glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 glUseProgram(program); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
 if(session.fortuneBlocking()) drawFortune();
 else if(session.world.exploring) drawDistrict(static_cast<unsigned>(presence)&15u);
 else if(!opening.fightReady()) drawOpening(opening,static_cast<unsigned>(presence)&15u);
 else if(meal.counterOpen) drawCounter(meal,static_cast<unsigned>(presence)&15u);
 else {
 drawMarketHall();

 drawEggScatter(1);
 drawEggPiles(1);

 constexpr float colors[4][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f}};
 for(int i=0;i<4;++i) {
  const auto& p=arena.players[i]; const auto& c=colors[i];
  box(ramen::Arena::pad(i),.03f,3.5f,.85f,.035f,.8f,c[0]*.6f,c[1]*.6f,c[2]*.6f);

  if(!p.present) continue;
  if(p.health<=0) { box(p.x,.2f,p.z,.5f,.2f,.25f,c[0]*.4f,c[1]*.4f,c[2]*.4f); box(p.x,.43f,p.z,.3f,.02f,.05f,1,1,1); box(p.x,.43f,p.z,.05f,.02f,.3f,1,1,1); continue; }
  float dim=p.connected?1.f:.35f;
  box(p.x,.65f,p.z,.27f,.5f,.25f,c[0]*dim,c[1]*dim,c[2]*dim);
  box(p.x,1.3f,p.z,.23f,.22f,.23f,.85f,.72f,.56f);
  box(p.x-.16f,.18f,p.z,.1f,.18f,.18f,.1f,.13f,.18f);
  box(p.x+.16f,.18f,p.z,.1f,.18f,.18f,.1f,.13f,.18f);
  box(p.x+p.facingX*.6f,.35f,p.z+p.facingZ*.6f,.08f,.08f,.08f,1,1,1);
  if(p.poisonDoses>0) box(p.x,2.4f,p.z,.12f*float(p.poisonDoses),.08f,.12f,.3f,.9f,.2f);
  if(p.reviveTicks>0) box(p.x,2.15f,p.z,.4f*float(p.reviveTicks)/90,.035f,.06f,.8f,1,.8f);
  if(p.charging) box(p.x,2.15f,p.z,.35f*p.chargeTime,.035f,.06f,1,1,1);
  if(p.dodgeTime>0) box(p.x-p.dodgeX*.5f,.5f,p.z-p.dodgeZ*.5f,.2f,.3f,.2f,c[0]*.45f,c[1]*.45f,c[2]*.45f);
  box(p.x,1.57f,p.z,.38f,.035f,.05f,.12f,.12f,.12f);
  box(p.x,1.58f,p.z+.01f,.38f*float(p.health)/100.f,.025f,.05f,p.health<35?1.f:.3f,p.health<35?.3f:.9f,.3f);
  // Number of white markers identifies each player independently of color.
  for(int n=0;n<=i;n++) box(p.x+(float(n)-float(i)/2)*.15f,1.85f,p.z,.045f,.07f,.045f,1,1,1);
 }
 const auto& boss=arena.boss;
 auto ring=[](float x,float z,float radius,float r,float g,float b) {
  for(int i=0;i<32;i++) { const float angle=float(i)*6.2831853f/32; box(x+std::cos(angle)*radius,.08f,z+std::sin(angle)*radius,.075f,.04f,.075f,r,g,b); }
 };
 if(arena.targetHealth>0) {
  const float x=boss.x,z=boss.z,h=boss.height;
  const bool phoenix=boss.phase==2;
  if(phoenix) for(int f=0;f<6;f++) { float a=float(f)*1.047f+float(arena.ticks%60u)*.105f; box(x+std::cos(a)*.95f,1.1f+.35f*std::sin(float(arena.ticks%40u)*.157f+float(f)),z+std::sin(a)*.85f,.14f,.32f,.14f,.05f,.02f,.06f); }
  const bool polt=boss.phase==3;
  box(x,1+h,z,.72f,.8f,.65f,polt?.3f:phoenix?.35f:.85f,polt?.75f:phoenix?.18f:.56f,polt?.2f:phoenix?.08f:.12f);
  if(boss.selfStunned) for(int s=0;s<3;s++) { float a=float(arena.ticks%90u)*.07f+float(s)*2.09f; box(x+std::cos(a)*.5f,3.3f,z+std::sin(a)*.5f,.1f,.1f,.1f,1,1,.3f); }
  box(x,2+h,z+.2f,.37f,.45f,.37f,polt?.25f:1.f,polt?.8f:.78f,polt?.16f:.23f);
  box(x,1.9f+h,z+.75f,.2f,.13f,.3f,1,.32f,.1f);
  box(x-.24f,2.18f+h,z+.57f,.065f,.075f,.06f,.03f,.03f,.03f);
  box(x+.24f,2.18f+h,z+.57f,.065f,.075f,.06f,.03f,.03f,.03f);
  box(x,2.55f+h,z+.2f,.1f,.16f,.23f,.8f,.1f,.07f);
  float flap=polt?0.f:std::sin(float(arena.ticks%120u)*.55f)*(h>.1f?.4f:.05f);
  box(x-.85f,1.2f+h,z,.22f,.12f,.5f,polt?.2f:.65f,polt?.6f:.38f,polt?.12f:.07f); box(x+.85f,1.2f+h,z,.22f,.12f,.5f,polt?.2f:.65f,polt?.6f:.38f,polt?.12f:.07f);
  box(x-1.25f,1.2f+h+flap,z,.3f,.1f,.4f,polt?.32f:.95f,polt?.78f:.68f,polt?.18f:.2f); box(x+1.25f,1.2f+h+flap,z,.3f,.1f,.4f,polt?.32f:.95f,polt?.78f:.68f,polt?.18f:.2f);
  box(x,3+h,z,1,.08f,.08f,.15f,.12f,.1f);
  box(x,3.01f+h,z+.02f,float(arena.targetHealth)/600,.09f,.09f,.9f,.17f,.12f);
  if(h>.05f) { ring(x,z,.9f,.07f,.07f,.08f); box(x,.06f,z,.55f,.02f,.4f,.1f,.1f,.11f); }
 } else if(boss.ordinary) { // white ordinary chicken walks away after Poltriumph
  const auto farewell=ramen::chickenFarewell(arena.ticks>=arena.defeatTick?arena.ticks-arena.defeatTick:0);
  if(!farewell.gone) {
   const float wx=boss.x+farewell.offset,y=.22f+.23f*farewell.rise,w=farewell.white;
   box(wx,y,boss.z,.35f,.16f+.14f*farewell.rise,.3f,.3f+.67f*w,.75f+.22f*w,.2f+.75f*w);
   box(wx+.25f,y+.18f+.22f*farewell.rise,boss.z,.15f,.18f,.15f,.3f+.67f*w,.75f+.22f*w,.2f+.75f*w);
   box(wx+.42f,y+.18f+.22f*farewell.rise,boss.z,.07f,.04f,.06f,1,.6f,.1f);
   box(wx+.25f,y+.4f+.22f*farewell.rise,boss.z,.05f,.07f,.1f,.85f,.1f,.08f);
   if(farewell.scream) ring(wx,boss.z,1.f+float(arena.ticks-arena.defeatTick-120u)*.03f,1,1,1);
  }
 } else box(boss.x,.3f,boss.z,.8f,.3f,.65f,.85f,.56f,.12f);
 if(boss.state==ramen::BossState::Transition) { // transformation: expanding ring, black flame into Phoenix, green into Poltriumph
  const float progress=1.f-float(boss.timer)/90.f;
  if(boss.transitionTo==2) ring(boss.x,boss.z,3.f*progress+.5f,.08f,.02f,.1f);
  else ring(boss.x,boss.z,3.f*progress+.5f,.1f,.9f,.3f);
 }
 if(boss.state==ramen::BossState::Telegraph || boss.state==ramen::BossState::Execute) {
  if(boss.attack==ramen::BossAttack::Cluck) ring(boss.x,boss.z,3,1,.8f,.1f);
  if(boss.attack==ramen::BossAttack::Scream) { ring(boss.x,boss.z,4,.55f,.1f,.75f); ring(boss.x,boss.z,3.6f,.3f,.05f,.4f); }
  if(boss.attack==ramen::BossAttack::Teleport) {
   ring(boss.markX,boss.markZ,1.6f,.08f,.02f,.1f); ring(boss.markX,boss.markZ,1.2f,.6f,.1f,.9f);
   for(int f=0;f<4;f++) box(boss.markX+(f%2?.6f:-.6f),.4f,boss.markZ+(f<2?.6f:-.6f),.12f,.4f,.12f,.05f,.02f,.06f);
  }
  if(boss.attack==ramen::BossAttack::BurntEgg) for(int i=1;i<=18;i++) box(boss.x+boss.directionX*float(i)*.5f,.1f,boss.z+boss.directionZ*float(i)*.5f,.045f,.05f,.16f,.3f,.15f,.05f);
  if(boss.attack==ramen::BossAttack::Peck) ring(boss.x+boss.directionX,boss.z+boss.directionZ,1.2f,.4f,1,.3f);
  if(boss.attack==ramen::BossAttack::Grab) ring(boss.x+boss.directionX,boss.z+boss.directionZ,1.5f,1,.9f,.9f);
  if(boss.attack==ramen::BossAttack::Charge && boss.state==ramen::BossState::Telegraph) for(int i=1;i<=24;i++) box(boss.x+boss.directionX*float(i)*.5f,.1f,boss.z+boss.directionZ*float(i)*.5f,.12f,.05f,.12f,.4f,1,.3f);
  if(boss.attack==ramen::BossAttack::Dive) {
   ring(boss.markX,boss.markZ,1.6f,1,.3f,.15f);
   box(boss.markX,.1f,boss.markZ,.8f,.04f,.07f,1,1,1); box(boss.markX,.1f,boss.markZ,.07f,.04f,.8f,1,1,1);
  }
  if(boss.attack==ramen::BossAttack::Fire) for(int i=1;i<=10;i++) {
   float d=float(i)*.5f;
   for(float side:{-1.f,1.f}) box(boss.x+(boss.directionX*.825f-boss.directionZ*.565f*side)*d,.09f,boss.z+(boss.directionZ*.825f+boss.directionX*.565f*side)*d,.08f,.04f,.08f,1,.45f,.1f);
  }
  if(boss.attack==ramen::BossAttack::Electric) for(int i=1;i<=18;i++) box(boss.x+boss.directionX*float(i)*.5f,.1f,boss.z+boss.directionZ*float(i)*.5f,.045f,.05f,.16f,.6f,.85f,1);
  if(boss.attack==ramen::BossAttack::Orbit) for(int i=0;i<4;i++) { const float a=boss.orbitAngle[i]; box(boss.x+std::cos(a)*1.2f,.3f,boss.z+std::sin(a)*1.2f,.25f,.25f,.25f,.9f,.75f,.2f); }
  if(boss.attack==ramen::BossAttack::Thunderclap) { ring(boss.x,boss.z,3.f,1,.8f,.1f); if(boss.state==ramen::BossState::Execute) ring(boss.x,boss.z,4.5f,.9f,.3f,.05f); }
  if(boss.attack==ramen::BossAttack::Scramble) for(int i=0;i<4;i++) { box(boss.mark2X[i],.1f,boss.mark2Z[i],.8f,.04f,.07f,1,1,1); box(boss.mark2X[i],.1f,boss.mark2Z[i],.07f,.04f,.8f,1,1,1); }
  if(boss.attack==ramen::BossAttack::RoyalPeck) ring(boss.x+boss.directionX*1.4f,boss.z+boss.directionZ*1.4f,1.8f,.9f,.75f,.2f);
  if(boss.attack==ramen::BossAttack::Feint && boss.state==ramen::BossState::Telegraph) for(int i=0;i<2;i++) box(boss.feintX[i],.4f,boss.feintZ[i],.5f,.5f,.5f,.08f,.02f,.1f);
  if(boss.attack==ramen::BossAttack::FloorFrenzy && boss.state==ramen::BossState::Execute) ring(boss.frenzyX,boss.frenzyZ,1.f,1,.4f,.1f);
  if(boss.attack==ramen::BossAttack::SpiralPeck && boss.state==ramen::BossState::Execute) ring(boss.spiralPX,boss.spiralPZ,1.f,.9f,.75f,.2f);
  if(boss.attack==ramen::BossAttack::PinballPeck) { if(boss.state==ramen::BossState::Telegraph) for(int i=1;i<=12;i++) box(boss.x+boss.directionX*float(i)*.5f,.1f,boss.z+boss.directionZ*float(i)*.5f,.12f,.05f,.12f,.9f,.75f,.2f); else if(boss.pinballArmed) ring(boss.x+boss.directionX,boss.z+boss.directionZ,1.2f,.9f,.75f,.2f); }
 }
 for(int h=0;h<4;h++) if(boss.hazardActive[h]) { box(boss.hazardX[h],.1f,boss.hazardZ[h],.5f,.05f,.5f,.15f,.05f,.02f); ring(boss.hazardX[h],boss.hazardZ[h],1.2f,.3f,.15f,.05f); }
 if(boss.orbActive && boss.attack==ramen::BossAttack::BurntEgg) { box(boss.orbX,.65f,boss.orbZ,.25f,.3f,.25f,.2f,.1f,.05f); ring(boss.orbX,boss.orbZ,.6f,.4f,.2f,.1f); }
 else if(boss.orbActive && boss.attack==ramen::BossAttack::Electric) { box(boss.orbX,.65f,boss.orbZ,.25f,.3f,.25f,.6f,.85f,1); ring(boss.orbX,boss.orbZ,.6f,.7f,.9f,1); }
 for(const auto& e:arena.eggs) if(e.active) {
  float y=e.heightAt(e.age);
  box(e.x,y,e.z,.11f,.15f,.11f,.98f,.92f,.76f);
 }
 }
 drawRain();
 profiler.finish(ramen::ProfileMetric::CpuRendering,renderStart);
 std::array<float,55> snapshot{};
 for(int i=0;i<4;++i) { const auto& p=arena.players[i]; snapshot[i*10]=p.x; snapshot[i*10+1]=p.z; snapshot[i*10+2]=float(p.inventory); snapshot[i*10+3]=float(p.health); snapshot[i*10+4]=float(p.events); snapshot[i*10+5]=p.connected?1.f:0.f; snapshot[i*10+6]=p.chargeTime; snapshot[i*10+7]=p.dodgeCooldown; snapshot[i*10+8]=p.dodgeTime; snapshot[i*10+9]=float(p.reviveTicks)/90.f; }
 snapshot[40]=float(arena.targetHealth); snapshot[41]=float(arena.ticks%1000000u);
 snapshot[42]=static_cast<float>(arena.boss.state); snapshot[43]=static_cast<float>(arena.boss.attack); snapshot[44]=float(arena.boss.phase);
 snapshot[46]=static_cast<float>(opening.stage); snapshot[47]=float(opening.line); snapshot[48]=float(opening.selection); snapshot[49]=float(opening.ajitama);
 bool any=false,living=false; for(const auto& p:arena.players) if(p.present) { any=true; living=living||p.health>0; }
 snapshot[45]=session.world.exploring?3.f:!opening.fightReady()?0.f:session.progress.result==ramen::RunResult::Defeat?2.f:arena.targetHealth==0?1.f:any&&!living?2.f:0.f;
 snapshot[50]=meal.counterOpen?1.f:0.f; for(int i=0;i<4;i++) snapshot[51+i]=float(meal.diners[static_cast<std::size_t>(i)].fullness);
 env->SetFloatArrayRegion(output,0,55,snapshot.data());
}

extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveArena(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 const auto text=ramen::saveArenaState(arena);
 auto result=env->NewByteArray(static_cast<jsize>(text.size()));
 if(result) env->SetByteArrayRegion(result,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return result;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreArena(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>65536) return false;
 std::string text(static_cast<size_t>(env->GetArrayLength(data)),'\0');
 env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(!ramen::loadArenaState(text,arena)) return false;
 // Physical holds cannot survive an Activity: never release a stale charge or revive.
 for(int i=0;i<4;i++) { arena.cancelActions(i); arena.players[i].connected=false; }
 arena.clearEvents();
 // The arena record does not store the build (it is derived from RTLEVEL/
 // RTLOADOUT), so re-apply it after a restore or a leveled player would
 // fight the rest of this encounter with the baseline modifiers.
 session.applyBuilds(); return true;
}
// Phase 8 opening persistence/HUD. A separate RTOPEN record keeps the RTARENA 2 fight checkpoint unchanged.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_openingText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::openingText(opening); }
 return env->NewStringUTF(text.c_str());
}
// Cinematic QTE prompt for the HUD (Section 4): TITLE / ACTION / SECONDS, or empty when no prompt is visible.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_cinematicText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); if(session.cinematicActive() && session.cinematicDef!=nullptr) text=ramen::cinematicDisplay(session.cinematic,*session.cinematicDef); }
 return env->NewStringUTF(text.c_str());
}
// Reduced-motion setting for the cinematic camera (M5): when set, the
// camera never leaves the gameplay frame and no shake is applied.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_setReducedMotion(JNIEnv* env,jobject,jboolean reduced) { (void)env; std::lock_guard<std::mutex> lock(arenaMutex); session.reducedMotion=reduced; }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveOpening(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveOpeningState(opening); }
 auto result=env->NewByteArray(static_cast<jsize>(text.size()));
 if(result) env->SetByteArrayRegion(result,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return result;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreOpening(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>1024) return false;
 std::string text(static_cast<size_t>(env->GetArrayLength(data)),'\0');
 env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex);
 return ramen::loadOpeningState(text,opening);
}
// afterOrder=true only when resuming a fight checkpoint saved before the opening existed.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_startOpening(JNIEnv*,jobject,jboolean afterOrder) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(session.fortuneBlocking()) return;
 // A pristine (never-fought) legacy checkpoint still gets the opening; only real fight progress is resumed directly.
 const bool progress=arena.boss.phase>1 || arena.targetHealth<600 || arena.poltriumphDefeated;
 session.world.returnMarket();
 opening=afterOrder && progress?ramen::MarketOpening::afterOrder():ramen::MarketOpening::newGame();
 session.progress.beginRun(afterOrder&&progress?ramen::RunKind::Legacy:ramen::RunKind::Opening);
 meal.counterOpen=false; session.story.close(); session.cat.close(); session.winter.progress.close(); session.winter.continuation.close(); session.chats.close(); if(!opening.fightReady()) meal.fightRewarded=false;
}
// Phase 9 ramen counter. Separate RTMEAL 1 record: RTARENA 2 and RTOPEN 1 are unchanged.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_restaurantText(JNIEnv* env,jobject,jint presence) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=meal.counterOpen?(session.cat.menuOpen?ramen::catText(session.cat,session.story,static_cast<unsigned>(presence)&15u,session.catWeather()):session.story.active?ramen::narrativeText(session.story):ramen::restaurantText(meal,static_cast<unsigned>(presence)&15u)+"\n"+ramen::narrativeText(session.story)+"\n"+ramen::catText(session.cat,session.story,static_cast<unsigned>(presence)&15u,session.catWeather())):""; if(meal.counterOpen && !session.cat.menuOpen) { text+="\n"+ramen::hospitalText(session.hospital); text+=ramen::storyText(session.quests,session.story.visits,ramen::StoryTrigger::Counter,session.weather.raining(),session.storyQuests.selection); }
 return env->NewStringUTF(text.c_str());
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveMeal(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveMealState(meal); }
 auto result=env->NewByteArray(static_cast<jsize>(text.size()));
 if(result) env->SetByteArrayRegion(result,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return result;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreMeal(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>1024) return false;
 std::string text(static_cast<size_t>(env->GetArrayLength(data)),'\0');
 env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(!ramen::loadMealState(text,meal)) return false;
 if(meal.counterOpen && !session.counterAllowed()) meal.counterOpen=false; // never restore into the counter mid-opening or mid-fight
 return true;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openCounter(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); if(session.fortuneBlocking()) return false; if(meal.counterOpen) { if(session.cat.menuOpen) return true; if(!session.story.active) session.story.talk(); return true; } return session.openCounter(); }
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_restartFight(JNIEnv*,jobject,jint presence) { std::lock_guard<std::mutex> lock(arenaMutex); session.restartFight(static_cast<unsigned>(presence)&15u); }
// Phase 10: separate story record; older saves need no migration of the existing records.
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveStory(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveNarrative(session.story); }
 auto result=env->NewByteArray(static_cast<jsize>(text.size()));
 if(result) env->SetByteArrayRegion(result,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return result;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreStory(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>1024) return false;
 std::string text(static_cast<size_t>(env->GetArrayLength(data)),'\0');
 env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(!ramen::loadNarrative(text,session.story)) return false;
 if(!meal.counterOpen) session.story.close();
 return true;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginStoryRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginStoryRestore();
}
// Phase 11: cat relationships survive Activity/process recreation; no old schema changes.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openCat(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.openCat();
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginCatRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginCatRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveCat(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveCat(session.cat); }
 jbyteArray data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreCat(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false;
 const jsize size=env->GetArrayLength(data); if(size<=0 || size>1024) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadCat(text,session.cat);
}
// Phase 12 independent weather record; no migration/reset of prior records or Domain unlock.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_weatherText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=session.outdoors()?ramen::weatherText(session.weather):""; }
 return env->NewStringUTF(text.c_str());
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginWeatherRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginWeatherRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveWeather(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveWeather(session.weather); }
 jbyteArray data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data()));
 return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreWeather(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false;
 const jsize size=env->GetArrayLength(data); if(size<=0 || size>1024) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data()));
 if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadWeather(text,session.weather);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_beginExploration(JNIEnv*,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.beginExploration(static_cast<unsigned>(presence)&15u);
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_worldText(JNIEnv* env,jobject,jint presence) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=session.chats.active()?ramen::chatText(session.chats):(session.winter.modalActive()?std::string{}:ramen::worldText(session.world,static_cast<unsigned>(presence)&15u,session.bossProgress.bosses[static_cast<std::size_t>(ramen::BossId::KettleWarden)].defeated,session.bossProgress.bosses[static_cast<std::size_t>(ramen::BossId::CensusHen)].defeated,session.bossProgress.bosses[static_cast<std::size_t>(ramen::BossId::Glassbeak)].defeated)+"\n"+ramen::nearbyProfiles(session.chats,session.world,static_cast<unsigned>(presence)&15u,session.winter.progress.stage>0,session.fortune.complete()))+ramen::winterText(session.winter,session.world,static_cast<unsigned>(presence)&15u)+(session.world.area==ramen::AreaId::Market?ramen::storyText(session.quests,session.world.visits[0],ramen::StoryTrigger::Market,session.weather.raining(),session.storyQuests.selection):std::string{})+"\nSquare: nearby cook/Tess/Bram/empty panel; Circle or NPC CHAT: nearby conversation (Mira/Eli too)."; if(!session.ambientText.empty()) text+="\n"+session.ambientText; }
 return env->NewStringUTF(text.c_str());
}
// Fixed player identity: the four players are named people, not customizable slots.
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_playerName(JNIEnv* env,jobject,jint slot) {
 return env->NewStringUTF(ramen::playerName(static_cast<unsigned>(slot)));
}
// Packed chat cue for CuePlayer: high 16 bits = blip Hz, low 16 bits = ms; 0 = no chat active.
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_chatCue(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(!session.chats.active()) return 0;
 const int hz=ramen::chatCueHz(session.chats),ms=ramen::chatCueMs(session.chats);
 if(hz<=0 || ms<=0 || hz>65535 || ms>65535) return 0;
 return (hz<<16)|ms;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginWorldRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginWorldRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveWorld(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveWorld(session.world); }
 jbyteArray data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreWorld(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>1024) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreWorldState(text);
}
// Phase 14 diagnostics are never serialized with gameplay or used for game rules.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_configureProfile(JNIEnv*,jobject,jboolean enabled,jboolean reset) {
 std::lock_guard<std::mutex> lock(arenaMutex); profiler.enabled=enabled; if(reset) profiler.reset();
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_recordProfileFrame(JNIEnv*,jobject,jlong interval,jlong memory) {
 std::lock_guard<std::mutex> lock(arenaMutex);
 if(interval>0) profiler.record(ramen::ProfileMetric::Frame,static_cast<std::uint64_t>(interval));
 if(memory>=0) profiler.record(ramen::ProfileMetric::Memory,static_cast<std::uint64_t>(memory));
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_profileText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=profiler.text(); } return env->NewStringUTF(text.c_str());
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_profileJson(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=profiler.json(); } return env->NewStringUTF(text.c_str());
}
// Phase16: independent modular narrative record; all older record schemas remain intact.
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openWinter(JNIEnv*,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.openWinter(static_cast<unsigned>(presence)&15u);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginWinterRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginWinterRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveWinter(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveWinter(session.winter); }
 auto data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreWinter(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>4096) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadWinter(text,session.winter);
}
// Section20 main-story gate: independent record, no optional return/explanation API.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginFortuneRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginFortuneRestore();
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_fortuneActive(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.fortuneBlocking();
}
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_fortuneText(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::fortuneText(session.fortune); } return env->NewStringUTF(text.c_str());
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveFortune(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveFortune(session.fortune); }
 auto data=env->NewByteArray(static_cast<jsize>(text.size()));
 if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreFortune(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>128) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadFortune(text,session.fortune);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openNpcChat(JNIEnv*,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); return session.openNpcChat(static_cast<unsigned>(presence)&15u);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginChatRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginChatRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveChats(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveChats(session.chats); }
 auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreChats(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>512) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadChats(text,session.chats);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginQuestRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginQuestRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveQuests(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveQuests(session.quests); }
 auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreQuests(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>1024) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadQuests(text,session.quests);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginHospitalRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.beginHospitalRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveHospital(JNIEnv* env,jobject) {
 std::string text; { std::lock_guard<std::mutex> lock(arenaMutex); text=ramen::saveHospital(session.hospital); }
 auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreHospital(JNIEnv* env,jobject,jbyteArray data) {
 if(!data) return false; const jsize size=env->GetArrayLength(data); if(size<=0 || size>256) return false;
 std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false;
 std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadHospital(text,session.hospital);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_prepareFortuneRestore(JNIEnv*,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); session.prepareFortuneRestore();
}
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_mergeFortune(JNIEnv* env,jobject,jbyteArray a,jbyteArray b) {
 auto read=[env](jbyteArray data) {
  if(!data) return std::string{}; const jsize size=env->GetArrayLength(data); if(size<=0 || size>128) return std::string{};
  std::string text(static_cast<std::size_t>(size),'\0'); env->GetByteArrayRegion(data,0,size,reinterpret_cast<jbyte*>(text.data())); return text;
 };
 const auto first=read(a),second=read(b); if(env->ExceptionCheck()) return nullptr;
 ramen::FortuneEncounter merged; if(!ramen::mergeFortune(first,second,merged)) return nullptr;
 const auto text=ramen::saveFortune(merged); auto result=env->NewByteArray(static_cast<jsize>(text.size()));
 if(result) env->SetByteArrayRegion(result,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return result;
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_skipArrival(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); if(!session.fortuneBlocking()) opening.skipEntrance(); }

extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_newCampaign(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session=ramen::Session{}; }

// Progression is an independent bounded record; existing arena/meal/opening schemas stay intact.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginProgressRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginProgressRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveProgress(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveProgress(session.progress); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreProgress(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>512) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return ramen::loadProgress(text,session.progress);
}
// Culinary Power Progression levels and loadouts are independent bounded
// records; existing arena/meal/opening schemas stay intact. UNVERIFIED on
// device: the C++ save/load is host-tested, but the Java call sites that
// invoke these have not been built or run on the Pixel yet. Restore levels
// before loadouts: loadout validation checks the equipped techniques
// against the player's level.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginLevelRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginLevelRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveLevels(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveLevels(session.levels); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreLevels(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreLevels(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginLoadoutRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginLoadoutRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveLoadouts(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveLoadouts(session.loadouts); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreLoadouts(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreLoadouts(text);
}
// Technique mastery (RTMASTERY 1) is an independent bounded record; an
// older save without it keeps the all-Apprentice default. UNVERIFIED on
// device: the C++ save/load is host-tested, but the Java call sites that
// invoke these have not been built or run on the Pixel yet.
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginMasteryRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginMasteryRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveMastery(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveMastery(session.mastery); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreMastery(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreMastery(text);
}
// Living Worcester / boss records (RTCLOCK, RTSTUGGLE, RTTURTLE, RTNPC,
// RTTECHNO, RTBOSS, RTDOMAIN). Independent bounded records; an older save
// without any of them keeps the defaults. UNVERIFIED on device: the C++
// save/load is host-tested, but the Java call sites have not been built or
// run on the Pixel yet. Restore order: clock before NPCs (schedules read
// it); levels before loadouts (already established); boss before domain
// (the secret gate reads boss state).
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginClockRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginClockRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveClock(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveWorldClock(session.clock); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreClock(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreClock(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginStuggleRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginStuggleRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveStuggle(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveStuggle(session.stuggle); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreStuggle(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreStuggle(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginTurtleRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginTurtleRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveTurtle(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveTurtleBoy(session.turtle); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreTurtle(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreTurtle(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginNpcRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginNpcRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveNpcs(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveNpcRoster(session.npcs); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreNpcs(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreNpcs(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginTechnocopiaRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginTechnocopiaRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveTechnocopia(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveTechnocopia(session.technocopia); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreTechnocopia(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreTechnocopia(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginBossRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginBossRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveBossProgress(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveBossProgress(session.bossProgress); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreBossProgress(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>4096) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreBossProgress(text);
}
extern "C" JNIEXPORT void JNICALL Java_com_ramentime_game_controllers_GameActivity_beginDomainRestore(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); session.beginDomainRestore(); }
extern "C" JNIEXPORT jbyteArray JNICALL Java_com_ramentime_game_controllers_GameActivity_saveDomain(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::saveDomainState(session.domain); auto data=env->NewByteArray(static_cast<jsize>(text.size())); if(data) env->SetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<const jbyte*>(text.data())); return data;
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_restoreDomain(JNIEnv* env,jobject,jbyteArray data) {
 if(!data || env->GetArrayLength(data)>2048) return false; std::string text(static_cast<std::size_t>(env->GetArrayLength(data)),'\0'); env->GetByteArrayRegion(data,0,static_cast<jsize>(text.size()),reinterpret_cast<jbyte*>(text.data())); if(env->ExceptionCheck()) return false; std::lock_guard<std::mutex> lock(arenaMutex); return session.restoreDomain(text);
}
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openSoy(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.openSoy(); }
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_progressStatus(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.progress.revision*8+(session.progress.shopOpen?4:0)+static_cast<int>(session.progress.result); }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_progressText(JNIEnv* env,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::progressText(session.progress,meal,static_cast<unsigned>(presence)&15u); return env->NewStringUTF(text.c_str());
}
// Bowl Builder (UNVERIFIED on device: the JNI methods exist, but no Java
// call site has run on the Pixel yet; the C++ modal is host-verified).
extern "C" JNIEXPORT jboolean JNICALL Java_com_ramentime_game_controllers_GameActivity_openBowlBuilder(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.openBowlBuilder(); }
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_bowlBuilderStatus(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.builder.open?1:0; }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_bowlBuilderText(JNIEnv* env,jobject,jint presence) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::bowlBuilderText(session.builder,session.levels,session.loadouts,static_cast<unsigned>(presence)&15u,&session.mastery); return env->NewStringUTF(text.c_str());
}
// Perfect Pressure challenge (UNVERIFIED on device: JNI methods exist, but
// no Java call site has run on the Pixel yet; the C++ modal is host-verified).
extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_pressureChallengeStatus(JNIEnv*,jobject) { std::lock_guard<std::mutex> lock(arenaMutex); return session.challenge.open?1:0; }
extern "C" JNIEXPORT jstring JNICALL Java_com_ramentime_game_controllers_GameActivity_pressureChallengeText(JNIEnv* env,jobject) {
 std::lock_guard<std::mutex> lock(arenaMutex); const auto text=ramen::pressureChallengeText(session.challenge); return env->NewStringUTF(text.c_str());
}
