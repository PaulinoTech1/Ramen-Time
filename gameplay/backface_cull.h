// Back-face culling preparation (renderer switch debug.ramen.cull_backfaces,
// off by default, 2026-12-12).
//
// The GLES path draws every triangle today: no GL_CULL_FACE. Two things stop
// it from simply being switched on:
//  1. Winding is mixed. boxMesh winds its triangles clockwise around their
//     outward normal while the sphere winds them counter-clockwise, and the
//     hand-built Forge and kit meshes follow no single rule. GL decides
//     front or back from winding alone, so culling as-is would delete the
//     visible half of every box.
//  2. Some parts are open (a plane, a sign, a leaf). They are meant to show
//     from both sides, and culling would delete them from behind.
//
// prepareForCulling fixes both on the CPU, once per static upload:
//  - every triangle is re-wound to agree with its own shading normals
//    (counter-clockwise around the normal, the GL default front face);
//  - a part counts as closed when every edge joins exactly two of its
//    triangles, running in opposite directions, and the enclosed volume is
//    positive (normals outward). Closed parts are left as they are, so
//    culling removes their back half;
//  - every other part gets a twin of each triangle wound the other way with
//    the same normals, so it shows from both sides and shades exactly as it
//    does today (the shading normal is unchanged on both sides).
// The image is meant to be unchanged; only hidden back faces stop being
// rasterized. Nothing here is GL, so the host suite tests it directly.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "mesh.h"
namespace ramen {

struct CullPrepStats {
 std::size_t closedParts{}, openParts{}, closedTriangles{}, openTriangles{}, rewound{};
};

namespace backface_detail {
inline void cross3(const MeshVertex& a,const MeshVertex& b,const MeshVertex& c,double out[3]) {
 const double e1[3]={double(b.x)-a.x,double(b.y)-a.y,double(b.z)-a.z};
 const double e2[3]={double(c.x)-a.x,double(c.y)-a.y,double(c.z)-a.z};
 out[0]=e1[1]*e2[2]-e1[2]*e2[1]; out[1]=e1[2]*e2[0]-e1[0]*e2[2]; out[2]=e1[0]*e2[1]-e1[1]*e2[0];
}
// Positions are welded on a 1/4096 grid: primitives repeat corners exactly,
// and transformMesh applies one rotation and offset to every vertex of a
// part, so equal corners stay within float rounding of each other.
inline std::int64_t weldKey(float x,float y,float z) {
 const auto q=[](float v)->std::int64_t { return static_cast<std::int64_t>(std::llround(double(v)*4096.0)); };
 return (q(x)&0x1fffff)|((q(y)&0x1fffff)<<21)|((q(z)&0x1fffff)<<42);
}
} // namespace backface_detail

// Re-winds triangle (a,b,c) so its geometric normal agrees with the sum of
// its shading normals. Degenerate triangles, and those whose shading normals
// sum to zero, are left as they are. Returns true when it swapped.
inline bool orientToNormals(MeshVertex& a,MeshVertex& b,MeshVertex& c) {
 double g[3]; backface_detail::cross3(a,b,c,g);
 const double n[3]={double(a.nx)+b.nx+c.nx,double(a.ny)+b.ny+c.ny,double(a.nz)+b.nz+c.nz};
 const double d=g[0]*n[0]+g[1]*n[1]+g[2]*n[2];
 if(!(d<0)) return false;
 std::swap(b,c);
 return true;
}

// True when every edge of the (already oriented) triangle list joins
// exactly two triangles that run along it in opposite directions, and the
// signed volume is positive. Degenerate (zero-area) triangles are ignored.
inline bool meshIsClosedOutward(const Mesh& m) {
 const auto& v=m.vertices;
 if(v.size()<12 || v.size()%3!=0) return false;
 std::unordered_map<std::int64_t,std::uint32_t> ids; ids.reserve(v.size());
 std::vector<std::uint32_t> idx(v.size());
 for(std::size_t i=0;i<v.size();++i) {
  const auto key=backface_detail::weldKey(v[i].x,v[i].y,v[i].z);
  const auto it=ids.emplace(key,static_cast<std::uint32_t>(ids.size())).first;
  idx[i]=it->second;
 }
 // Directed edge (from,to) -> count. A closed, consistently wound surface
 // has each directed edge exactly once and its reverse exactly once.
 std::unordered_map<std::uint64_t,int> edges; edges.reserve(v.size());
 double volume=0;
 std::size_t live=0;
 for(std::size_t t=0;t<v.size();t+=3) {
  const std::uint32_t i0=idx[t],i1=idx[t+1],i2=idx[t+2];
  if(i0==i1||i1==i2||i0==i2) continue;
  ++live;
  const std::uint32_t tri[3]={i0,i1,i2};
  for(int e=0;e<3;++e) {
   const std::uint64_t key=(std::uint64_t(tri[e])<<32)|tri[(e+1)%3];
   if(++edges[key]>1) return false;
  }
  const auto& a=v[t]; const auto& b=v[t+1]; const auto& c=v[t+2];
  volume+=double(a.x)*(double(b.y)*c.z-double(b.z)*c.y)-double(a.y)*(double(b.x)*c.z-double(b.z)*c.x)+double(a.z)*(double(b.x)*c.y-double(b.y)*c.x);
 }
 if(live<4) return false;
 for(const auto& [key,count]:edges) {
  (void)count;
  const std::uint64_t reverse=(key<<32)|(key>>32);
  if(edges.find(reverse)==edges.end()) return false;
 }
 return volume>0;
}

// Prepares one part for culling: orient, then keep it if it is closed and
// outward, otherwise append a reversed twin of every triangle.
inline void prepareMeshForCulling(Mesh& m,CullPrepStats* stats=nullptr) {
 auto& v=m.vertices;
 const std::size_t triangles=v.size()/3;
 std::size_t rewound=0;
 for(std::size_t t=0;t+2<v.size();t+=3) rewound+=orientToNormals(v[t],v[t+1],v[t+2])?1:0;
 const bool closed=meshIsClosedOutward(m);
 if(!closed) {
  const std::size_t n=triangles*3;
  v.reserve(n*2);
  for(std::size_t t=0;t<n;t+=3) { v.push_back(v[t]); v.push_back(v[t+2]); v.push_back(v[t+1]); }
 }
 if(stats) {
  stats->rewound+=rewound;
  if(closed) { ++stats->closedParts; stats->closedTriangles+=triangles; }
  else { ++stats->openParts; stats->openTriangles+=triangles; }
 }
}

inline Model preparedForCulling(Model m,CullPrepStats* stats=nullptr) {
 for(auto& part:m.parts) prepareMeshForCulling(part.mesh,stats);
 return m;
}

// The face GL treats as front after preparation: counter-clockwise, the GL
// default. backface_cull_tests checks it against the lit shader's oblique
// projection for every camera tilt the game uses.
inline constexpr bool kCullFrontFaceIsCcw=true;

} // namespace ramen
