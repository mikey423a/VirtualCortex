#pragma once
#include "DSP/PortableAudioEngine.h"
#include <array>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iomanip>
#include <vector>

namespace vc {
struct OfflineGridConfig {
 SignalGrid grid;
 ParallelGrid::Mode mode=ParallelGrid::Mode::Parallel;
 RowRouting routing;
 float tempoBpm=0.f; // Zero uses each synced effect's fallback tempo.
 std::array<bool,4> lanes{{false,false,false,false}};
 std::array<std::array<SlotParameters,8>,4> params{};
 std::array<std::array<AdvancedValues,8>,4> advanced{};
 std::array<std::array<std::string,8>,4> neuralPaths{};
};
inline BlockType parseBlockName(const std::string& name) {
 if(name=="Gate") return BlockType::Gate;
 if(name=="Amp") return BlockType::Amp;
 if(name=="Cabinet") return BlockType::Cabinet;
 if(name=="EQ") return BlockType::EQ;
 if(name=="Delay") return BlockType::Delay;
 if(name=="Reverb") return BlockType::Reverb;
 if(name=="Tremolo") return BlockType::Tremolo;
 if(name=="Compressor") return BlockType::Compressor;
 if(name=="Overdrive") return BlockType::Overdrive;
 if(name=="Distortion") return BlockType::Distortion;
 if(name=="Chorus") return BlockType::Chorus;
 if(name=="Flanger") return BlockType::Flanger;
 if(name=="Phaser") return BlockType::Phaser;
 if(name=="Wah") return BlockType::Wah;
 if(name=="BitCrusher") return BlockType::BitCrusher;
 if(name=="Vibrato") return BlockType::Vibrato;
 if(name=="RingModulator") return BlockType::RingModulator;
 if(name=="Gain") return BlockType::Gain;
 if(name=="LowHighCut") return BlockType::LowHighCut;
 if(name=="ToneEQ") return BlockType::ToneEQ;
 if(name=="RoomReverb") return BlockType::RoomReverb;
 if(name=="Empty") return BlockType::Empty;
 for(int type=firstAdvanced;type<=lastAdvanced;++type)
  if(name==advancedDefinitions[type-firstAdvanced].name)return static_cast<BlockType>(type);
 throw std::runtime_error("Unknown effect: "+name);
}
inline bool readOfflineSwitch(std::istream& stream,bool& value) {
 std::string word;
 if(!(stream>>word)||(word!="on"&&word!="off"))return false;
 value=word=="on";
 return true;
}

inline bool readOfflineRoute(std::istream& stream,RowRouting& routing) {
 std::size_t row=0;
 std::string control;
 if(!(stream>>row>>control)||row>=routing.rows.size())return false;
 auto& route=routing.rows[row];
 if(control=="from"){
  std::size_t source=0;
  int tap=0;
  if(!(stream>>source>>tap)||source>=row||tap<0||tap>8)return false;
  route.sources|=2u<<source;
  route.sourceTaps[source]=tap;
  return true;
 }
 if(control=="input"){
  bool include=false;
  if(!readOfflineSwitch(stream,include))return false;
  if(include)route.sources|=1u;
  else route.sources&=~1u;
  return true;
 }
 if(control=="output")return readOfflineSwitch(stream,route.output);
 if(control=="invert")return readOfflineSwitch(stream,route.invert);
 if(control=="entry")return static_cast<bool>(stream>>route.entryColumn);
 if(control=="gain")return static_cast<bool>(stream>>route.gainDb);
 if(control=="balance")return static_cast<bool>(stream>>route.balance);
 if(control=="channel"){
  std::string channel;
  if(!(stream>>channel))return false;
  const std::array<std::string_view,4> names{"stereo","left","right","mono"};
  const auto match=std::find(names.begin(),names.end(),channel);
  if(match==names.end())return false;
  route.channel=static_cast<int>(match-names.begin());
  return true;
 }
 return false;
}

// Text format: routing <parallel|series|dual-mono|custom> (parallel is default).
// Custom mixer: route <row> <control> <value>; route <row> from <earlier row> <tap>.
// route-average <on|off> controls whether the custom mixer averages its inputs/outputs.
// tempo <20..300 BPM> supplies tempo to all synced effects in the render.
// lane <0-3> <on|off>; slot <row> <column> <effect> <on|off>;
// param <row> <column> <drive|mix|time|feedback|rate|depth> <0..1>.
// Quote effect names with spaces. Advanced blocks accept
// advanced <row> <column> <control ID> <native value>, including 0/1 toggles.
// repeatFx is an optional param accepting 0 or 1.
// Comments start with '#'. Parsing is strict and transactional.
inline OfflineGridConfig loadOfflineGridConfig(const std::string& path) {
 std::ifstream in(path);
 if(!in) throw std::runtime_error("Cannot open grid configuration: "+path);
 OfflineGridConfig result;
 struct AdvancedSetting {
  std::size_t line,row,col;
  std::string id;
  float value;
 };
 std::vector<AdvancedSetting> advancedSettings;
 std::string line;
 std::size_t lineNumber=0,firstRouteLine=0;
 auto fail=[&](const std::string& msg) -> void { throw std::runtime_error("Grid config line "+std::to_string(lineNumber)+": "+msg); };
 while(std::getline(in,line)) {
  ++lineNumber;
  const auto comment=line.find('#');
  if(comment!=std::string::npos) line.erase(comment);
  std::istringstream stream(line);
  std::string command;
  if(!(stream>>command)) continue;
  std::size_t row=0,col=0;
  std::string arg,extra;
  if(command=="tempo"){
   float bpm=0.f;
   if(!(stream>>bpm)||(stream>>extra)||!std::isfinite(bpm)||bpm<20.f||bpm>300.f)
    fail("expected tempo BPM (20..300)");
   result.tempoBpm=bpm;
  }else if(command=="routing"){
   if(!(stream>>arg)||(stream>>extra))fail("expected routing parallel|series|dual-mono|custom");
   if(arg=="parallel")result.mode=ParallelGrid::Mode::Parallel;
   else if(arg=="series")result.mode=ParallelGrid::Mode::Series;
   else if(arg=="dual-mono")result.mode=ParallelGrid::Mode::DualMono;
   else if(arg=="custom")result.mode=ParallelGrid::Mode::Custom;
   else fail("unknown routing mode: "+arg);
  }else if(command=="route"||command=="route-average"){
   const bool valid=command=="route"?readOfflineRoute(stream,result.routing):
                                     readOfflineSwitch(stream,result.routing.average);
   if(!valid||(stream>>extra)||!RowRouting::valid(result.routing))fail("invalid custom route");
   if(firstRouteLine==0)firstRouteLine=lineNumber;
  }else if(command=="lane") {
   if(!(stream>>row>>arg) || (stream>>extra) || row>=4 || (arg!="on"&&arg!="off")) fail("expected lane ROW on|off");
   result.lanes[row]=(arg=="on");
  } else if(command=="slot") {
   std::string state;
   if(!(stream>>row>>col>>std::quoted(arg)>>state) || (stream>>extra) || !SignalGrid::valid(row,col) || (state!="on"&&state!="off")) fail("expected slot ROW COL EFFECT on|off");
   try { result.grid.set(row,col,{parseBlockName(arg),state=="on"}); }
   catch(const std::exception& e) { fail(e.what()); }
  } else if(command=="neural") {
   if(!(stream>>row>>col>>arg) || (stream>>extra) || !SignalGrid::valid(row,col)) fail("expected neural ROW COL MODEL_PATH");
   const auto modelPath=std::filesystem::path(arg);
   result.neuralPaths[row][col]=(modelPath.is_absolute()?modelPath:std::filesystem::absolute(std::filesystem::path(path)).parent_path()/modelPath).lexically_normal().string();
  } else if(command=="advanced") {
   float value=0.f;
   if(!(stream>>row>>col>>arg>>value) || (stream>>extra) || !SignalGrid::valid(row,col) || !std::isfinite(value))
    fail("expected advanced ROW COL CONTROL_ID VALUE");
   advancedSettings.push_back({lineNumber,row,col,arg,value});
  } else if(command=="param") {
   float value=0.f;
   if(!(stream>>row>>col>>arg>>value) || (stream>>extra) || !SignalGrid::valid(row,col) || !std::isfinite(value) || value<0.f || value>1.f) fail("expected param ROW COL NAME VALUE (0..1)");
   auto& p=result.params[row][col];
   if(arg=="drive") p.drive=value;
   else if(arg=="mix") p.mix=value;
   else if(arg=="time") p.time=value;
   else if(arg=="feedback") p.feedback=value;
   else if(arg=="rate") p.rate=value;
   else if(arg=="depth") p.depth=value;
   else if(arg=="repeatFx" && (value==0.f||value==1.f)) p.repeatFx=value==1.f;
   else fail("unknown parameter: "+arg);
  } else fail("unknown command: "+command);
 }
 if(!in.eof() && in.fail()) throw std::runtime_error("Error reading grid configuration");
 if(firstRouteLine&&result.mode!=ParallelGrid::Mode::Custom){
  lineNumber=firstRouteLine;
  fail("route commands require routing custom");
 }
 for(std::size_t r=0;r<4;++r)for(std::size_t c=0;c<8;++c)
  if(!result.neuralPaths[r][c].empty() && (result.grid.get(r,c)->type!=BlockType::Amp || !result.grid.get(r,c)->enabled))
   throw std::runtime_error("Neural model requires an enabled Amp block at row "+std::to_string(r)+" column "+std::to_string(c));
 for(std::size_t r=0;r<4;++r)for(std::size_t c=0;c<8;++c)
  result.advanced[r][c]=advancedDefaults(static_cast<int>(result.grid.get(r,c)->type));
 for(const auto& setting:advancedSettings){
  lineNumber=setting.line;
  const auto type=static_cast<int>(result.grid.get(setting.row,setting.col)->type);
  if(!isAdvanced(type))fail("advanced control requires an advanced effect in this slot");
  const auto& definition=advancedDefinitions[type-firstAdvanced];
  const auto begin=definition.controls.begin();
  const auto end=begin+definition.count;
  const auto control=std::find_if(begin,end,[&](const auto& item){return setting.id==item.id;});
  if(control==end)fail("unknown control for "+std::string(definition.name)+": "+setting.id);
  if(setting.value<control->low || setting.value>control->high ||
      (control->toggle&&setting.value!=0.f&&setting.value!=1.f))
   fail("value out of range for "+setting.id);
  result.advanced[setting.row][setting.col][control-begin]=setting.value;
 }
 return result;
}
}
