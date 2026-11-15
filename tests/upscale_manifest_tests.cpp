#include "gameplay/upscale/manifest.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"upscale manifest assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen::upscale;
const std::string kGood=
 "RTUPSCALE 1\n"
 "name=spatial2x-v1\n"
 "build=20261114a\n"
 "input_size=1496x672\n"
 "output_size=2992x1344\n"
 "output_kind=residual\n"
 "input=colour f32 3 0 1\n"
 "output=f32 3 -1 1\n";
std::string crlf(const std::string& text) { std::string out; for(char c:text) { if(c=='\n') out+='\r'; out+=c; } return out; }
// Replace the first line starting with `key` by `line` (empty `line` removes it).
std::string edit(const std::string& key,const std::string& line) {
 std::string out; std::size_t at=0; bool done=false;
 while(at<kGood.size()) {
  const auto end=kGood.find('\n',at); const auto current=kGood.substr(at,end-at);
  if(!done && current.rfind(key,0)==0) { done=true; if(!line.empty()) out+=line+"\n"; }
  else out+=current+"\n";
  at=end+1;
 }
 return out;
}
bool rejected(const std::string& text) { return !parseManifest(text).has_value(); }
} // namespace
int main() {
 // --- The reference manifest ---
 {
  const auto m=parseManifest(kGood);
  require(m.has_value(),"the reference manifest parses");
  require(m->name=="spatial2x-v1" && m->build=="20261114a","name and build are read");
  require(m->inputWidth==1496 && m->inputHeight==672 && m->outputWidth==2992 && m->outputHeight==1344 && m->scale()==2,"sizes and scale are read");
  require(m->outputKind==OutputKind::Residual,"output kind is read");
  require(m->inputMask==slotBit(Slot::Colour),"only colour is requested");
  require(m->inputs[0].type==TensorType::F32 && m->inputs[0].channels==3 && m->inputs[0].minimum==0 && m->inputs[0].maximum==1,"colour tensor spec is read");
  require(m->output.type==TensorType::F32 && m->output.channels==3 && m->output.minimum==-1 && m->output.maximum==1,"output tensor spec is read");
 }
 // --- Line endings ---
 require(parseManifest(crlf(kGood)).has_value(),"CRLF line endings parse");
 require(parseManifest(kGood.substr(0,kGood.size()-1)).has_value(),"a missing final newline parses");
 require(parseManifest(crlf(kGood).substr(0,crlf(kGood).size()-2)).has_value(),"CRLF with a missing final newline parses");
 // --- Several inputs ---
 {
  const auto m=parseManifest(kGood+"input=depth f32 1 0 1\n");
  require(m.has_value() && m->inputMask==(slotBit(Slot::Colour)|slotBit(Slot::Depth)),"colour and depth are both requested");
  require(m->inputs[static_cast<std::size_t>(Slot::Depth)].channels==1,"the depth tensor spec lands in the depth slot");
  const auto all=parseManifest(kGood+"input=depth f32 1 0 1\ninput=motion f16 2 -1 1\ninput=previous_output u8 3 0 255\ninput=normals i8 3 -127 127\ninput=albedo u8 3 0 255\ninput=indirect_lighting f16 3 0 64\n");
  require(all.has_value() && all->inputMask==(1u<<kSlotCount)-1u,"every slot name and tensor type is accepted");
  const auto colourOutput=parseManifest(edit("output_kind","output_kind=colour"));
  require(colourOutput.has_value() && colourOutput->outputKind==OutputKind::Colour,"a full-colour output kind is accepted");
  const auto unit=parseManifest(edit("output_size","output_size=1496x672"));
  require(unit.has_value() && unit->scale()==1,"scale 1 is accepted");
 }
 // --- Rejections ---
 require(rejected(""),"empty text is rejected");
 require(rejected(edit("RTUPSCALE","RTUPSCALE 2")),"an unknown contract version is rejected");
 require(rejected(edit("RTUPSCALE","RTUPSCALE")),"a header without a version is rejected");
 require(rejected(edit("RTUPSCALE","UPSCALE 1")),"a wrong magic is rejected");
 require(rejected(std::string(kManifestMaxBytes+1,'x')),"an oversized manifest is rejected");
 require(rejected(kGood+"colour_space=srgb\n"),"an unknown key is rejected");
 require(rejected(kGood+"name=other\n"),"a duplicate key is rejected");
 require(rejected(kGood+"input=colour f32 3 0 1\n"),"a duplicate slot is rejected");
 for(const char* key:{"name","build","input_size","output_size","output_kind","output="}) require(rejected(edit(key,"")),"a missing key is rejected");
 require(rejected(edit("input=","input=depth f32 1 0 1")),"a manifest without a colour input is rejected");
 require(rejected(edit("name","name=")),"an empty name is rejected");
 require(rejected(edit("name","name="+std::string(65,'a'))),"an overlong name is rejected");
 require(rejected(edit("name","name=spatial 2x")),"a name with a space is rejected");
 require(rejected(edit("build","build=../x")),"a build id with a path separator is rejected");
 require(rejected(edit("input_size","input_size=15x672")),"an undersized dimension is rejected");
 require(rejected(edit("output_size","output_size=8193x1344")),"an oversized dimension is rejected");
 require(rejected(edit("input_size","input_size=1496")),"a size without both axes is rejected");
 require(rejected(edit("input_size","input_size=-1496x672")),"a negative dimension is rejected");
 require(rejected(edit("output_size","output_size=2992x1345")),"an output that is not an integer multiple is rejected");
 require(rejected(edit("output_size","output_size=2992x2016")),"different scale factors per axis are rejected");
 require(rejected(edit("output_size","output_size=7480x3360")),"a scale above the maximum is rejected");
 require(rejected(edit("output_size","output_size=748x336")),"an output smaller than the input is rejected");
 require(rejected(edit("output_kind","output_kind=delta")),"an unknown output kind is rejected");
 require(rejected(edit("input=","input=color f32 3 0 1")),"an unknown slot name is rejected");
 require(rejected(edit("input=","input=colour f64 3 0 1")),"an unknown tensor type is rejected");
 require(rejected(edit("input=","input=colour f32 0 0 1")),"zero channels are rejected");
 require(rejected(edit("input=","input=colour f32 5 0 1")),"more than four channels are rejected");
 require(rejected(edit("input=","input=colour f32 3 1 0")),"a reversed value range is rejected");
 require(rejected(edit("input=","input=colour f32 3 1 1")),"an empty value range is rejected");
 require(rejected(edit("input=","input=colour f32 3 0 nan")),"a non-finite range is rejected");
 require(rejected(edit("input=","input=colour f32 3 0 inf")),"an infinite range is rejected");
 require(rejected(edit("input=","input=colour f32 3 0")),"a short tensor spec is rejected");
 require(rejected(edit("input=","input=colour f32 3 0 1 9")),"trailing characters on a tensor line are rejected");
 require(rejected(edit("input_size","input_size=1496x672x")),"trailing characters on a size are rejected");
 require(rejected(edit("build","build")),"a line without '=' is rejected");
 std::cout<<"upscale manifest tests passed: "<<checks<<" checks\n";
 return 0;
}
