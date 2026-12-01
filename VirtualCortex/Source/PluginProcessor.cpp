#include "DSP/CabinetIRWav.h"
#include "DSP/CoreDSP.h"
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ShredLeadRig.h"
#include <cmath>
#include <cstdint>

VirtualCortexProcessor::VirtualCortexProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                  .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   parameters(*this,nullptr,"PARAMETERS",makeLayout()) {
 gridNotes.fill(-1);
 cached.gate=parameters.getRawParameterValue("gate");
 cached.drive=parameters.getRawParameterValue("drive");
 cached.ampBias=parameters.getRawParameterValue("ampBias");
 cached.inputHP=parameters.getRawParameterValue("inputHP");
 cached.tone=parameters.getRawParameterValue("tone");
 cached.level=parameters.getRawParameterValue("level");
 cached.cab=parameters.getRawParameterValue("cab");
 cached.cabCut=parameters.getRawParameterValue("cabCut");
 cached.delayTime=parameters.getRawParameterValue("delayTime");
 cached.delayFeedback=parameters.getRawParameterValue("delayFeedback");
 cached.delayMix=parameters.getRawParameterValue("delayMix");
 cached.reverbMix=parameters.getRawParameterValue("reverbMix");
 cached.tremRate=parameters.getRawParameterValue("tremRate");
 cached.tremDepth=parameters.getRawParameterValue("tremDepth");
 cached.outputTrim=parameters.getRawParameterValue("outputTrim");
 cached.eqLow=parameters.getRawParameterValue("eqLow");
 cached.eqMid=parameters.getRawParameterValue("eqMid");
 cached.eqHigh=parameters.getRawParameterValue("eqHigh");
 cached.gateOn=parameters.getRawParameterValue("gateOn");
 cached.ampOn=parameters.getRawParameterValue("ampOn");
 cached.cabOn=parameters.getRawParameterValue("cabOn");
 cached.delayOn=parameters.getRawParameterValue("delayOn");
 cached.reverbOn=parameters.getRawParameterValue("reverbOn");
 cached.tremOn=parameters.getRawParameterValue("tremOn");
 cached.eqOn=parameters.getRawParameterValue("eqOn");
 cached.bypass=parameters.getRawParameterValue("bypass");
 cached.irOn=parameters.getRawParameterValue("irOn");
 cached.gridMode=parameters.getRawParameterValue("gridMode");
 for(std::size_t i=0;i<stereoParameters.size();++i)stereoParameters[i]=parameters.getRawParameterValue(vc::stereoDelayIDs[i]);
 for(std::size_t i=0;i<stereoFlags.size();++i)stereoFlags[i]=parameters.getRawParameterValue(vc::stereoDelayFlagIDs[i]);
 for(std::size_t i=0;i<reverbParameters.size();++i)reverbParameters[i]=parameters.getRawParameterValue(vc::stereoReverbIDs[i]);
 const char* mhIDs[]={"mh1Time","mh1Level","mh1Pan","mh1Feedback","mh2Time","mh2Level","mh2Pan","mh2Feedback","mh3Time","mh3Level","mh3Pan","mh3Feedback","mh4Time","mh4Level","mh4Pan","mh4Feedback","mhMix"};for(std::size_t i=0;i<17;++i)mhParameters[i]=parameters.getRawParameterValue(mhIDs[i]);mhEnabled=parameters.getRawParameterValue("mhOn");
 const char* tempoIDs[]={"ieBpm","ieBeats","ieSync","scBpm","scBeats","scSync"};for(std::size_t i=0;i<6;++i)sequenceTempo[i]=parameters.getRawParameterValue(tempoIDs[i]);
 const char* trackingIDs[]={"syMix","syTranspose","syDetune","syCutoff","syResonance","syAttack","syRelease","syGlide","syWave","syGate","scBits","scRate","scCutoff","scStepMs","scDepth","scMix","scMode","scStutterMs","scStutter","scStep1","scStep2","scStep3","scStep4","scStep5","scStep6"};for(std::size_t i=0;i<25;++i)trackingParameters[i]=parameters.getRawParameterValue(trackingIDs[i]);
 const char* trackingFlagIDs[]={"syOn","syMidi","scOn","scPitch"};for(std::size_t i=0;i<4;++i)trackingFlags[i]=parameters.getRawParameterValue(trackingFlagIDs[i]);
 const char* creativeIDs[]={"ieTime","ieFeedback","ieA","ieB","ieStep","ieCutoff","ieMix","llLevel","llRate","llCutoff"};for(std::size_t i=0;i<10;++i)creativeParameters[i]=parameters.getRawParameterValue(creativeIDs[i]);
 const char* creativeFlagIDs[]={"ieOn","llOn","llReverse"};for(std::size_t i=0;i<3;++i)creativeFlags[i]=parameters.getRawParameterValue(creativeFlagIDs[i]);
 reverbEnabled=parameters.getRawParameterValue("stereoReverbOn");
 reverbPreGlide=parameters.getRawParameterValue("srPreGlide");
 reverbDetailRead=parameters.getRawParameterValue("srDetailRead");

 vc::SignalGrid grid;
 grid.set(0,0,{vc::BlockType::Gate,true});grid.set(0,1,{vc::BlockType::Amp,true});
 grid.set(0,2,{vc::BlockType::Cabinet,true});grid.set(1,0,{vc::BlockType::Amp,true});
 grid.set(1,1,{vc::BlockType::EQ,true});grid.set(1,2,{vc::BlockType::Delay,true});
 grid.set(1,3,{vc::BlockType::Reverb,true});
 const auto bytes=vc::encodeGrid(grid);
 for(std::size_t r=0;r<4;++r){std::uint64_t packed=0;
  for(std::size_t c=0;c<8;++c)packed|=std::uint64_t(bytes[2+r*8+c])<<(c*8);
  gridRows[r].store(packed);
 }
}

vc::SignalGrid VirtualCortexProcessor::getEditableGrid() const noexcept {
 vc::GridBytes bytes{};bytes[0]='V';bytes[1]=2;
 for(std::size_t r=0;r<4;++r){auto packed=gridRows[r].load(std::memory_order_acquire);
  for(std::size_t c=0;c<8;++c)bytes[2+r*8+c]=static_cast<std::uint8_t>(packed>>(c*8));
 }
 vc::SignalGrid grid;vc::decodeGrid(bytes,grid);return grid;
}
bool VirtualCortexProcessor::swapGridSlots(int ar,int ac,int br,int bc){
 if(ar<0||ac<0||br<0||bc<0||!vc::SignalGrid::valid(ar,ac)||!vc::SignalGrid::valid(br,bc))return false;
 if(ar==br&&ac==bc)return true;
 std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
 std::lock_guard<std::mutex> assets(assetMutex);
 // Drain queued updates before transferring their destination state.
 for(int i=0;i<32;++i){commitPendingGridIR();commitPendingNeuralModels();}
 const auto grid=getEditableGrid();const auto a=*grid.get(ar,ac),b=*grid.get(br,bc);
 const auto pa=getGridSlotParameters(ar,ac),pb=getGridSlotParameters(br,bc);
 gridAudio.swapSlots(ar,ac,br,bc);updateNamStatus();
 setGridSlotParameters(ar,ac,pb);setGridSlotParameters(br,bc,pa);
 auto& aa=advancedControls[ar][ac];auto& ab=advancedControls[br][bc];
 const auto va=aa.load();aa.store(ab.load());ab.store(va);
 const int ta=aa.type.load();aa.type=ab.type.load();ab.type=ta;
 const unsigned ca=aa.commands.exchange(0),cb=ab.commands.exchange(0);aa.commands=cb;ab.commands=ca;
 const unsigned sa=aa.status.load();aa.status=ab.status.load();ab.status=sa;
 std::swap(gridIRPaths[ar][ac],gridIRPaths[br][bc]);std::swap(gridNeuralPaths[ar][ac],gridNeuralPaths[br][bc]);
 setGridBlock(ar,ac,b);setGridBlock(br,bc,a);
 {std::lock_guard<std::mutex> lock(sceneMutex);
  for(auto& scene:scenes)if(scene.isValid()){
   auto copy=scene.createCopy();
   for(auto slot:copy)if(slot.hasType("Slot")){
    const int row=slot.getProperty("row",-1),col=slot.getProperty("col",-1);
    if(row==ar&&col==ac){slot.setProperty("row",br,nullptr);slot.setProperty("col",bc,nullptr);}
    else if(row==br&&col==bc){slot.setProperty("row",ar,nullptr);slot.setProperty("col",ac,nullptr);}
   }
   scene=copy;
  }
 }
 return true;
}
bool VirtualCortexProcessor::setGridBlock(std::size_t row,std::size_t col,vc::BlockSlot slot) noexcept {
 if(!vc::SignalGrid::valid(row,col)||!vc::SignalGrid::validType(slot.type))return false;
 std::lock_guard<std::recursive_mutex> lock(gridMoveMutex);
 try{gridAudio.prepareAdvancedSlot(row,col,(int)slot.type);}catch(...){return false;}
 auto& controls=advancedControls[row][col];
 if(controls.type.load()!=(int)slot.type){controls.store(vc::advancedDefaults((int)slot.type));controls.commands=0;controls.status=0;controls.type=(int)slot.type;}
 const std::uint64_t shift=col*8;const std::uint64_t mask=std::uint64_t(255)<<shift;
 const std::uint64_t value=std::uint64_t(static_cast<std::uint8_t>(slot.type)|(slot.enabled?128:0))<<shift;
 auto previous=gridRows[row].load(std::memory_order_relaxed);
 while(!gridRows[row].compare_exchange_weak(previous,(previous&~mask)|value,std::memory_order_release,std::memory_order_relaxed)){}
 return true;
}
unsigned VirtualCortexProcessor::availableParallelRows(int source,int column,int mode) const {
 std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
 std::lock_guard<std::mutex> routes(rowRoutingMutex);
 return availableParallelRowsLocked(source,column,mode);
}

unsigned VirtualCortexProcessor::availableParallelRowsLocked(int source,int column,int mode) const {
 if((mode!=0&&mode!=3)||getRoutingMode()!=mode)return 0;
 const auto grid=getEditableGrid();
 if(mode==3){
  const auto* slot=grid.get(source,column);
  if(!slot||slot->type==vc::BlockType::Empty||!isGridLaneEnabled(source)
     ||column<rowRouting.rows[source].entryColumn)return 0;
 }
 unsigned available=0;
 for(int row=mode==3?source+1:0;row<4;++row){
  if(isGridLaneEnabled(row))continue;
  const auto& slots=grid.snapshot()[row];
  if(std::any_of(slots.begin(),slots.end(),[](const auto& slot){return slot.type!=vc::BlockType::Empty;}))continue;
  // Leave dormant custom routes available for manual editing.
  if(mode==3&&!rowRouting.canUseForParallelInsert(row))continue;
  available|=1u<<row;
 }
 return available;
}

