#pragma once
// Upscaler model manifest (contract version 1). Each compiled model ships with
// one of these text files declaring which frame-bundle slots it reads, its
// input and output sizes, and its tensor layouts. Pure parsing: no GL, JNI,
// Android or ML dependency. See docs/superpowers/specs/2026-11-14-tpu-upscaler-design.md.
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
namespace ramen::upscale {
inline constexpr int kContractVersion=1;
inline constexpr std::size_t kManifestMaxBytes=4096;
inline constexpr int kMinDimension=16,kMaxDimension=8192,kMaxScale=4;
inline constexpr std::size_t kMaxNameLength=64;
enum class Slot : std::uint8_t { Colour, Depth, Motion, PreviousOutput, Normals, Albedo, IndirectLighting, Count };
inline constexpr std::size_t kSlotCount=static_cast<std::size_t>(Slot::Count);
inline constexpr std::array<std::string_view,kSlotCount> kSlotNames{{"colour","depth","motion","previous_output","normals","albedo","indirect_lighting"}};
constexpr std::uint32_t slotBit(Slot s) { return 1u<<static_cast<unsigned>(s); }
enum class OutputKind : std::uint8_t { Colour, Residual };
enum class TensorType : std::uint8_t { F32, F16, U8, I8 };
struct TensorSpec { TensorType type{}; int channels{}; float minimum{},maximum{}; };
struct Manifest {
 std::string name,build;
 std::uint32_t inputMask{};                  // slotBit() of every slot the model reads
 std::array<TensorSpec,kSlotCount> inputs{}; // valid where inputMask has the bit
 TensorSpec output{};
 OutputKind outputKind{};
 int inputWidth{},inputHeight{},outputWidth{},outputHeight{};
 int scale() const { return inputWidth>0?outputWidth/inputWidth:0; }
};
namespace detail {
// Whole-token parses: any trailing character is a failure.
inline bool parseInt(std::string_view s,int& out) {
 if(s.empty()) return false;
 const auto r=std::from_chars(s.data(),s.data()+s.size(),out);
 return r.ec==std::errc{} && r.ptr==s.data()+s.size();
}
inline bool parseFloat(std::string_view s,float& out) {
 if(s.empty()) return false;
 const auto r=std::from_chars(s.data(),s.data()+s.size(),out);
 return r.ec==std::errc{} && r.ptr==s.data()+s.size() && std::isfinite(out);
}
inline bool validIdentifier(std::string_view s) {
 if(s.empty() || s.size()>kMaxNameLength) return false;
 for(char c:s) if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='.'||c=='_'||c=='-')) return false;
 return true;
}
inline bool parseSize(std::string_view s,int& w,int& h) {
 const auto x=s.find('x');
 if(x==std::string_view::npos) return false;
 if(!parseInt(s.substr(0,x),w) || !parseInt(s.substr(x+1),h)) return false;
 return w>=kMinDimension && w<=kMaxDimension && h>=kMinDimension && h<=kMaxDimension;
}
// Splits on single spaces into exactly `count` tokens; anything else fails.
template<std::size_t N> bool splitTokens(std::string_view s,std::array<std::string_view,N>& out) {
 for(std::size_t i=0;i<N;i++) {
  const auto space=s.find(' ');
  if(i+1<N) { if(space==std::string_view::npos) return false; out[i]=s.substr(0,space); s.remove_prefix(space+1); }
  else { if(space!=std::string_view::npos) return false; out[i]=s; }
  if(out[i].empty()) return false;
 }
 return true;
}
inline bool parseTensor(std::string_view type,std::string_view channels,std::string_view lo,std::string_view hi,TensorSpec& out) {
 if(type=="f32") out.type=TensorType::F32; else if(type=="f16") out.type=TensorType::F16; else if(type=="u8") out.type=TensorType::U8; else if(type=="i8") out.type=TensorType::I8; else return false;
 if(!parseInt(channels,out.channels) || out.channels<1 || out.channels>4) return false;
 if(!parseFloat(lo,out.minimum) || !parseFloat(hi,out.maximum)) return false;
 return out.minimum<out.maximum;
}
}
// Returns the manifest, or nullopt if the text violates any rule of contract version 1.
inline std::optional<Manifest> parseManifest(std::string_view text) {
 if(text.empty() || text.size()>kManifestMaxBytes) return std::nullopt;
 Manifest m; bool header=false,name=false,build=false,inputSize=false,outputSize=false,outputKind=false,output=false;
 while(!text.empty()) {
  const auto end=text.find('\n');
  std::string_view line=text.substr(0,end);
  text.remove_prefix(end==std::string_view::npos?text.size():end+1);
  if(!line.empty() && line.back()=='\r') line.remove_suffix(1);
  if(!header) {
   constexpr std::string_view magic="RTUPSCALE ";
   int version=0;
   if(line.substr(0,magic.size())!=magic || !detail::parseInt(line.substr(magic.size()),version) || version!=kContractVersion) return std::nullopt;
   header=true; continue;
  }
  if(line.empty()) continue;
  const auto eq=line.find('=');
  if(eq==std::string_view::npos) return std::nullopt;
  const auto key=line.substr(0,eq),value=line.substr(eq+1);
  if(key=="name") { if(name || !detail::validIdentifier(value)) return std::nullopt; m.name=value; name=true; }
  else if(key=="build") { if(build || !detail::validIdentifier(value)) return std::nullopt; m.build=value; build=true; }
  else if(key=="input_size") { if(inputSize || !detail::parseSize(value,m.inputWidth,m.inputHeight)) return std::nullopt; inputSize=true; }
  else if(key=="output_size") { if(outputSize || !detail::parseSize(value,m.outputWidth,m.outputHeight)) return std::nullopt; outputSize=true; }
  else if(key=="output_kind") {
   if(outputKind) return std::nullopt;
   if(value=="colour") m.outputKind=OutputKind::Colour; else if(value=="residual") m.outputKind=OutputKind::Residual; else return std::nullopt;
   outputKind=true;
  }
  else if(key=="input") {
   std::array<std::string_view,5> t{};
   if(!detail::splitTokens(value,t)) return std::nullopt;
   std::size_t slot=kSlotCount;
   for(std::size_t i=0;i<kSlotCount;i++) if(kSlotNames[i]==t[0]) slot=i;
   if(slot==kSlotCount || (m.inputMask&(1u<<slot))!=0) return std::nullopt;
   if(!detail::parseTensor(t[1],t[2],t[3],t[4],m.inputs[slot])) return std::nullopt;
   m.inputMask|=1u<<slot;
  }
  else if(key=="output") {
   std::array<std::string_view,4> t{};
   if(output || !detail::splitTokens(value,t) || !detail::parseTensor(t[0],t[1],t[2],t[3],m.output)) return std::nullopt;
   output=true;
  }
  else return std::nullopt;
 }
 if(!header || !name || !build || !inputSize || !outputSize || !outputKind || !output) return std::nullopt;
 if((m.inputMask&slotBit(Slot::Colour))==0) return std::nullopt;
 const int scale=m.outputWidth/m.inputWidth;
 if(scale<1 || scale>kMaxScale || m.outputWidth!=m.inputWidth*scale || m.outputHeight!=m.inputHeight*scale) return std::nullopt;
 return m;
}
}
