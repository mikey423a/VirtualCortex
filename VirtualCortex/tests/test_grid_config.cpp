#ifdef NDEBUG
#undef NDEBUG // Keep regression checks active in Release builds.
#endif
#include "OfflineGridConfig.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <cstdio>
int main(){
 const char* path="vc_test_grid_config.txt";
 {std::ofstream f(path); f<<"lane 0 on\nslot 0 1 Amp on\nparam 0 1 drive 0.8\nslot 0 2 Cabinet off\n";}
 auto c=vc::loadOfflineGridConfig(path);
 assert(c.lanes[0] && !c.lanes[1]);
 assert(c.grid.get(0,1)->type==vc::BlockType::Amp);
 assert(!c.grid.get(0,2)->enabled);
 assert(c.params[0][1].drive==0.8f);
 {std::ofstream f(path); f<<"lane 4 on\n";}
 bool threw=false;try{(void)vc::loadOfflineGridConfig(path);}catch(const std::exception&){threw=true;}assert(threw);
 {std::ofstream f(path); f<<"param 0 0 drive nan\n";}
 threw=false;try{(void)vc::loadOfflineGridConfig(path);}catch(const std::exception&){threw=true;}assert(threw);
 {std::ofstream f(path); f<<"slot 0 0 Unknown on\n";}
 threw=false;try{(void)vc::loadOfflineGridConfig(path);}catch(const std::exception&){threw=true;}assert(threw);
 for(int type=vc::firstAdvanced;type<=vc::lastAdvanced;++type)
  assert(vc::parseBlockName(vc::advancedDefinitions[type-vc::firstAdvanced].name)==static_cast<vc::BlockType>(type));
 {
  std::ofstream file(path);
  file<<"advanced 0 0 ppShortDelay 1\n"
        "lane 0 on\n"
        "slot 0 0 \"Polyphonic Pitch Shift\" on\n"
        "advanced 0 0 ppTranspose -7\n"
        "slot 0 1 \"Tape Echo\" off\n"
        "advanced 0 1 teTime 25\n";
 }
 c=vc::loadOfflineGridConfig(path);
 assert(c.grid.get(0,0)->type==vc::BlockType::PolyphonicPitchShift);
 assert(c.advanced[0][0][0]==-7.f&&c.advanced[0][0][1]==1.f&&c.advanced[0][0][2]==1.f);
 assert(c.grid.get(0,1)->type==vc::BlockType::TapeEcho&&!c.grid.get(0,1)->enabled);
 assert(c.advanced[0][1][0]==25.f);
 for(const char* command:{"advanced 0 0 ppShortDelay .6","advanced 0 0 ppTranspose -13",
                          "advanced 0 0 ppMix nan","advanced 0 0 teTime 100",
                          "advanced 0 1 ppMix 0","advanced 4 2 ppShortDelay 1"}){
  {std::ofstream file(path);file<<"slot 0 0 \"Polyphonic Pitch Shift\" on\n"<<command<<'\n';}
  bool rejected=false;
  try{(void)vc::loadOfflineGridConfig(path);}
  catch(const std::exception& error){rejected=std::string(error.what()).find("Grid config line 2:")==0;}
  assert(rejected);
 }
 std::remove(path);std::cout<<"grid config tests passed\n";
}