bool VirtualCortexProcessor::addParallelEffect(int source,int column,int destination,vc::BlockType type,
                                               int expectedMode,unsigned expectedRouting,std::uint64_t expectedRecall,
                                               std::optional<vc::BlockSlot> expectedSource){
 if(destination<0||destination>=4||type==vc::BlockType::Empty||!vc::SignalGrid::validType(type))return false;
 std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
 std::lock_guard<std::mutex> routes(rowRoutingMutex);
 if(routingRevision()!=expectedRouting||stateRecallRevision()!=expectedRecall
    ||!(availableParallelRowsLocked(source,column,expectedMode)&(1u<<destination)))return false;
 if(expectedMode==3&&expectedSource){
  const auto grid=getEditableGrid();
  const auto* slot=grid.get(source,column);
  if(!slot||slot->type!=expectedSource->type||slot->enabled!=expectedSource->enabled)return false;
 }
 if(!setGridBlock(destination,0,{type,true}))return false;
 setGridSlotParameters(destination,0,vc::SlotParameters{});
 if(expectedMode==3){
  auto& route=rowRouting.rows[destination];
  route.sources=2u<<source;
  route.sourceTaps[source]=column+1;
  rowRoutingVersion.fetch_add(1,std::memory_order_release);
 }
 setGridLaneEnabled(destination,true);
 return true;
}

bool VirtualCortexProcessor::setGridLaneEnabled(std::size_t row,bool enabled) noexcept {
 if(row>=4)return false;const auto bit=static_cast<std::uint8_t>(1u<<row);
 if(enabled)gridLanes.fetch_or(bit);else gridLanes.fetch_and(static_cast<std::uint8_t>(~bit));
 return true;
}
bool VirtualCortexProcessor::isGridLaneEnabled(std::size_t row) const noexcept {
 return row<4 && (gridLanes.load()&(1u<<row))!=0;
}
bool VirtualCortexProcessor::setGridSlotParameters(std::size_t row,std::size_t col,const vc::SlotParameters& p) noexcept {
 if(!vc::SignalGrid::valid(row,col) || !vc::SlotParameters::valid(p)) return false;
 slotControls[row][col].store(p);return true;
}
vc::SlotParameters VirtualCortexProcessor::getGridSlotParameters(std::size_t row,std::size_t col) const noexcept {
 return vc::SignalGrid::valid(row,col) ? slotControls[row][col].load() : vc::SlotParameters{};
}
vc::AdvancedValues VirtualCortexProcessor::getAdvancedValues(int row,int col)const noexcept {
 return vc::SignalGrid::valid(row,col)?advancedControls[row][col].load():vc::AdvancedValues{};
}
void VirtualCortexProcessor::applyResonatorShape(int row,int col,int shape){
 std::lock_guard<std::recursive_mutex> lock(gridMoveMutex);
 if(!vc::SignalGrid::valid(row,col))return;
 auto& slot=advancedControls[row][col];
 if(slot.type.load()!=int(vc::BlockType::ChordalResonator))return;
 auto values=slot.load();
 vc::applyResonatorShape(values,shape);
 for(int i=6;i<12;++i)slot.values[i].store(values[i]);
}
bool VirtualCortexProcessor::setAdvancedValue(int row,int col,int index,float value) noexcept {
 if(!vc::SignalGrid::valid(row,col))return false;auto& c=advancedControls[row][col];const int type=c.type.load();
 if(!vc::isAdvanced(type)||index<0||index>=vc::advancedDefinitions[type-30].count)return false;
 const auto& d=vc::advancedDefinitions[type-30].controls[index];if(!std::isfinite(value)||value<d.low||value>d.high)return false;
 c.values[index].store(d.toggle?(value>.5f?1.f:0.f):value);return true;
}
void VirtualCortexProcessor::gridLoopCommand(int row,int col,unsigned command)noexcept {
 if(vc::SignalGrid::valid(row,col)&&advancedControls[row][col].type.load()==34)advancedControls[row][col].commands.fetch_or(command&63u);
}
unsigned VirtualCortexProcessor::gridLoopStatus(int row,int col)const noexcept{return vc::SignalGrid::valid(row,col)?advancedControls[row][col].status.load():0;}
static void writeAdvancedState(juce::ValueTree& tree,const juce::String& prefix,int type,const vc::AdvancedValues& values) {
 if(!vc::isAdvanced(type))return;
 const auto& d=vc::advancedDefinitions[type-vc::firstAdvanced];
 tree.setProperty(prefix+"advancedVersion",1,nullptr);
 for(int i=0;i<d.count;++i)tree.setProperty(prefix+d.controls[i].id,values[i],nullptr);
}
void VirtualCortexProcessor::saveAdvanced(juce::ValueTree& tree,int row,int col,const juce::String& prefix)const {
 const int type=advancedControls[row][col].type.load();if(!vc::isAdvanced(type))return;
 writeAdvancedState(tree,prefix,type,getAdvancedValues(row,col));
}
void VirtualCortexProcessor::loadAdvanced(const juce::ValueTree& tree,int row,int col,const juce::String& prefix){
 const int type=advancedControls[row][col].type.load();if(!vc::isAdvanced(type))return;
 const auto& d=vc::advancedDefinitions[type-30];auto v=vc::advancedDefaults(type);
 if(!tree.hasProperty(prefix+"advancedVersion")){
  // Preserve the six-control 6.22 sound when opening legacy slots/scenes.
  const auto p=getGridSlotParameters(row,col);
  if(type==30){v[0]=1+3999*p.time;v[1]=1+3999*p.rate;v[2]=.95f*p.feedback;v[3]=p.depth;v[6]=p.mix;v[17]=0;v[18]=p.drive;}
  if(type==31){v[0]=.2f+19.8f*p.time;v[1]=.5f+1.5f*p.drive;v[2]=500*p.rate;v[3]=p.depth;v[5]=p.mix;v[12]=1.5f*p.feedback;v[18]=0;}
 }else for(int i=0;i<d.count;++i){const float x=tree.getProperty(prefix+d.controls[i].id,v[i]);if(std::isfinite(x))v[i]=juce::jlimit(d.controls[i].low,d.controls[i].high,x);}
 advancedControls[row][col].store(v);advancedControls[row][col].commands=0;
}
void VirtualCortexProcessor::emitGridNote(juce::MidiBuffer& midi,int slot,int note,float velocity,int sample){
 const int previous=gridNotes[slot];if(note==previous)return;const int channel=slot%15;
 if(previous>=0){auto& owners=gridNoteOwners[channel][previous];if(owners&&--owners==0)midi.addEvent(juce::MidiMessage::noteOff(channel+2,previous),sample);}
 if(note>=0&&note<128){auto& owners=gridNoteOwners[channel][note];if(owners++==0)midi.addEvent(juce::MidiMessage::noteOn(channel+2,note,(juce::uint8)juce::jlimit(1,127,int(velocity*127))),sample);}
 gridNotes[slot]=note;
}
void VirtualCortexProcessor::updateGridRouting() noexcept {
 std::array<std::uint64_t,4> current{};bool changed=false;
 for(std::size_t r=0;r<4;++r){current[r]=gridRows[r].load(std::memory_order_acquire);changed|=current[r]!=appliedGridRows[r];}
 const auto lanes=gridLanes.load(std::memory_order_acquire);changed|=lanes!=appliedGridLanes;
 if(!changed)return;
 vc::GridBytes bytes{};bytes[0]='V';bytes[1]=2;
 for(std::size_t r=0;r<4;++r)for(std::size_t c=0;c<8;++c)bytes[2+r*8+c]=static_cast<std::uint8_t>(current[r]>>(c*8));
 vc::SignalGrid grid;
 if(!vc::decodeGrid(bytes,grid))return;
 std::array<bool,4> enabled{};for(std::size_t r=0;r<4;++r)enabled[r]=(lanes&(1u<<r))!=0;
 if(gridAudio.configure(grid,enabled)){appliedGridRows=current;appliedGridLanes=lanes;gridAudioReady=true;}
}


