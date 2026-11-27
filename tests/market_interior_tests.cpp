// Market interior detail props tests (Sprint B, stream c02).
// Single-file build: g++ -std=c++20 -I . tests/market_interior_tests.cpp
// Asserts the budgets, floor, clearance, lane, and determinism rules
// from 03-scene-contract.md section 1 and the placement rules in
// tests/visual_test_util.h (w22 copy, read-only): radius-2 triggers and
// NPC talk spots, 0.3 gate clearance, 2.4 central lane, all props above
// the floor and clear of the counter zone (z < -8.38). Checks are
// per-vertex, not just per prop centre, so a wide prop cannot lean
// into a trigger ring. No em dashes in this file by convention.
#include "gameplay/scenes/market_interior.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
static int checks;
static void check(bool ok) { ++checks; if(!ok) { std::cerr<<"market interior check "<<checks<<" failed\n"; std::exit(1); } }
static int tris(const ramen::Model& m) {
 int n=0;
 for(const auto& p:m.parts) n+=static_cast<int>(p.mesh.vertices.size())/3;
 return n;
}
static bool sameModel(const ramen::Model& a,const ramen::Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();i++) {
  const auto& pa=a.parts[i], &pb=b.parts[i];
  if(pa.r!=pb.r || pa.g!=pb.g || pa.b!=pb.b) return false;
  if(pa.roughness!=pb.roughness || pa.metalness!=pb.metalness) return false;
  if(pa.textureSlot!=pb.textureSlot) return false;
  if(pa.mesh.vertices.size()!=pb.mesh.vertices.size()) return false;
  for(std::size_t v=0;v<pa.mesh.vertices.size();v++) {
   const auto& va=pa.mesh.vertices[v], &vb=pb.mesh.vertices[v];
   if(va.x!=vb.x || va.y!=vb.y || va.z!=vb.z) return false;
   if(va.nx!=vb.nx || va.ny!=vb.ny || va.nz!=vb.nz) return false;
   if(va.shade!=vb.shade || va.u!=vb.u || va.v!=vb.v) return false;
  }
 }
 return true;
}
static float dist2(float x0,float z0,float x1,float z1) {
 const float dx=x0-x1, dz=z0-z1;
 return std::sqrt(dx*dx+dz*dz);
}
int main() {
 using namespace ramen;
 // Sub-builder exact counts: a silent extra box must fail here.
 const auto frame=buildMarketStallFrame(-2.5f,-2.45f,kKitMarketYellow);
 check(frame.parts.size()==6 && tris(frame)==146); // Stage F: turned posts, arched sign
 const auto crates=buildMarketProduceCrates(-6.6f,2.5f,false);
 check(crates.parts.size()==5 && tris(crates)==68); // Stage F: sculpted vegetable tops
 const auto hotCrates=buildMarketProduceCrates(7.f,1.5f,true);
 check(hotCrates.parts.size()==4 && tris(hotCrates)==96); // Stage F: lathe pot
 const auto wisps=buildMarketSteamWisps(7.f,1.05f,1.5f);
 check(wisps.parts.size()==3 && tris(wisps)==48); // Stage F: ellipsoid wisps
 const auto board=buildMarketMenuBoard(6.9f,-2.5f);
 check(board.parts.size()==7 && tris(board)==90); // Stage F: arched board
 const auto lantern=buildMarketHangingLantern(-6.6f,2.5f);
 check(lantern.parts.size()==4 && tris(lantern)==96); // Stage F: showcase lantern
 const auto dressing=buildMarketCounterDressing();
 check(dressing.parts.size()==19 && tris(dressing)==382); // Stage F
 // Combined model: budget, parts, non-empty.
 const auto m=buildMarketInteriorModel();
 check(!m.parts.empty());
 check(m.parts.size()==39 && m.parts.size()<=kMarketInteriorMaxParts); // Stage F
 check(tris(m)==786 && tris(m)<=static_cast<int>(kMarketInteriorBudget)); // Stage F
 // Every part mesh valid, colours and material params in range,
 // texture slot flat (-1) or one of the 8 atlas tiles.
 for(const auto& p:m.parts) {
  check(validMesh(p.mesh));
  check(p.r>=0.f && p.r<=1.f && p.g>=0.f && p.g<=1.f && p.b>=0.f && p.b<=1.f);
  check(p.roughness>=0.f && p.roughness<=1.f && p.metalness>=0.f && p.metalness<=1.f);
  check(p.textureSlot>=-1 && p.textureSlot<=7);
 }
 // Bounds: finite, above the floor, below the truss line, inside the
 // hall (x +/-11), and clear of the counter zone (z >= -8.38).
 const auto b=modelBounds(m);
 check(std::isfinite(b.minX) && std::isfinite(b.maxX) && std::isfinite(b.minY) &&
       std::isfinite(b.maxY) && std::isfinite(b.minZ) && std::isfinite(b.maxZ));
 check(b.minY>=0.f && b.maxY<=4.5f);
 check(b.minZ>=-8.38f && b.maxZ<=9.28f);
 check(b.minX>=-11.f && b.maxX<=11.f);
 // Per-vertex clearance: >= 2.0 from every trigger and NPC talk spot,
 // >= 0.3 from every gate (contract), >= 1.0 from every gate (design
 // margin), every vertex at z >= -8.38 and y >= 0.
 float minTrigger=1e9f, minGate=1e9f;
 for(const auto& p:m.parts) for(const auto& v:p.mesh.vertices) {
  check(v.z>=-8.38f && v.y>=0.f);
  for(const auto& t:kMarketInteriorTriggers)
   minTrigger=std::min(minTrigger,dist2(v.x,v.z,t[0],t[1]));
  for(const auto& n:kMarketInteriorNpcTalkSpots)
   minTrigger=std::min(minTrigger,dist2(v.x,v.z,n[0],n[1]));
  for(const auto& g:kMarketInteriorGates)
   minGate=std::min(minGate,dist2(v.x,v.z,g[0],g[1]));
 }
 check(minTrigger>=2.f);
 check(minGate>=0.3f && minGate>=1.f);
 // Centre-based clearance, same rule, for the listed prop centres.
 for(const auto& c:kMarketInteriorPropCentres) {
  for(const auto& t:kMarketInteriorTriggers) check(dist2(c[0],c[1],t[0],t[1])>=2.f);
  for(const auto& n:kMarketInteriorNpcTalkSpots) check(dist2(c[0],c[1],n[0],n[1])>=2.f);
  for(const auto& g:kMarketInteriorGates) check(dist2(c[0],c[1],g[0],g[1])>=0.3f);
 }
 // Central gate-to-gate lane: no below-2.3 vertex inside z -1.2..1.2,
 // so the primary walking lane keeps its 2.4 clearance.
 for(const auto& p:m.parts) for(const auto& v:p.mesh.vertices)
  if(v.y<2.3f) check(v.z<=-1.2f || v.z>=1.2f);
 // Determinism: building twice gives bit-identical parts.
 check(sameModel(buildMarketInteriorModel(),buildMarketInteriorModel()));
 check(sameModel(buildMarketCounterDressing(),buildMarketCounterDressing()));
 // Menu board: abstract pale bars only, no readable real text. The
 // board is one dark part, the three bars are the pale part colour,
 // the legs and base are wood. No other colour appears on it.
 check(board.parts[0].r==kKitMenuBoard[0] && board.parts[0].g==kKitMenuBoard[1] && board.parts[0].b==kKitMenuBoard[2]);
 for(int i=1;i<=3;i++)
  check(board.parts[static_cast<std::size_t>(i)].r==kKitHistoryPanel[0] &&
        board.parts[static_cast<std::size_t>(i)].g==kKitHistoryPanel[1] &&
        board.parts[static_cast<std::size_t>(i)].b==kKitHistoryPanel[2]);
 for(int i=4;i<=6;i++)
  check(board.parts[static_cast<std::size_t>(i)].r==kKitMarketWood[0] &&
        board.parts[static_cast<std::size_t>(i)].g==kKitMarketWood[1] &&
        board.parts[static_cast<std::size_t>(i)].b==kKitMarketWood[2]);
 // No pink granite anywhere: it is reserved for the Burnside Fountain
 // basin only (material_kit.h).
 for(const auto& p:m.parts)
  check(!(p.r==kKitPinkGranite[0] && p.g==kKitPinkGranite[1] && p.b==kKitPinkGranite[2]));
 std::cout<<"market interior: parts="<<m.parts.size()<<" tris="<<tris(m)
          <<" minTriggerClear="<<minTrigger<<" minGateClear="<<minGate
          <<" boundsY=["<<b.minY<<","<<b.maxY<<"] boundsZ=["<<b.minZ<<","<<b.maxZ<<"]\n";
 std::cout<<checks<<" market interior checks passed\n";
}
