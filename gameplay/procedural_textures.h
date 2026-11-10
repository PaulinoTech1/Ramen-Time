// Procedural albedo atlas (PBR-lite renderer upgrade, Sprint A).
// The game stays offline-first and about 5 MB: textures are generated in
// code, never loaded from a file and never downloaded. The atlas is one
// 256x256 RGBA8 image, a 4x4 grid of 64x64 tiles, uploaded once per GL
// context by GpuScene::initialize (gfx.h). Tiles are DETAIL maps: the
// luminance pattern carries the material structure and the part's base
// colour carries the hue, so the existing palette stays authoritative.
// Water and foliage carry their own tint because their hue is the signal.
// Generation is deterministic (a hash of pixel coordinates, no RNG state),
// and rows are written bottom-up so UV v=0 is the bottom of the tile as
// GL sees it. Pure C++: no GL calls here, so the host suite can verify it.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>
namespace ramen {
inline constexpr int kAtlasSize=256; // atlas is square
inline constexpr int kAtlasTilesPerSide=4;
inline constexpr int kAtlasTilePx=64;
inline constexpr int kAtlasTileCount=8; // tiles 0..7 used, 8..15 spare
enum class AtlasTile { Brick=0, Stone=1, Wood=2, Metal=3, Ground=4, Water=5, Foliage=6, Glass=7 };
struct AlbedoAtlas { int width{kAtlasSize}, height{kAtlasSize}; std::vector<unsigned char> rgba{}; };
// Deterministic 0..1 hash of integer coordinates. All arithmetic is
// unsigned: the signed form overflowed for x>=29 (63*73856093 exceeds
// INT_MAX) and g++ flagged it as undefined behavior.
inline float texHash(int x,int y,int seed) {
 unsigned h=static_cast<unsigned>(x)*73856093u ^ static_cast<unsigned>(y)*19349663u ^ static_cast<unsigned>(seed)*83492791u;
 h^=h>>13; h*=0x5bd1e995u; h^=h>>15;
 return static_cast<float>(h%1000u)/1000.f;
}
inline unsigned char texByte(float f) {
 return static_cast<unsigned char>(std::clamp(f,0.f,1.f)*255.f);
}
// Tile UV: a part UV in 0..1 maps into its tile of the atlas.
inline void atlasTileUv(int tile,float u,float v,float& tu,float& tv) {
 tu=(static_cast<float>(tile%kAtlasTilesPerSide)+u)/static_cast<float>(kAtlasTilesPerSide);
 tv=(static_cast<float>(tile/kAtlasTilesPerSide)+v)/static_cast<float>(kAtlasTilesPerSide);
}
namespace texDetail {
inline void put(std::vector<unsigned char>& px,int x,int y,float r,float g,float b) {
 const std::size_t at=(static_cast<std::size_t>(y)*kAtlasSize+static_cast<std::size_t>(x))*4;
 px[at]=texByte(r); px[at+1]=texByte(g); px[at+2]=texByte(b); px[at+3]=255;
}
inline void brick(std::vector<unsigned char>& px,int ox,int oy,int x,int y) {
 // Courses 8 px high, mortar rows darker, joints staggered per course.
 const bool mortar=(y%8==0);
 const int course=y/8;
 const int joint=((x+(course%2)*8)%16==0);
 float lum=mortar?0.55f:0.88f+0.12f*texHash(x/16,course,11);
 if(joint && !mortar) lum=0.6f;
 put(px,ox+x,oy+y,lum,lum,lum);
}
inline void stone(std::vector<unsigned char>& px,int ox,int oy,int x,int y) {
 float lum=0.92f+(texHash(x,y,23)-0.5f)*0.16f;
 if(texHash(x/4,y/4,29)>0.93f) lum=0.7f; // darker blotches
 put(px,ox+x,oy+y,lum,lum,lum);
}
inline void wood(std::vector<unsigned char>& px,int ox,int oy,int x,int y) {
 // Vertical grain plus plank seams every 16 px.
 float lum=0.9f+0.08f*std::sin(static_cast<float>(x)*0.5f+texHash(0,y,31)*2.f);
 if(x%16==0) lum=0.6f;
 put(px,ox+x,oy+y,lum,lum*0.96f,lum*0.9f);
}
inline void metal(std::vector<unsigned char>& px,int ox,int oy,int x,int y) {
 // Horizontal brushed lines, slight vertical gradient.
 float lum=0.92f+0.06f*std::sin(static_cast<float>(y)*1.7f+texHash(x,0,37)*3.f)-static_cast<float>(y)*0.001f;
 put(px,ox+x,oy+y,lum,lum,lum);
}
inline void ground(std::vector<unsigned char>& px,int ox,int oy,int x,int y) {
 float lum=0.88f+(texHash(x,y,41)-0.5f)*0.2f+(texHash(x/8,y/8,43)-0.5f)*0.12f;
 put(px,ox+x,oy+y,lum,lum,lum);
}
inline void water(std::vector<unsigned char>& px,int ox,int oy,int x,int y) {
 // Horizontal bands with a blue-green tint; the tint is the signal.
 float lum=0.85f+0.1f*std::sin(static_cast<float>(y)*0.35f)+0.05f*(texHash(x,y,47)-0.5f);
 put(px,ox+x,oy+y,lum*0.75f,lum*0.95f,lum);
}
inline void foliage(std::vector<unsigned char>& px,int ox,int oy,int x,int y) {
 // Dark base with lighter speckle clusters; green tint is the signal.
 float lum=0.55f+0.45f*(texHash(x,y,53)>0.7f?1.f:0.f)+0.1f*(texHash(x/2,y/2,59)-0.5f);
 put(px,ox+x,oy+y,lum*0.6f,lum,lum*0.55f);
}
inline void glass(std::vector<unsigned char>& px,int ox,int oy,int x,int y) {
 // Vertical gradient plus one diagonal highlight streak.
 float lum=0.75f+0.25f*static_cast<float>(y)/63.f;
 if(((x+y)%64)>28 && ((x+y)%64)<34) lum=std::min(1.f,lum+0.2f);
 put(px,ox+x,oy+y,lum*0.9f,lum*0.95f,lum);
}
} // namespace texDetail
inline AlbedoAtlas buildAlbedoAtlas() {
 AlbedoAtlas atlas;
 atlas.rgba.assign(static_cast<std::size_t>(kAtlasSize)*kAtlasSize*4,255);
 for(int tile=0;tile<kAtlasTileCount;tile++) {
  const int ox=(tile%kAtlasTilesPerSide)*kAtlasTilePx;
  const int oy=(tile/kAtlasTilesPerSide)*kAtlasTilePx;
  for(int y=0;y<kAtlasTilePx;y++) for(int x=0;x<kAtlasTilePx;x++) {
   switch(static_cast<AtlasTile>(tile)) {
    case AtlasTile::Brick: texDetail::brick(atlas.rgba,ox,oy,x,y); break;
    case AtlasTile::Stone: texDetail::stone(atlas.rgba,ox,oy,x,y); break;
    case AtlasTile::Wood: texDetail::wood(atlas.rgba,ox,oy,x,y); break;
    case AtlasTile::Metal: texDetail::metal(atlas.rgba,ox,oy,x,y); break;
    case AtlasTile::Ground: texDetail::ground(atlas.rgba,ox,oy,x,y); break;
    case AtlasTile::Water: texDetail::water(atlas.rgba,ox,oy,x,y); break;
    case AtlasTile::Foliage: texDetail::foliage(atlas.rgba,ox,oy,x,y); break;
    case AtlasTile::Glass: texDetail::glass(atlas.rgba,ox,oy,x,y); break;
   }
  }
 }
 return atlas;
}
} // namespace ramen