juce::AudioProcessorValueTreeState::ParameterLayout VirtualCortexProcessor::makeLayout(){
 juce::AudioProcessorValueTreeState::ParameterLayout p;
 auto addFloat=[&](const char* id,const char* label,float min,float max,float initial){
  p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},label,juce::NormalisableRange<float>(min,max),initial));
 };
 auto addBool=[&](const char* id,const char* label,bool initial){
  p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id,1},label,initial));
 };
 addFloat("gate", "Gate threshold (dB)",-80.f,-20.f,-62.f);
 addFloat("drive","Drive",0.f,1.f,0.35f);
 addFloat("ampBias","Amp bias",-0.5f,0.5f,0.f);
 addFloat("inputHP","Input high-pass (Hz)",20.f,200.f,55.f);
 addFloat("tone","Tone",0.f,1.f,0.6f);
 addFloat("level","Output",0.f,1.f,0.65f);
 addFloat("cab","Cabinet mix",0.f,1.f,1.f);
 addFloat("cabCut","Cabinet low-pass (Hz)",1800.f,11000.f,4700.f);
 addFloat("delayTime","Delay time (ms)",60.f,800.f,320.f);
 addFloat("delayFeedback","Delay feedback",0.f,0.8f,0.3f);
 addFloat("delayMix","Delay mix",0.f,0.65f,0.f);
 addFloat("reverbMix","Reverb mix",0.f,0.55f,0.f);
 addFloat("tremRate","Tremolo rate (Hz)",0.5f,12.f,4.f);
 addFloat("tremDepth","Tremolo depth",0.f,1.f,0.4f);
 addFloat("outputTrim","Output trim",0.f,2.f,1.f);
 addFloat("eqLow","Post-cab bass (dB)",-12.f,12.f,0.f);
 addFloat("eqMid","Post-cab mid (dB)",-12.f,12.f,0.f);
 addFloat("eqHigh","Post-cab treble (dB)",-12.f,12.f,0.f);
 addBool("gateOn","Gate",true);
 addBool("ampOn","Amp",true);
 addBool("cabOn","Cabinet",true);
 addBool("delayOn","Delay",false);
 addBool("reverbOn","Reverb",false);
 addBool("tremOn","Tremolo",false);
 addBool("eqOn","Post-cab EQ",true);
 addBool("bypass","Global bypass",false);
 addBool("irOn","Cabinet IR",false);
 addBool("gridMode","Parallel grid (experimental)",false);
 addFloat("sdTimeL","Stereo delay left (ms)",1.0f,16000.0f,320.0f);
 addFloat("sdTimeR","Stereo delay right (ms)",1.0f,16000.0f,480.0f);
 addFloat("sdFeedback","Stereo delay feedback",0.0f,0.95f,0.35f);
 addFloat("sdCross","Stereo delay cross feedback",0.0f,1.0f,0.0f);
 addFloat("sdLowCut","Stereo delay high-pass (Hz)",20.0f,1000.0f,40.0f);
 addFloat("sdHighCut","Stereo delay low-pass (Hz)",1000.0f,20000.0f,16000.0f);
 addFloat("sdMix","Stereo delay mix",0.0f,1.0f,0.2f);
 addFloat("sdModRate","Stereo delay modulation (Hz)",0.05f,8.0f,0.5f);
 addFloat("sdModDepth","Stereo delay modulation depth (ms)",0.0f,10.0f,0.0f);
 addFloat("sdDucking","Stereo delay ducking",0.0f,1.0f,0.0f);
 addFloat("sdDuckRelease","Stereo delay duck release (ms)",20.0f,2000.0f,250.0f);
 addFloat("sdWidth","Stereo delay width",0.0f,1.5f,1.0f);
 addFloat("sdWetLevel","Stereo delay wet level (dB)",-24.0f,12.0f,0.0f);
 addFloat("sdGlide","Stereo delay glide (ms)",5.0f,500.0f,50.0f);
 addFloat("sdBpm","Stereo delay tempo",20.0f,300.0f,120.0f);
 addFloat("sdBeatsL","Stereo delay left beats",0.125f,4.0f,1.0f);
 addFloat("sdBeatsR","Stereo delay right beats",0.125f,4.0f,1.5f);
 addFloat("sdFilterMix","Stereo delay loop filter mix",0.0f,1.0f,1.0f);
 addBool("stereoDelayOn","Post-chain stereo delay",false);
 addBool("sdPingPong","Stereo delay ping-pong",false);
 addBool("sdTape","Stereo delay pitch glide",false);
 addBool("sdSync","Stereo delay tempo sync",false);
 addFloat("srDecay","Stereo reverb Decay (s)",0.2f,20.0f,2.5f);
 addFloat("srSize","Stereo reverb Size",0.5f,2.0f,1.0f);
 addFloat("srPreDelay","Stereo reverb Pre-delay (ms)",0.0f,500.0f,20.0f);
 addFloat("srDiffusion","Stereo reverb Diffusion",0.0f,1.0f,0.7f);
 addFloat("srEarly","Stereo reverb Early balance",0.0f,1.0f,0.2f);
 addFloat("srMix","Stereo reverb Mix",0.0f,1.0f,0.2f);
 addFloat("srLowDecay","Stereo reverb Low decay ratio",0.25f,2.0f,1.0f);
 addFloat("srHighDecay","Stereo reverb High decay ratio",0.1f,1.0f,0.5f);
 addFloat("srLowFreq","Stereo reverb Low crossover (Hz)",80.0f,1000.0f,250.0f);
 addFloat("srHighFreq","Stereo reverb High crossover (Hz)",1500.0f,16000.0f,4000.0f);
 addFloat("srModRate","Stereo reverb Modulation rate (Hz)",0.05f,4.0f,0.35f);
 addFloat("srModDepth","Stereo reverb Modulation depth (ms)",0.0f,2.0f,0.3f);
 addFloat("srWidth","Stereo reverb Width",0.0f,1.5f,1.0f);
 addFloat("srDucking","Stereo reverb Ducking",0.0f,1.0f,0.0f);
 addFloat("srRelease","Stereo reverb Duck release (ms)",20.0f,2000.0f,300.0f);
 addFloat("srWetLevel","Stereo reverb Wet level (dB)",-24.0f,12.0f,0.0f);
 addFloat("srInputHP","Stereo reverb Input high-pass (Hz)",20.0f,1000.0f,40.0f);
 addFloat("srInputLP","Stereo reverb Input low-pass (Hz)",1000.0f,20000.0f,16000.0f);
 addBool("stereoReverbOn","Post-chain stereo reverb",false);
 addBool("srPreGlide","Reverb pre-delay pitch glide",true);
 addFloat("sdDiffusion","Delay loop diffusion",0.0f,1.0f,0.0f);
 addFloat("mh1Time","mh1Time",1.0f,4000.0f,100.0f);
 addFloat("mh1Level","mh1Level",0.0f,1.0f,0.5f);
 addFloat("mh1Pan","mh1Pan",-1.0f,1.0f,0.0f);
 addFloat("mh1Feedback","mh1Feedback",0.0f,0.95f,0.15f);
 addFloat("mh2Time","mh2Time",1.0f,4000.0f,200.0f);
 addFloat("mh2Level","mh2Level",0.0f,1.0f,0.5f);
 addFloat("mh2Pan","mh2Pan",-1.0f,1.0f,0.0f);
 addFloat("mh2Feedback","mh2Feedback",0.0f,0.95f,0.15f);
 addFloat("mh3Time","mh3Time",1.0f,4000.0f,300.0f);
 addFloat("mh3Level","mh3Level",0.0f,1.0f,0.5f);
 addFloat("mh3Pan","mh3Pan",-1.0f,1.0f,0.0f);
 addFloat("mh3Feedback","mh3Feedback",0.0f,0.95f,0.15f);
 addFloat("mh4Time","mh4Time",1.0f,4000.0f,400.0f);
 addFloat("mh4Level","mh4Level",0.0f,1.0f,0.5f);
 addFloat("mh4Pan","mh4Pan",-1.0f,1.0f,0.0f);
 addFloat("mh4Feedback","mh4Feedback",0.0f,0.95f,0.15f);
 addFloat("mhMix","mhMix",0.0f,1.0f,0.3f);
 addBool("mhOn","Four-head echo",false);
 addFloat("ieTime","ieTime",1.0f,4000.0f,350.0f);
 addFloat("ieFeedback","ieFeedback",0.0f,0.9f,0.4f);
 addFloat("ieA","ieA",-12.0f,12.0f,7.0f);
 addFloat("ieB","ieB",-12.0f,12.0f,-5.0f);
 addFloat("ieStep","ieStep",100.0f,4000.0f,500.0f);
 addFloat("ieCutoff","ieCutoff",200.0f,18000.0f,5000.0f);
 addFloat("ieMix","ieMix",0.0f,1.0f,0.3f);
 addFloat("llLevel","llLevel",0.0f,1.0f,0.5f);
 addFloat("llRate","llRate",0.5f,2.0f,1.0f);
 addFloat("llCutoff","llCutoff",200.0f,18000.0f,8000.0f);
 addBool("ieOn","ieOn",false);
 addBool("llOn","llOn",false);
 addBool("llReverse","llReverse",false);
 addFloat("syMix","syMix",0.0f,1.0f,1.0f);
 addFloat("syTranspose","syTranspose",-24.0f,24.0f,0.0f);
 addFloat("syDetune","syDetune",0.0f,30.0f,7.0f);
 addFloat("syCutoff","syCutoff",60.0f,18000.0f,1800.0f);
 addFloat("syResonance","syResonance",0.5f,8.0f,1.0f);
 addFloat("syAttack","syAttack",1.0f,500.0f,8.0f);
 addFloat("syRelease","syRelease",10.0f,2000.0f,100.0f);
 addFloat("syGlide","syGlide",1.0f,500.0f,25.0f);
 addFloat("syWave","syWave",0.0f,2.0f,1.0f);
 addFloat("syGate","syGate",-70.0f,-15.0f,-45.0f);
 addFloat("scBits","scBits",1.0f,24.0f,8.0f);
 addFloat("scRate","scRate",48.0f,48000.0f,8000.0f);
 addFloat("scCutoff","scCutoff",60.0f,18000.0f,6000.0f);
 addFloat("scStepMs","scStepMs",30.0f,2000.0f,125.0f);
 addFloat("scDepth","scDepth",0.0f,1.0f,1.0f);
 addFloat("scMix","scMix",0.0f,1.0f,0.5f);
 addFloat("scMode","scMode",0.0f,2.0f,0.0f);
 addFloat("scStutterMs","scStutterMs",5.0f,250.0f,60.0f);
 addFloat("scStutter","scStutter",0.0f,1.0f,0.0f);
 addFloat("scStep1","scStep1",-1.0f,1.0f,0.0f);
 addFloat("scStep2","scStep2",-1.0f,1.0f,0.5f);
 addFloat("scStep3","scStep3",-1.0f,1.0f,-0.5f);
 addFloat("scStep4","scStep4",-1.0f,1.0f,1.0f);
 addFloat("scStep5","scStep5",-1.0f,1.0f,0.0f);
 addFloat("scStep6","scStep6",-1.0f,1.0f,-1.0f);
 addBool("syOn","syOn",false);
 addBool("syMidi","syMidi",false);
 addBool("scOn","scOn",false);
 addFloat("ieBpm","Interval tempo (BPM)",20.f,300.f,120.f);
 addFloat("ieBeats","Interval step beats",0.125f,4.f,1.f);
 addBool("ieSync","Interval tempo sync",false);
 addFloat("scBpm","Crusher tempo (BPM)",20.f,300.f,120.f);
 addFloat("scBeats","Crusher step beats",0.125f,4.f,0.25f);
 addBool("scSync","Crusher tempo sync",false);
 addBool("scPitch","Crusher pitch sequence",false);
 addBool("srDetailRead","Stereo reverb tail detail read",false);
 return p;
}

bool VirtualCortexProcessor::isBusesLayoutSupported(const BusesLayout& layout) const {
 const auto in=layout.getMainInputChannelSet(),out=layout.getMainOutputChannelSet();
 return (in==juce::AudioChannelSet::mono() || in==juce::AudioChannelSet::stereo()) &&
        (out==juce::AudioChannelSet::mono() || out==juce::AudioChannelSet::stereo()) &&
        (in==out || (in==juce::AudioChannelSet::mono() && out==juce::AudioChannelSet::stereo()));
}

