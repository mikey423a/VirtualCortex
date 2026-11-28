#ifdef NDEBUG
#undef NDEBUG // Keep regression checks active in Release builds.
#endif
#include "OfflineGridConfig.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <cstdio>
#include <utility>
int main(){
 const char* path="vc_test_grid_config.txt";
 {std::ofstream f(path); f<<"lane 0 on\nslot 0 1 Amp on\nparam 0 1 drive 0.8\nslot 0 2 Cabinet off\n";}
 auto c=vc::loadOfflineGridConfig(path);
 assert(c.lanes[0] && !c.lanes[1]);
 assert(c.tempoBpm==0.f);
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
 for(const auto& test:std::array<std::pair<const char*,vc::ParallelGrid::Mode>,4>{{
    {"parallel",vc::ParallelGrid::Mode::Parallel},{"series",vc::ParallelGrid::Mode::Series},
    {"dual-mono",vc::ParallelGrid::Mode::DualMono},{"custom",vc::ParallelGrid::Mode::Custom}}}){
  {std::ofstream file(path);file<<"routing "<<test.first<<'\n';}
  assert(vc::loadOfflineGridConfig(path).mode==test.second);
 }
 {
  std::ofstream file(path);
  file<<"route 0 output off\nroute 1 input off\nroute 1 from 0 2\n"
        "route 1 entry 5\nroute 1 channel mono\nroute 1 gain -6\n"
        "route 1 balance -0.25\nroute 1 invert on\nroute-average off\nrouting custom\n";
 }
 c=vc::loadOfflineGridConfig(path);
 const auto& row=c.routing.rows[1];
 assert(c.mode==vc::ParallelGrid::Mode::Custom&&vc::RowRouting::valid(c.routing));
 assert(!c.routing.rows[0].output&&!c.routing.average&&row.output&&row.sources==2u&&row.sourceTaps[0]==2);
 assert(row.entryColumn==5&&row.channel==3&&row.gainDb==-6.f&&row.balance==-.25f&&row.invert);
 for(const char* command:{"route 1 from 2 3","route 1 from 1 2","route 1 from 0 9",
                          "route 1 entry 8","route 1 channel center","route 1 gain nan",
                          "route 1 gain 13","route 1 balance -1.1","route 1 invert true",
                          "route 4 input on","route-average off extra","routing invalid"}){
  {std::ofstream file(path);file<<"routing custom\n"<<command<<'\n';}
  bool rejected=false;
  try{(void)vc::loadOfflineGridConfig(path);}
  catch(const std::exception& error){rejected=std::string(error.what()).find("Grid config line 2:")==0;}
  assert(rejected);
 }
 {std::ofstream file(path);file<<"route 1 input off\nrouting series\n";}
 threw=false;try{(void)vc::loadOfflineGridConfig(path);}catch(const std::exception& error){
  threw=std::string(error.what())=="Grid config line 1: route commands require routing custom";
 }
 assert(threw);
 for(float bpm:{20.f,127.5f,300.f}){
  {std::ofstream file(path);file<<"tempo "<<bpm<<" # whole render tempo\n";}
  assert(vc::loadOfflineGridConfig(path).tempoBpm==bpm);
 }
 for(const char* invalid:{"tempo","tempo 19.99","tempo 300.01","tempo 0","tempo nan","tempo inf","tempo 120 BPM"}){
  {std::ofstream file(path);file<<"lane 0 on\n"<<invalid<<'\n';}
  bool rejected=false;
  try{(void)vc::loadOfflineGridConfig(path);}
  catch(const std::exception& error){
   rejected=std::string(error.what())=="Grid config line 2: expected tempo BPM (20..300)";
  }
  assert(rejected);
 }
 std::remove(path);std::cout<<"grid config tests passed\n";
}
