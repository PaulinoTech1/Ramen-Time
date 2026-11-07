#include <fstream>
#include <iostream>
#include <sstream>
#include <cstdlib>
namespace { long checks=0; void require(bool v,const char* why){++checks;if(!v){std::cerr<<"music assets assertion failed: "<<why<<'\n';std::exit(1);}} std::string read(const char* path){std::ifstream f(path,std::ios::binary);require(bool(f),"bundled asset/license/attribution exists");std::ostringstream out;out<<f.rdbuf();return out.str();} }
int main(){
 for(const char* p:{"app/src/main/assets/music/medieval-fair-loop.ogg","app/src/main/assets/music/hope-battle.ogg"}){const auto s=read(p);require(s.size()>300000 && s.substr(0,4)=="OggS" && s.find(std::string("\x01" "vorbis",7))!=std::string::npos,"real Ogg Vorbis asset, not a fake placeholder");}
 const auto license=read("app/src/main/assets/music/licenses/CC0-1.0.txt");require(license.find("CC0 1.0 Universal")!=std::string::npos && license.find("Public License Fallback")!=std::string::npos,"full original CC0 legal code bundled");
 for(const char* p:{"app/src/main/assets/music/licenses/market-source.html","app/src/main/assets/music/licenses/fight-source.html"}){const auto s=read(p);require(s.find("creativecommons.org/publicdomain/zero/1.0/")!=std::string::npos && s.find("CC0")!=std::string::npos,"verified source page actually licenses file CC0");}
 for(const char* p:{"app/src/main/assets/music/NOTICE.txt","docs/music-attribution.md"}){const auto s=read(p);require(s.find("Woli34")!=std::string::npos && s.find("MintoDog")!=std::string::npos && s.find("https://opengameart.org/")!=std::string::npos,"authors/source URLs/attribution retained");}
 std::cout<<"music-assets checks="<<checks<<" PASS; actual Ogg Vorbis files, source-license evidence and CC0 legal/attribution texts; no device playback claim\n";
}