void VirtualCortexProcessor::prepareToPlay(double sampleRate,int samplesPerBlock){
 std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
 fs=std::isfinite(sampleRate)?juce::jmax(8000.0,sampleRate):48000.0;
 assetSampleRate.store(fs,std::memory_order_release);
 // Routing changes are published through atomic row snapshots.
 updateGridRouting();
 gridAudio.setRowRouting(getRowRouting());gridAudio.prepare(fs);updateNamStatus();
 resonatorKeys={};incomingMidi.clear();incomingMidi.ensureSize(4096);
 trackingSynth.prepare(fs);sequenceCrusher.prepare(fs);midiPanic=true;intervalEcho.prepare(fs);layerLoom.prepare(fs);loopCommands=0;loopState=0;
 multiHead.prepare(fs);mhMix=0;mhDrain=0;
 stereoDelay.prepare(fs);
 stereoReverb.prepare(fs);
 cabinetConvolution.prepare({fs, (juce::uint32)juce::jmax(1, samplesPerBlock), (juce::uint32)juce::jmax(1,getTotalNumOutputChannels())});
 channels.clear();
 channels.resize((size_t)juce::jmax(1,getTotalNumOutputChannels()));
 for(auto& s:channels){
  s.lowEQ.coefficients=juce::dsp::IIR::Coefficients<float>::makeLowShelf(fs,140.f,0.707f,1.f);
  s.midEQ.coefficients=juce::dsp::IIR::Coefficients<float>::makePeakFilter(fs,850.f,0.85f,1.f);
  s.highEQ.coefficients=juce::dsp::IIR::Coefficients<float>::makeHighShelf(fs,3500.f,0.707f,1.f);
  s.lowEQ.reset();s.midEQ.reset();s.highEQ.reset();
  s.inputFilter.prepare(fs);
  s.outputSmoother.prepare(fs, 12.f);
  s.outputSmoother.reset(cached.outputTrim->load(std::memory_order_relaxed));
  s.inputFilter.setCutoff(55.f);
  s.delay.assign((size_t)(fs*0.85)+2,0.f);
  s.combA.assign((size_t)(fs*0.031)+1,0.f);
  s.combB.assign((size_t)(fs*0.043)+1,0.f);
  s.gateEnvelope=s.cabLP=s.cabHP=s.toneLP=s.tremPhase=0.f;
  s.delayIndex=s.indexA=s.indexB=0;
 }
}

void VirtualCortexProcessor::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi){
 juce::AudioProcessor::processBlockBypassed(b,midi);
 std::unique_lock<std::recursive_mutex> move(gridMoveMutex,std::try_to_lock);
 if(!move.owns_lock()){resonatorKeys={};return;}
 const auto* playhead=getPlayHead();
 const auto position=playhead?playhead->getPosition():juce::Optional<juce::AudioPlayHead::PositionInfo>{};
 resonatorKeys.updateTransport(position?std::optional<bool>{position->getIsPlaying()}:std::nullopt);
 // Keep the voicing ready for the first active block while passing MIDI through.
 for(const auto message:midi)resonatorKeys.event(message.data,message.numBytes);
}

