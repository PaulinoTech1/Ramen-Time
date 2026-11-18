// JobPool (Living Arena design, 2026-11-18): the 4-core foundation.
// Pins: every index runs exactly once; results equal the inline run; the
// pool is reusable many times; a pool with no workers runs inline; and the
// real first consumer (building all 19 boss models at once) is byte-identical
// to building them one by one.
#include <array>
#include <atomic>
#include <cstring>
#include <iostream>
#include <vector>
#include "../gameplay/job_pool.h"
#include "../gameplay/boss_model_set.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool sameModel(const Model& a,const Model& b) {
 if(a.parts.size()!=b.parts.size()) return false;
 for(std::size_t i=0;i<a.parts.size();++i) {
  const auto& pa=a.parts[i]; const auto& pb=b.parts[i];
  if(pa.r!=pb.r || pa.g!=pb.g || pa.b!=pb.b || pa.roughness!=pb.roughness || pa.metalness!=pb.metalness || pa.textureSlot!=pb.textureSlot) return false;
  if(pa.mesh.vertices.size()!=pb.mesh.vertices.size()) return false;
  if(!pa.mesh.vertices.empty() && std::memcmp(pa.mesh.vertices.data(),pb.mesh.vertices.data(),pa.mesh.vertices.size()*sizeof(MeshVertex))!=0) return false;
 }
 return true;
}
int main() {
 JobPool pool(3);
 require(pool.workers()==3,"three workers plus the caller");
 for(int round=0;round<200;++round) { // every index exactly once, many reuses
  const int count=1+round%97;
  std::vector<std::atomic<int>> hits(static_cast<std::size_t>(count));
  pool.parallelFor(count,[&](int i){ hits[static_cast<std::size_t>(i)].fetch_add(1); },1+round%4);
  bool once=true; for(auto& h:hits) once=once && h.load()==1;
  require(once,"each index runs exactly once");
 }
 pool.parallelFor(0,[&](int){ require(false,"count 0 runs nothing"); });
 JobPool inlinePool(0);
 int sequential=0; inlinePool.parallelFor(5,[&](int i){ require(i==sequential,"inline pool runs in index order"); ++sequential; });
 require(sequential==5,"inline pool ran all indices");
 // The first consumer: the domain show's nineteen boss figures.
 for(int ticks:{0,37,600}) {
  std::array<Model,kBossCount> serial{},parallel{};
  std::array<bool,kBossCount> drewSerial{},drewParallel{};
  for(int i=0;i<kBossCount;++i) drewSerial[static_cast<std::size_t>(i)]=buildBossFigure(i,1.f*i,-2.f,ticks,.25f,serial[static_cast<std::size_t>(i)]);
  pool.parallelFor(kBossCount,[&](int i){ drewParallel[static_cast<std::size_t>(i)]=buildBossFigure(i,1.f*i,-2.f,ticks,.25f,parallel[static_cast<std::size_t>(i)]); });
  bool same=true; int drawn=0;
  for(int i=0;i<kBossCount;++i) { same=same && drewSerial[static_cast<std::size_t>(i)]==drewParallel[static_cast<std::size_t>(i)] && sameModel(serial[static_cast<std::size_t>(i)],parallel[static_cast<std::size_t>(i)]); drawn+=drewSerial[static_cast<std::size_t>(i)]; }
  require(same,"parallel boss builds are byte-identical to serial builds");
  require(drawn==kBossCount,"all nineteen boss figures build");
 }
 std::cout<<"job_pool: "<<checks<<" checks passed\n";
}