void VirtualCortexProcessor::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi){
 std::unique_lock<std::recursive_mutex> move(gridMoveMutex,std::try_to_lock);
 if(!move.owns_lock()){b.clear();midi.clear();resonatorKeys={};return;}
 juce::ScopedNoDenormals noDenormals;
 if (b.getNumChannels() == 0 || b.getNumSamples() == 0 || channels.empty()) return;
 // Process only the supported main bus channels; clear unexpected extra channels.
 for (int ch = getTotalNumInputChannels(); ch < b.getNumChannels(); ++ch)
  b.clear(ch, 0, b.getNumSamples());
 if(rowRoutingVersion.load(std::memory_order_acquire)!=appliedRowRoutingVersion){
  std::unique_lock<std::mutex> routes(rowRoutingMutex,std::try_to_lock);
  if(routes.owns_lock()){gridAudio.setRowRouting(rowRouting);appliedRowRoutingVersion=rowRoutingVersion.load();}
 }
 const int route=routingMode.load();
 const bool dual=route==2 && cached.gridMode->load()>.5f;
 // A mono guitar input feeds both sides of a stereo effects chain.
 if(!dual && getTotalNumInputChannels()==1 && getTotalNumOutputChannels()==2 && b.getNumChannels()>=2)
  b.copyFrom(1,0,b,0,0,b.getNumSamples());
 // Stop non-finite device/host samples before they enter stateful filters.
 for(int ch=0;ch<b.getNumChannels();++ch){auto* samples=b.getWritePointer(ch);
  for(int i=0;i<b.getNumSamples();++i)if(!std::isfinite(samples[i]))samples[i]=0.f;
 }
 // Apply staged changes even while bypassed or in the serial engine.
 // Otherwise model/IR updates can remain indefinitely pending until the user
 // re-enables grid processing, and the first unbypassed block may be stale.
 updateGridRouting();
 commitPendingGridIR();
 commitPendingNeuralModels();
 const bool bypass=cached.bypass->load(std::memory_order_relaxed)>0.5f;
 const auto* playhead=getPlayHead();
 const auto position=playhead?playhead->getPosition():juce::Optional<juce::AudioPlayHead::PositionInfo>{};
 resonatorKeys.updateTransport(position?std::optional<bool>{position->getIsPlaying()}:std::nullopt);
 incomingMidi.swapWith(midi);
 auto event=incomingMidi.begin();
 const auto endEvent=incomingMidi.end();
 auto consumeThrough=[&](int sample){
  bool changed=false;
  while(event!=endEvent && (*event).samplePosition<=sample){
   const auto message=*event;
   changed=resonatorKeys.event(message.data,message.numBytes)||changed;
   ++event;
  }
  return changed;
 };
 processTracking(b,midi,bypass||dual);
 const auto liveGrid=getEditableGrid();const bool gridActive=!bypass&&cached.gridMode->load()>.5f;
 gridAudio.enableSourceTapBlending(gridActive && route==3);
 gridAudio.enableRowEntryBlending(gridActive && route==3);
 gridAudio.enableRowOutputBlending(gridActive && route==3);
 gridAudio.enableSourceConnectionBlending(gridActive && route==3);
 gridAudio.enableRowSwitchBlending(gridActive && route==3);
 gridAudio.enableRoutingModeSmoothing(gridActive && !dual);
 for(int r=0;r<4;++r)for(int c=0;c<8;++c){const auto block=*liveGrid.get(r,c);
  if(!gridActive||!isGridLaneEnabled(r)||!block.enabled||(int)block.type!=35||advancedControls[r][c].values[10].load()<=.5f)
   emitGridNote(midi,r*8+c,-1,0,0);
 }
 if(!gridActive||!gridAudioReady)consumeThrough(b.getNumSamples());
 if(bypass)return; // Dry passthrough; all trackers send note-off.
 std::array<std::pair<int,vc::AdvancedValues>,32> midiSlots;
 int midiSlotCount=0;
 auto applyKeys=[&]{
  for(int i=0;i<midiSlotCount;++i){
   const auto& slot=midiSlots[i];
   auto values=slot.second;
   resonatorKeys.apply(values);
   gridAudio.configureResonatorMidi(slot.first/8,slot.first%8,values);
  }
 };
 if (cached.gridMode->load(std::memory_order_relaxed)>0.5f) {
  // No heap allocation: snapshot controls before processing this audio block.
  float hostTempo=0;if(position)if(auto bpm=position->getBpm())if(std::isfinite(*bpm)&&*bpm>0)hostTempo=(float)*bpm;
  for(std::size_t row=0;row<4;++row) for(std::size_t col=0;col<8;++col){
   gridAudio.setSlotParameters(row,col,slotControls[row][col].load());
   auto& controls=advancedControls[row][col];
   auto values=controls.load();
   if(controls.type.load()==int(vc::BlockType::ChordalResonator)&&values[13]>.5f){
    midiSlots[midiSlotCount++]={int(row*8+col),values};
    continue;
   }
   gridAudio.configureAdvancedSlot(row,col,values,hostTempo,controls.commands.exchange(0));
  }
 }
 const float outputTrim=cached.outputTrim->load(std::memory_order_relaxed);
 const bool useStereo=!dual&&(creativeFlags[0]->load()>.5f||creativeFlags[1]->load()>.5f||intervalEcho.active()||loopCommands.load()!=0||loopState.load()!=0||mhDrain>0||mhEnabled->load()>.5f||mhMix>1.e-7f||stereoFlags[0]->load(std::memory_order_relaxed)>.5f||stereoDelay.active()||reverbEnabled->load(std::memory_order_relaxed)>.5f||stereoReverb.active());
 if (cached.gridMode->load(std::memory_order_relaxed)>0.5f && gridAudioReady) {
  // JUCE provides planar audio; portable engine expects interleaved frames.
  // Fixed-size stack chunks keep the audio callback allocation-free.
  constexpr int chunkFrames=128;
  std::array<float,chunkFrames*2> interleaved{};
  const int count=juce::jmin(b.getNumChannels(),2);
  applyKeys();
  if(midiSlotCount==0)consumeThrough(b.getNumSamples());
  for(int offset=0;offset<b.getNumSamples();){
   if(consumeThrough(offset))applyKeys();
   const int boundary=event==endEvent?b.getNumSamples():juce::jmin((*event).samplePosition,b.getNumSamples());
   const int frames=juce::jmin(chunkFrames,boundary-offset);
   for(int i=0;i<frames;++i)
    for(int ch=0;ch<count;++ch)
     interleaved[static_cast<size_t>(i*count+ch)]=b.getSample(ch,offset+i);
   struct Context{VirtualCortexProcessor* self;juce::MidiBuffer* midi;int offset;};Context context{this,&midi,offset};
   const auto sink=+[](void* opaque,std::size_t row,std::size_t col,int note,float velocity,std::size_t sample){auto& ctx=*static_cast<Context*>(opaque);ctx.self->emitGridNote(*ctx.midi,(int)(row*8+col),note,velocity,ctx.offset+(int)sample);};
   if(!gridAudio.process(interleaved.data(),static_cast<size_t>(frames),static_cast<size_t>(count),static_cast<vc::ParallelGrid::Mode>(route),sink,&context)){
    b.clear();return;
   }
   for(int i=0;i<frames;++i)
    for(int ch=0;ch<count;++ch)
     b.setSample(ch,offset+i,juce::jlimit(-1.f,1.f,interleaved[static_cast<size_t>(i*count+ch)]*(useStereo?1.f:channels[(size_t)ch].outputSmoother.process(outputTrim))));
   offset+=frames;
  }
  consumeThrough(b.getNumSamples());
  updateNamStatus();
  for(int r=0;r<4;++r)for(int c=0;c<8;++c)advancedControls[r][c].status=gridAudio.advancedStatus(r,c);
  if(useStereo)processStereoDelay(b);
  return;
 }
 const float gateThreshold=juce::Decibels::decibelsToGain(cached.gate->load(std::memory_order_relaxed));
 const float drive=cached.drive->load(std::memory_order_relaxed),tone=cached.tone->load(std::memory_order_relaxed),level=cached.level->load(std::memory_order_relaxed),cabMix=cached.cab->load(std::memory_order_relaxed);
 const float bias=cached.ampBias->load(std::memory_order_relaxed),tremDepth=cached.tremDepth->load(std::memory_order_relaxed),tremRate=cached.tremRate->load(std::memory_order_relaxed);
 const float feedback=cached.delayFeedback->load(std::memory_order_relaxed),delayMix=cached.delayMix->load(std::memory_order_relaxed),reverbMix=cached.reverbMix->load(std::memory_order_relaxed);
 const bool gateOn=cached.gateOn->load(std::memory_order_relaxed)>0.5f,ampOn=cached.ampOn->load(std::memory_order_relaxed)>0.5f,cabOn=cached.cabOn->load(std::memory_order_relaxed)>0.5f;
 const bool eqOn=cached.eqOn->load(std::memory_order_relaxed)>0.5f,irOn=cached.irOn->load(std::memory_order_relaxed)>0.5f;
 const bool delayOn=cached.delayOn->load(std::memory_order_relaxed)>0.5f,reverbOn=cached.reverbOn->load(std::memory_order_relaxed)>0.5f,tremOn=cached.tremOn->load(std::memory_order_relaxed)>0.5f;
 const bool useIR = cabOn && irOn && cabinetIRLoaded.load(std::memory_order_acquire) && cabinetConvolution.getCurrentIRSize() > 0;
 const float gain=1.f+drive*38.f;
 const float toneCoeff=std::exp(-2.f*juce::MathConstants<float>::pi*(400.f+tone*10500.f)/(float)fs);
 const float cabLowCoeff=std::exp(-2.f*juce::MathConstants<float>::pi*cached.cabCut->load(std::memory_order_relaxed)/(float)fs);
 const float cabHighCoeff=std::exp(-2.f*juce::MathConstants<float>::pi*95.f/(float)fs);
 const float inputCutoff=cached.inputHP->load(std::memory_order_relaxed);
 const float gateAttack=std::exp(-1.f/(0.002f*(float)fs));
 const float gateRelease=std::exp(-1.f/(0.075f*(float)fs));
 const size_t delaySamples=(size_t)juce::jlimit(1,(int)channels.front().delay.size()-1,(int)(fs*cached.delayTime->load(std::memory_order_relaxed)*0.001));
 const float eqLow=cached.eqLow->load(std::memory_order_relaxed),eqMid=cached.eqMid->load(std::memory_order_relaxed),eqHigh=cached.eqHigh->load(std::memory_order_relaxed);
 // PRE-IR: gate -> amp -> cabinet filter (if no IR). EQ is applied post-IR.
 for(int ch=0;ch<b.getNumChannels();++ch){
  if((size_t)ch>=channels.size()){b.clear(ch,0,b.getNumSamples());continue;}
  auto& s=channels[(size_t)ch];auto* data=b.getWritePointer(ch);
  if (s.lastInputCutoff != inputCutoff) { s.inputFilter.setCutoff(inputCutoff); s.lastInputCutoff = inputCutoff; }
  if (s.lastEqLow != eqLow) { *s.lowEQ.coefficients=juce::dsp::IIR::ArrayCoefficients<float>::makeLowShelf(fs,140.f,0.707f,juce::Decibels::decibelsToGain(eqLow)); s.lastEqLow=eqLow; }
  if (s.lastEqMid != eqMid) { *s.midEQ.coefficients=juce::dsp::IIR::ArrayCoefficients<float>::makePeakFilter(fs,850.f,0.85f,juce::Decibels::decibelsToGain(eqMid)); s.lastEqMid=eqMid; }
  if (s.lastEqHigh != eqHigh) { *s.highEQ.coefficients=juce::dsp::IIR::ArrayCoefficients<float>::makeHighShelf(fs,3500.f,0.707f,juce::Decibels::decibelsToGain(eqHigh)); s.lastEqHigh=eqHigh; }
  for(int i=0;i<b.getNumSamples();++i){
   float x=data[i];
   x=s.inputFilter.process(x);
   if(gateOn){
    const float absX=std::abs(x),c=absX>s.gateEnvelope?gateAttack:gateRelease;
    s.gateEnvelope=c*s.gateEnvelope+(1.f-c)*absX;
    x*=juce::jlimit(0.f,1.f,(s.gateEnvelope-gateThreshold*0.5f)/(gateThreshold*0.5f+1.e-9f));
   }
   if(ampOn){
    x=vc::saturate(x,gain,bias);
    s.toneLP=(1.f-toneCoeff)*x+toneCoeff*s.toneLP;
    x=s.toneLP*level*1.4f;
   }
   if(cabOn && !useIR){
    s.cabLP=(1.f-cabLowCoeff)*x+cabLowCoeff*s.cabLP;
    s.cabHP=(1.f-cabHighCoeff)*s.cabLP+cabHighCoeff*s.cabHP;
    x=x*(1.f-cabMix)+(s.cabLP-s.cabHP)*1.4f*cabMix;
   }
   data[i]=std::isfinite(x)?x:0.f;
  }
 }
 // Cabinet convolution is before time-based effects, rather than after them.
 if(useIR){
  juce::dsp::AudioBlock<float> block(b);
  juce::dsp::ProcessContextReplacing<float> context(block);
  cabinetConvolution.process(context);
 }
 // POST-IR: EQ -> delay -> ambience -> tremolo -> output.
 for(int ch=0;ch<b.getNumChannels();++ch){
  if((size_t)ch>=channels.size())continue;
  auto& s=channels[(size_t)ch];auto* data=b.getWritePointer(ch);
  for(int i=0;i<b.getNumSamples();++i){
   float x=data[i];
   if(eqOn){x=s.lowEQ.processSample(x);x=s.midEQ.processSample(x);x=s.highEQ.processSample(x);}
   const size_t read=(s.delayIndex+s.delay.size()-delaySamples)%s.delay.size();
   const float delayed=s.delay[read];
   s.delay[s.delayIndex]=delayOn ? juce::jlimit(-4.f,4.f,x+delayed*feedback) : 0.f;
   s.delayIndex=(s.delayIndex+1)%s.delay.size();
   if(delayOn)x=x*(1.f-delayMix)+delayed*delayMix;
   const float a=s.combA[s.indexA],c=s.combB[s.indexB];
   s.combA[s.indexA]=reverbOn ? juce::jlimit(-4.f,4.f,x+a*0.69f) : 0.f;
   s.combB[s.indexB]=reverbOn ? juce::jlimit(-4.f,4.f,x+c*0.63f) : 0.f;
   s.indexA=(s.indexA+1)%s.combA.size();s.indexB=(s.indexB+1)%s.combB.size();
   if(reverbOn)x=x*(1.f-reverbMix)+0.28f*(a+c)*reverbMix;
   if(tremOn){
    x*=1.f-tremDepth*0.5f*(1.f+std::sin(s.tremPhase));
    s.tremPhase+=2.f*juce::MathConstants<float>::pi*tremRate/(float)fs;
    if(s.tremPhase>2.f*juce::MathConstants<float>::pi)s.tremPhase-=2.f*juce::MathConstants<float>::pi;
   }
   data[i]=std::isfinite(x)?juce::jlimit(-1.f,1.f,x*(useStereo?1.f:s.outputSmoother.process(outputTrim))):0.f;
  }
 }
 if(useStereo)processStereoDelay(b);
}
double VirtualCortexProcessor::getTailLengthSeconds() const {
 if(cached.gridMode&&cached.gridMode->load()>.5f){const auto grid=getEditableGrid();for(int r=0;r<4;++r)if(isGridLaneEnabled(r))for(int c=0;c<8;++c){const auto slot=*grid.get(r,c);if(slot.enabled&&(int)slot.type>=30&&(int)slot.type<=34)return 3600.;}}
 if(creativeFlags[1]&&creativeFlags[1]->load()>.5f)return 3600.;
 if(creativeFlags[0]&&creativeFlags[0]->load()>.5f)return 900.;
 if(mhEnabled&&mhEnabled->load()>.5f)return 900.;
 const double reverbTail=reverbEnabled&&reverbEnabled->load()>.5f?juce::jlimit(3.,90.,(double)reverbParameters[0]->load()*juce::jmax(1.f,reverbParameters[6]->load())+1.):3.;
 if(!stereoFlags[0]||stereoFlags[0]->load()<=.5f)return reverbTail;
 double ms=juce::jmax(stereoParameters[0]->load(),stereoParameters[1]->load());
 if(stereoFlags[3]->load()>.5f)ms=60000./juce::jlimit(20.,300.,stereoTempo.load())*juce::jmax(stereoParameters[15]->load(),stereoParameters[16]->load());
 if(!std::isfinite(ms)||ms<0)ms=480.;
 if(stereoParameters[18]->load()>0)ms+=1000.; // conservative allowance for feedback allpass tails
 const double rawFeedback=stereoParameters[2]->load();
 const double feedback=std::isfinite(rawFeedback)?juce::jlimit(0.,.95,rawFeedback):0.;
 return juce::jlimit(3.,3600.,reverbTail+ms*.001*(feedback>1.e-6?1.+std::log(.001)/std::log(feedback):1.));
}
float VirtualCortexProcessor::sequencerStep(float manual,std::size_t offset) const {
 const bool sync=sequenceTempo[offset+2]->load()>.5f;float bpm=sequenceTempo[offset]->load();
 if(sync)if(auto* playhead=getPlayHead())if(auto position=playhead->getPosition())if(auto hostBpm=position->getBpm())if(std::isfinite(*hostBpm)&&*hostBpm>0)bpm=(float)*hostBpm;
 return vc::sequenceStepMilliseconds(manual,bpm,sequenceTempo[offset+1]->load(),sync);
}
void VirtualCortexProcessor::processTracking(juce::AudioBuffer<float>& b,juce::MidiBuffer& midi,bool bypass){
 midi.clear();
 auto v=[this](std::size_t i){return trackingParameters[i]->load(std::memory_order_relaxed);};
 vc::TrackingSynth::Parameters p;p.mix=v(0);p.transpose=v(1);p.detune=v(2);p.cutoff=v(3);p.resonance=v(4);p.attack=v(5);p.release=v(6);p.glide=v(7);p.wave=v(8);p.gate=v(9);p.enabled=!bypass&&trackingFlags[0]->load()>.5f;trackingSynth.configure(p);
 vc::SequenceCrusher::Parameters c;c.bits=v(10);c.rate=v(11);c.cutoff=v(12);c.stepMs=sequencerStep(v(13),3);c.depth=v(14);c.mix=v(15);c.mode=v(16);c.stutterMs=v(17);c.stutter=v(18);for(std::size_t j=0;j<6;++j)c.steps[j]=v(19+j);c.pitch=trackingFlags[3]->load()>.5f;c.enabled=!bypass&&trackingFlags[2]->load()>.5f;sequenceCrusher.configure(c);
 const bool sendMidi=p.enabled&&trackingFlags[1]->load()>.5f;
 // JUCE's host-owned MidiBuffer may grow when MIDI export is enabled. Audio DSP
 // uses fixed/prepared storage; MIDI allocation behavior depends on the host.
 if(midiPanic&&(trackingFlags[1]->load()>.5f||emittedNote>=0)){midi.addEvent(juce::MidiMessage::allNotesOff(1),0);midiPanic=false;emittedNote=-1;}
 const int count=juce::jmin(2,b.getNumChannels());
 for(int i=0;i<b.getNumSamples();++i){const float l=b.getSample(0,i),r=count>1?b.getSample(1,i):l;const auto frame=trackingSynth.process(l,r);const int next=sendMidi?frame.note:-1;
  if(next!=emittedNote){if(emittedNote>=0)midi.addEvent(juce::MidiMessage::noteOff(1,emittedNote),i);if(next>=0)midi.addEvent(juce::MidiMessage::noteOn(1,next,(juce::uint8)juce::jlimit(1,127,int(frame.velocity*127))),i);emittedNote=next;}
  const auto crushed=sequenceCrusher.process(frame.audio[0],frame.audio[1]);if(!bypass)for(int ch=0;ch<count;++ch)b.setSample(ch,i,crushed[(std::size_t)ch]);
 }
}
void VirtualCortexProcessor::processStereoDelay(juce::AudioBuffer<float>& b){
 auto value=[this](std::size_t i){return stereoParameters[i]->load(std::memory_order_relaxed);};
 vc::StereoDelayParameters p;p.timeL=value(0);p.timeR=value(1);p.feedback=value(2);p.cross=value(3);p.lowCut=value(4);p.highCut=value(5);p.mix=value(6);p.modRate=value(7);p.modDepth=value(8);p.ducking=value(9);p.duckRelease=value(10);p.width=value(11);p.wetLevel=value(12);p.glide=value(13);p.filterMix=value(17);p.diffusion=value(18);
 p.enabled=stereoFlags[0]->load(std::memory_order_relaxed)>.5f;p.pingPong=stereoFlags[1]->load(std::memory_order_relaxed)>.5f;p.tape=stereoFlags[2]->load(std::memory_order_relaxed)>.5f;
 if(stereoFlags[3]->load(std::memory_order_relaxed)>.5f){
  double tempo=value(14);if(auto* playhead=getPlayHead())if(auto position=playhead->getPosition())if(auto bpm=position->getBpm())if(std::isfinite(*bpm)&&*bpm>0)tempo=*bpm;
  tempo=std::isfinite(tempo)?juce::jlimit(20.,300.,tempo):120.;stereoTempo.store(tempo,std::memory_order_relaxed);p.timeL=(float)(60000./tempo*value(15));p.timeR=(float)(60000./tempo*value(16));
 }
 auto rv=[this](std::size_t i){return reverbParameters[i]->load(std::memory_order_relaxed);};
 vc::StereoReverbParameters rp;rp.decay=rv(0);rp.size=rv(1);rp.preDelay=rv(2);rp.diffusion=rv(3);rp.early=rv(4);rp.mix=rv(5);rp.lowDecay=rv(6);rp.highDecay=rv(7);rp.lowFreq=rv(8);rp.highFreq=rv(9);rp.modRate=rv(10);rp.modDepth=rv(11);rp.width=rv(12);rp.ducking=rv(13);rp.release=rv(14);rp.wetLevel=rv(15);rp.inputHP=rv(16);rp.inputLP=rv(17);rp.enabled=reverbEnabled->load(std::memory_order_relaxed)>.5f;rp.preGlide=reverbPreGlide->load(std::memory_order_relaxed)>.5f;rp.detailRead=reverbDetailRead->load(std::memory_order_relaxed)>.5f;stereoReverb.configure(rp);
 std::array<vc::MultiHeadEcho::Head,4> heads;for(std::size_t i=0;i<4;++i)heads[i]={mhParameters[i*4]->load(),mhParameters[i*4+1]->load(),mhParameters[i*4+2]->load(),mhParameters[i*4+3]->load()};const bool mhOn=mhEnabled->load()>.5f;if(!mhOn)for(auto& h:heads)h.feedback=0;multiHead.configure(heads);const float mixTarget=mhOn?mhParameters[16]->load():0.f;const float mixCoefficient=(float)std::exp(-1./(fs*.01));
 vc::IntervalEcho::Parameters ip;ip.time=creativeParameters[0]->load();ip.feedback=creativeParameters[1]->load();ip.a=creativeParameters[2]->load();ip.b=creativeParameters[3]->load();ip.step=sequencerStep(creativeParameters[4]->load(),0);ip.cutoff=creativeParameters[5]->load();ip.mix=creativeParameters[6]->load();ip.enabled=creativeFlags[0]->load()>.5f;intervalEcho.configure(ip);
 layerLoom.configure(creativeParameters[7]->load(),creativeParameters[8]->load(),creativeParameters[9]->load(),creativeFlags[2]->load()>.5f,creativeFlags[1]->load()>.5f);layerLoom.command(loopCommands.exchange(0));
 stereoDelay.configure(p);const int count=juce::jmin(2,b.getNumChannels());const float trim=cached.outputTrim->load(std::memory_order_relaxed);
 for(int i=0;i<b.getNumSamples();++i){const float l=b.getSample(0,i),r=count>1?b.getSample(1,i):l;const auto delayed=stereoDelay.process(l,r);auto frame=stereoReverb.process(delayed[0],delayed[1]);if(mhOn)mhDrain=(std::size_t)(fs*4.1);else if(mhDrain)--mhDrain;const auto echo=multiHead.process(mhOn?(frame[0]+frame[1])*.5f:0);mhMix=mixTarget+mixCoefficient*(mhMix-mixTarget);if(std::abs(mhMix-mixTarget)<1.e-7f)mhMix=mixTarget;for(int ch=0;ch<2;++ch)frame[ch]=frame[ch]*(1-mhMix)+echo[ch]*mhMix;
  frame=intervalEcho.process(frame[0],frame[1]);frame=layerLoom.process(frame[0],frame[1]);
  for(int ch=0;ch<count;++ch){const float x=count==1?(frame[0]+frame[1])*.5f:frame[(std::size_t)ch];b.setSample(ch,i,juce::jlimit(-1.f,1.f,x*channels[(std::size_t)ch].outputSmoother.process(trim)));}
 }
 loopState.store((unsigned)layerLoom.layerCount()|(layerLoom.isRecording()?256u:0u)|(layerLoom.isPlaying()?512u:0u));
}
void VirtualCortexProcessor::commitPendingGridIR() noexcept {
 pendingGridIRs.consumeOne([this](std::size_t row,std::size_t col,
                                    const float* taps,std::size_t count) noexcept {
  gridAudio.setCabinetIR(row,col,taps,count);
 });
}
void VirtualCortexProcessor::commitPendingNeuralModels() noexcept {
 pendingNeuralModels.consumeOne([this](std::size_t row,std::size_t col,
                                       const vc::NeuralAmpModel* model) noexcept {
  gridAudio.setNeuralAmp(row,col,model);
 });
}
void VirtualCortexProcessor::updateNamStatus()noexcept {
 for(int r=0;r<4;++r)for(int c=0;c<8;++c)namStatus[r][c]=(int)gridAudio.liveAmpStatus(r,c);
}
bool VirtualCortexProcessor::loadGridNeuralModel(const juce::File& file,std::size_t row,std::size_t col,bool restoring){
 auto fail=[&](juce::String message){std::lock_guard<std::mutex> lock(assetMutex);lastModelError=std::move(message);return false;};
 if(!vc::SignalGrid::valid(row,col)||!file.existsAsFile())return fail("Model file is missing");
 if(!restoring&&getEditableGrid().get(row,col)->type!=vc::BlockType::Amp)return fail("Select an Amp block in the grid first");
 const bool nam=file.hasFileExtension("nam");
 if(!nam&&!file.hasFileExtension("vcmlp;txt"))return fail("Choose a .nam or .vcmlp model");
 vc::NeuralAmpModel legacy;std::unique_ptr<vc::LiveAmp> live;
 const double rate=assetSampleRate.load();
 try{
  if(nam){
#if VC_HAS_NAM
   live=vc::loadLiveNamAmp(file.getFullPathName().toStdString(),rate,restoring);
#else
   return fail("This build does not include the NAM backend");
#endif
  }else legacy=vc::loadNeuralAmpModel(file.getFullPathName().toStdString());
 }catch(const std::exception& e){return fail(juce::String::fromUTF8(e.what()));}
 std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
 std::lock_guard<std::mutex> assets(assetMutex);
 if(!restoring&&getEditableGrid().get(row,col)->type!=vc::BlockType::Amp){lastModelError="Selected slot changed while loading";return false;}
 if(live&&std::abs(fs-rate)>.5){live->prepare(fs);if(live->status()!=vc::LiveAmpStatus::Ready&&!(restoring&&live->status()==vc::LiveAmpStatus::RateMismatch)){lastModelError="Audio sample rate changed while loading; match the model rate and retry";return false;}}
 for(int i=0;i<32;++i)commitPendingNeuralModels();
 gridAudio.setNeuralAmp(row,col,nam?nullptr:&legacy);
 gridAudio.setLiveAmp(row,col,std::move(live));
 if(nam&&!restoring&&!gridNeuralPaths[row][col].endsWithIgnoreCase(".nam")){
  auto settings=getGridSlotParameters(row,col);settings.drive=settings.mix=.5f;setGridSlotParameters(row,col,settings);
 }
 gridNeuralPaths[row][col]=file.getFullPathName();lastModelError.clear();updateNamStatus();return true;
}
bool VirtualCortexProcessor::clearGridNeuralModel(std::size_t row,std::size_t col){
 if(!vc::SignalGrid::valid(row,col))return false;
 std::lock_guard<std::recursive_mutex> move(gridMoveMutex);std::lock_guard<std::mutex> assets(assetMutex);
 for(int i=0;i<32;++i)commitPendingNeuralModels();
 gridAudio.setLiveAmp(row,col,nullptr);gridAudio.setNeuralAmp(row,col,nullptr);gridNeuralPaths[row][col].clear();lastModelError.clear();updateNamStatus();return true;
}
bool VirtualCortexProcessor::isGridNAM(std::size_t row,std::size_t col)const {
 if(!vc::SignalGrid::valid(row,col))return false;std::lock_guard<std::mutex> lock(assetMutex);return gridNeuralPaths[row][col].endsWithIgnoreCase(".nam");
}
juce::String VirtualCortexProcessor::getLastModelError()const {std::lock_guard<std::mutex> lock(assetMutex);return lastModelError;}
juce::String VirtualCortexProcessor::getGridNeuralModelName(std::size_t row,std::size_t col)const {
 if(!vc::SignalGrid::valid(row,col))return "Invalid slot";
 std::lock_guard<std::mutex> guard(assetMutex);const auto& path=gridNeuralPaths[row][col];
 if(path.isEmpty())return "No neural model";
 juce::String suffix;
 switch((vc::LiveAmpStatus)namStatus[row][col].load()){
  case vc::LiveAmpStatus::Ready:suffix=" [NAM]";break;
  case vc::LiveAmpStatus::RateMismatch:suffix=" [rate mismatch - muted]";break;
  case vc::LiveAmpStatus::Fault:suffix=" [model fault - muted]";break;
  case vc::LiveAmpStatus::Missing:suffix=" [unavailable NAM - muted]";break;
  default:break;
 }
 return juce::File(path).getFileName()+suffix;
}
bool VirtualCortexProcessor::loadGridCabinetIR(const juce::File& file,
                                                std::size_t row, std::size_t col) {
 if (!vc::SignalGrid::valid(row,col) || !file.existsAsFile() ||
     !file.hasFileExtension("wav")) return false;
 // Decode/resample outside the audio callback. Oversized IRs are rejected.
 vc::LoadedCabinetIR decoded;
 try {
  decoded=vc::loadCabinetIRWav(file.getFullPathName().toStdString(),
                        static_cast<unsigned>(assetSampleRate.load(std::memory_order_acquire)), vc::PortableAudioEngine::maxIrTaps);
 } catch (const std::exception&) { return false; }
 if (decoded.taps.empty()) return false;
 std::lock_guard<std::mutex> guard(assetMutex);
 if (!pendingGridIRs.submit(row,col,decoded.taps.data(),decoded.taps.size())) return false;
 gridIRPaths[row][col]=file.getFullPathName();
 return true;
}
juce::String VirtualCortexProcessor::getGridCabinetIRName(std::size_t row,
                                                           std::size_t col) const {
 if (!vc::SignalGrid::valid(row,col)) return "Invalid slot";
 std::lock_guard<std::mutex> guard(assetMutex);
 const auto& path=gridIRPaths[row][col];
 return path.isEmpty() ? "No grid IR" : juce::File(path).getFileName();
}
bool VirtualCortexProcessor::loadCabinetIR(const juce::File& file){
 if(!file.existsAsFile() || !file.hasFileExtension("wav;aiff;aif")) return false;
 juce::AudioFormatManager formats;formats.registerBasicFormats();
 std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
 if(!reader || reader->lengthInSamples<=0)return false;
 std::lock_guard<std::mutex> guard(assetMutex);
 cabinetConvolution.loadImpulseResponse(file, juce::dsp::Convolution::Stereo::yes,
                                      juce::dsp::Convolution::Trim::yes, 0,
                                      juce::dsp::Convolution::Normalise::yes);
 cabinetIRName=file.getFileName();
 cabinetIRPath=file.getFullPathName();
 cabinetIRLoaded.store(true,std::memory_order_release);
 return true;
}
juce::String VirtualCortexProcessor::getCabinetIRName() const {
 std::lock_guard<std::mutex> guard(assetMutex);return cabinetIRName;
}
bool VirtualCortexProcessor::hasScene(int index) const {
 if(index<0||index>=8)return false;
 std::lock_guard<std::mutex> lock(sceneMutex);return scenes[(std::size_t)index].isValid();
}
bool VirtualCortexProcessor::storeScene(int index) {
 std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
 if(index<0||index>=8)return false;
 juce::ValueTree snapshot("Scene");
 for(auto* base:getParameters())if(auto* p=dynamic_cast<juce::RangedAudioParameter*>(base)){
  juce::ValueTree value("Value");value.setProperty("id",p->paramID,nullptr);
  value.setProperty("normalised",p->getValue(),nullptr);snapshot.addChild(value,-1,nullptr);
 }
 const auto grid=getEditableGrid();
 for(std::size_t r=0;r<4;++r){
  snapshot.setProperty("lane"+juce::String((int)r),isGridLaneEnabled(r),nullptr);
  for(std::size_t c=0;c<8;++c){
   juce::ValueTree slot("Slot");const auto block=*grid.get(r,c);const auto p=getGridSlotParameters(r,c);
   slot.setProperty("row",(int)r,nullptr);slot.setProperty("col",(int)c,nullptr);
   slot.setProperty("type",(int)block.type,nullptr);slot.setProperty("enabled",block.enabled,nullptr);
   slot.setProperty("drive",p.drive,nullptr);slot.setProperty("mix",p.mix,nullptr);
   slot.setProperty("time",p.time,nullptr);slot.setProperty("feedback",p.feedback,nullptr);
   slot.setProperty("rate",p.rate,nullptr);slot.setProperty("depth",p.depth,nullptr);
   slot.setProperty("adjustableGate",p.adjustableGate,nullptr);
   slot.setProperty("detailedModulation",p.detailedModulation,nullptr);
   slot.setProperty("repeatFx",p.repeatFx,nullptr);saveAdvanced(slot,(int)r,(int)c,"advanced_");snapshot.addChild(slot,-1,nullptr);
  }
 }
 std::lock_guard<std::mutex> lock(sceneMutex);scenes[(std::size_t)index]=snapshot;activeScene.store(index);return true;
}
bool VirtualCortexProcessor::recallScene(int index) {
 std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
 if(index<0||index>=8)return false;
 juce::ValueTree snapshot;
 {std::lock_guard<std::mutex> lock(sceneMutex);snapshot=scenes[(std::size_t)index];}
 if(!snapshot.isValid())return false;
 for(const auto& value:snapshot){
  if(value.hasType("Value")){
   const float v=(float)value.getProperty("normalised",0.f);
   if(std::isfinite(v))if(auto* p=parameters.getParameter(value.getProperty("id").toString()))
    p->setValueNotifyingHost(juce::jlimit(0.f,1.f,v));
  }else if(value.hasType("Slot")){
   const int r=value.getProperty("row",-1),c=value.getProperty("col",-1);
   if(r<0||r>=4||c<0||c>=8)continue;
   auto block=*getEditableGrid().get((std::size_t)r,(std::size_t)c);
   // Shared topology: never apply old settings to a replacement device.
   if((int)block.type!=(int)value.getProperty("type",-1))continue;
   auto p=getGridSlotParameters(r,c);
   p.drive=value.getProperty("drive",p.drive);p.mix=value.getProperty("mix",p.mix);
   p.time=value.getProperty("time",p.time);p.feedback=value.getProperty("feedback",p.feedback);
   p.rate=value.getProperty("rate",p.rate);p.depth=value.getProperty("depth",p.depth);
   p.adjustableGate=(bool)value.getProperty("adjustableGate",false);
   p.detailedModulation=(bool)value.getProperty("detailedModulation",false);
   p.repeatFx=value.getProperty("repeatFx",false);setGridSlotParameters(r,c,p);loadAdvanced(value,r,c,"advanced_");
   block.enabled=value.getProperty("enabled",true);setGridBlock(r,c,block);
  }
 }
 for(std::size_t r=0;r<4;++r)setGridLaneEnabled(r,(bool)snapshot.getProperty("lane"+juce::String((int)r),true));
 activeScene.store(index);return true;
}
void VirtualCortexProcessor::getStateInformation(juce::MemoryBlock& dest){
 std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
 auto state=parameters.copyState();
 state.setProperty("routingMode",getRoutingMode(),nullptr);
 const auto savedRoutes=getRowRouting();
 state.setProperty("smoothRoutingModes",savedRoutes.smoothRoutingModes,nullptr);
 state.setProperty("smoothRowOutputs",savedRoutes.smoothRowOutputs,nullptr);
 state.setProperty("smoothSources",savedRoutes.smoothSources,nullptr);
 state.setProperty("smoothRowSwitches",savedRoutes.smoothRowSwitches,nullptr);
 state.setProperty("smoothRowEntries",savedRoutes.smoothRowEntries,nullptr);
 state.setProperty("smoothSourceTaps",savedRoutes.smoothSourceTaps,nullptr);
 state.setProperty("rowRoutingAverage",savedRoutes.average,nullptr);
 for(int r=0;r<4;++r){const auto key="route_"+juce::String(r)+"_";const auto& p=savedRoutes.rows[r];
  state.setProperty(key+"entry",p.entryColumn,nullptr);for(int from=0;from<4;++from)state.setProperty(key+"tap_"+juce::String(from),p.sourceTaps[from],nullptr);
  state.setProperty(key+"sources",(int)p.sources,nullptr);state.setProperty(key+"channel",p.channel,nullptr);state.setProperty(key+"gain",p.gainDb,nullptr);state.setProperty(key+"balance",p.balance,nullptr);state.setProperty(key+"invert",p.invert,nullptr);state.setProperty(key+"output",p.output,nullptr);
 }
 state.removeChild(state.getChildWithName("ScenesV1"),nullptr);
 juce::ValueTree bank("ScenesV1");
 {std::lock_guard<std::mutex> lock(sceneMutex);
  bank.setProperty("selected",activeScene.load(),nullptr);
  for(int i=0;i<8;++i)if(scenes[(std::size_t)i].isValid()){
   auto copy=scenes[(std::size_t)i].createCopy();copy.setProperty("index",i,nullptr);bank.addChild(copy,-1,nullptr);
  }
 }
 state.addChild(bank,-1,nullptr);
 std::lock_guard<std::mutex> guard(assetMutex);
 state.setProperty("cabinetIRPath",cabinetIRPath, nullptr);
 const auto bytes=vc::encodeGrid(getEditableGrid());
 state.setProperty("gridV1",juce::String::toHexString(bytes.data(),static_cast<int>(bytes.size()),0),nullptr);
 state.setProperty("gridLanes",static_cast<int>(gridLanes.load()),nullptr);
 for(std::size_t row=0;row<4;++row)for(std::size_t col=0;col<8;++col){
  const auto p=getGridSlotParameters(row,col);
  const auto key="slot_"+juce::String(static_cast<int>(row))+"_"+juce::String(static_cast<int>(col))+"_";
  state.setProperty(key+"drive",p.drive,nullptr);state.setProperty(key+"mix",p.mix,nullptr);
  state.setProperty(key+"time",p.time,nullptr);state.setProperty(key+"feedback",p.feedback,nullptr);
  state.setProperty(key+"rate",p.rate,nullptr);state.setProperty(key+"depth",p.depth,nullptr);
  state.setProperty(key+"adjustableGate",p.adjustableGate,nullptr);
  state.setProperty(key+"detailedModulation",p.detailedModulation,nullptr);
  state.setProperty(key+"repeatFx",p.repeatFx,nullptr);saveAdvanced(state,(int)row,(int)col,key+"advanced_");
  state.setProperty(key+"irPath",gridIRPaths[row][col],nullptr);
  state.setProperty(key+"neuralPath",gridNeuralPaths[row][col],nullptr);
 }
 std::unique_ptr<juce::XmlElement> xml(state.createXml());copyXmlToBinary(*xml,dest);
}
void VirtualCortexProcessor::setStateInformation(const void* data,int size){
 (void)restoreStateInformation(data,size);
}
bool VirtualCortexProcessor::loadShredLeadPreset(){
 const vc::ShredLeadRig rig;
 const auto current=parameters.copyState();
 juce::ValueTree state(current.getType());
 for(const auto& child:current){
  const auto id=child.getProperty("id").toString();
  if(id.isEmpty())continue;
  if(auto* parameter=parameters.getParameter(id)){
   auto value=child.createCopy();
   const float normalized=id=="gridMode"?1.f:parameter->getDefaultValue();
   value.setProperty("value",parameter->convertFrom0to1(normalized),nullptr);
   state.addChild(value,-1,nullptr);
  }
 }
 const auto grid=vc::encodeGrid(rig.grid);
 state.setProperty("gridV1",juce::String::toHexString(grid.data(),static_cast<int>(grid.size()),0),nullptr);
 int laneMask=0;
 for(std::size_t row=0;row<rig.lanes.size();++row)
  if(rig.lanes[row])laneMask|=1<<row;
 state.setProperty("gridLanes",laneMask,nullptr);
 state.setProperty("routingMode",static_cast<int>(rig.mode),nullptr);
 for(int row=0;row<static_cast<int>(vc::SignalGrid::rows);++row){
  for(int col=0;col<static_cast<int>(vc::SignalGrid::columns);++col){
   const auto p=row==0?rig.slots[col]:vc::SlotParameters{};
   const auto key="slot_"+juce::String(row)+"_"+juce::String(col)+"_";
   state.setProperty(key+"drive",p.drive,nullptr);
   state.setProperty(key+"mix",p.mix,nullptr);
   state.setProperty(key+"time",p.time,nullptr);
   state.setProperty(key+"feedback",p.feedback,nullptr);
   state.setProperty(key+"rate",p.rate,nullptr);
   state.setProperty(key+"depth",p.depth,nullptr);
   if(row==0&&col<static_cast<int>(rig.blocks.size()))
    writeAdvancedState(state,key+"advanced_",static_cast<int>(rig.blocks[col]),rig.advanced[col]);
  }
 }
 auto xml=state.createXml();
 juce::MemoryBlock data;
 copyXmlToBinary(*xml,data);
 return restoreStateInformation(data.getData(),static_cast<int>(data.getSize()));
}
bool VirtualCortexProcessor::restoreStateInformation(const void* data,int size){
 if(data==nullptr||size<=0)return false;
 std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
 std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size));
 if(xml&&xml->hasTagName(parameters.state.getType())){
  auto restored=juce::ValueTree::fromXml(*xml);
  setRoutingMode((int)restored.getProperty("routingMode",0));
  vc::RowRouting routes;
  routes.smoothRoutingModes=(bool)restored.getProperty("smoothRoutingModes",false);
  routes.smoothRowOutputs=(bool)restored.getProperty("smoothRowOutputs",false);
  routes.smoothSources=(bool)restored.getProperty("smoothSources",false);
  routes.smoothRowSwitches=(bool)restored.getProperty("smoothRowSwitches",false);
  routes.smoothRowEntries=(bool)restored.getProperty("smoothRowEntries",false);
  routes.smoothSourceTaps=(bool)restored.getProperty("smoothSourceTaps",false);routes.average=(bool)restored.getProperty("rowRoutingAverage",true);
  for(int r=0;r<4;++r){const auto key="route_"+juce::String(r)+"_";auto& p=routes.rows[r];p.entryColumn=(int)restored.getProperty(key+"entry",0);for(int from=0;from<4;++from)p.sourceTaps[from]=(int)restored.getProperty(key+"tap_"+juce::String(from),8);p.sources=(unsigned)(int)restored.getProperty(key+"sources",1);p.channel=(int)restored.getProperty(key+"channel",0);p.gainDb=(float)restored.getProperty(key+"gain",0.f);p.balance=(float)restored.getProperty(key+"balance",0.f);p.invert=(bool)restored.getProperty(key+"invert",false);p.output=(bool)restored.getProperty(key+"output",true);}
  if(!setRowRouting(routes))setRowRouting(vc::RowRouting{});
  const auto bank=restored.getChildWithName("ScenesV1");
  {std::lock_guard<std::mutex> lock(sceneMutex);scenes={};activeScene.store(-1);
   if(bank.isValid()){
    for(const auto& scene:bank){const int i=scene.getProperty("index",-1);
     if(scene.hasType("Scene")&&i>=0&&i<8&&scene.getNumChildren()<=256)scenes[(std::size_t)i]=scene.createCopy();
    }
    const int selected=bank.getProperty("selected",-1);
    if(selected>=0&&selected<8&&scenes[(std::size_t)selected].isValid())activeScene.store(selected);
   }
  }
  restored.removeChild(bank,nullptr);
  const auto path=restored.getProperty("cabinetIRPath").toString();
  const auto gridHex=restored.getProperty("gridV1").toString();
  if(gridHex.length()==static_cast<int>(vc::GridBytes{}.size()*2)){
   vc::GridBytes bytes{};bool valid=true;
   for(std::size_t i=0;i<bytes.size();++i){
    const auto hi=juce::CharacterFunctions::getHexDigitValue(gridHex[static_cast<int>(i*2)]);
    const auto lo=juce::CharacterFunctions::getHexDigitValue(gridHex[static_cast<int>(i*2+1)]);
    if(hi<0||lo<0){valid=false;break;}bytes[i]=static_cast<std::uint8_t>((hi<<4)|lo);
   }
   vc::SignalGrid grid;
   if(valid&&vc::decodeGrid(bytes,grid)){
    for(std::size_t r=0;r<4;++r)for(std::size_t c=0;c<8;++c)setGridBlock(r,c,*grid.get(r,c));
    gridLanes.store(static_cast<std::uint8_t>(juce::jlimit(0,15,static_cast<int>(restored.getProperty("gridLanes",3)))));
   }
  }
  for(std::size_t row=0;row<4;++row)for(std::size_t col=0;col<8;++col){
   auto p=getGridSlotParameters(row,col);
   const auto key="slot_"+juce::String(static_cast<int>(row))+"_"+juce::String(static_cast<int>(col))+"_";
   if(restored.hasProperty(key+"drive"))p.drive=static_cast<float>(restored.getProperty(key+"drive"));
   if(restored.hasProperty(key+"mix"))p.mix=static_cast<float>(restored.getProperty(key+"mix"));
   if(restored.hasProperty(key+"time"))p.time=static_cast<float>(restored.getProperty(key+"time"));
   if(restored.hasProperty(key+"feedback"))p.feedback=static_cast<float>(restored.getProperty(key+"feedback"));
   if(restored.hasProperty(key+"rate"))p.rate=static_cast<float>(restored.getProperty(key+"rate"));
   if(restored.hasProperty(key+"depth"))p.depth=static_cast<float>(restored.getProperty(key+"depth"));
   p.adjustableGate=(bool)restored.getProperty(key+"adjustableGate",false);
   p.detailedModulation=(bool)restored.getProperty(key+"detailedModulation",false);
   p.repeatFx=static_cast<bool>(restored.getProperty(key+"repeatFx",false));
   setGridSlotParameters(row,col,p);loadAdvanced(restored,(int)row,(int)col,key+"advanced_");
   const auto neuralPath=restored.getProperty(key+"neuralPath").toString();
   if(neuralPath.isEmpty())clearGridNeuralModel(row,col);
   else if(!loadGridNeuralModel(juce::File(neuralPath),row,col,true)){
    clearGridNeuralModel(row,col);
    if(neuralPath.endsWithIgnoreCase(".nam")){
     // A missing/rejected NAM must not silently become the basic amp.
     std::lock_guard<std::mutex> guard(assetMutex);
     gridAudio.setLiveAmp(row,col,std::make_unique<vc::UnavailableLiveAmp>());
     gridNeuralPaths[row][col]=neuralPath;updateNamStatus();
    }
   }
   const auto gridPath=restored.getProperty(key+"irPath").toString();
   if(gridPath.isEmpty() || !loadGridCabinetIR(juce::File(gridPath),row,col)){
    std::lock_guard<std::mutex> guard(assetMutex);
    pendingGridIRs.submit(row,col,nullptr,0);gridIRPaths[row][col].clear();
   }
  }
  const auto current=parameters.copyState();
  auto addDefault=[&](const char* id){if(restored.getChildWithProperty("id",id).isValid())return;auto node=current.getChildWithProperty("id",id).createCopy();if(node.isValid())if(auto* parameter=parameters.getParameter(id)){node.setProperty("value",parameter->convertFrom0to1(parameter->getDefaultValue()),nullptr);restored.addChild(node,-1,nullptr);}};
  addDefault("scPitch");
  for(auto id:{"ieBpm","ieBeats","ieSync","scBpm","scBeats","scSync"})addDefault(id);
  const char* trackingIDs[]={"syMix","syTranspose","syDetune","syCutoff","syResonance","syAttack","syRelease","syGlide","syWave","syGate","scBits","scRate","scCutoff","scStepMs","scDepth","scMix","scMode","scStutterMs","scStutter","scStep1","scStep2","scStep3","scStep4","scStep5","scStep6","syOn","syMidi","scOn"};for(auto id:trackingIDs)addDefault(id);
  const char* creativeIDs[]={"ieTime","ieFeedback","ieA","ieB","ieStep","ieCutoff","ieMix","llLevel","llRate","llCutoff","ieOn","llOn","llReverse"};for(auto id:creativeIDs)addDefault(id);
  const char* mhIDs[]={"mh1Time","mh1Level","mh1Pan","mh1Feedback","mh2Time","mh2Level","mh2Pan","mh2Feedback","mh3Time","mh3Level","mh3Pan","mh3Feedback","mh4Time","mh4Level","mh4Pan","mh4Feedback","mhMix","mhOn"};for(auto id:mhIDs)addDefault(id);
  for(const auto* id:vc::stereoDelayIDs)addDefault(id);for(const auto* id:vc::stereoDelayFlagIDs)addDefault(id);
  for(const auto* id:vc::stereoReverbIDs)addDefault(id);addDefault("stereoReverbOn");addDefault("srPreGlide");addDefault("srDetailRead");
  parameters.replaceState(restored);
  if(path.isEmpty() || !loadCabinetIR(juce::File(path))){
   std::lock_guard<std::mutex> guard(assetMutex);
   cabinetIRPath.clear();cabinetIRName="No IR loaded";
   cabinetIRLoaded.store(false,std::memory_order_release);
  }
  // Publish only after a valid state has completed restoration. Editors poll
  // this marker; no GUI calls are made on a host's state-loading thread.
  stateRecallCounter.fetch_add(1,std::memory_order_release);
  return true;
 }
 return false;
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new VirtualCortexProcessor();}
