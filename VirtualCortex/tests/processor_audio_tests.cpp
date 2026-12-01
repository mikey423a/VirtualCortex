#include "PluginProcessor.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>
#include <stdexcept>
#if defined(_MSC_VER)
 #include <malloc.h>
#endif

namespace allocationProbe { thread_local bool enabled=false; thread_local std::size_t count=0; }
void* operator new(std::size_t n){if(allocationProbe::enabled)++allocationProbe::count;if(void* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete(void* p) noexcept{std::free(p);}
void operator delete[](void* p) noexcept{std::free(p);}
void operator delete(void* p,std::size_t) noexcept{std::free(p);}
void operator delete[](void* p,std::size_t) noexcept{std::free(p);}
void* operator new(std::size_t n,std::align_val_t alignment){
 if(allocationProbe::enabled)++allocationProbe::count;
 #if defined(_MSC_VER)
  if(void* p=_aligned_malloc(n?n:1,(std::size_t)alignment))return p;
 #else
  void* p=nullptr;if(posix_memalign(&p,(std::size_t)alignment,n?n:1)==0)return p;
 #endif
 throw std::bad_alloc();
}
void* operator new[](std::size_t n,std::align_val_t a){return ::operator new(n,a);}
void operator delete(void* p,std::align_val_t) noexcept{
 #if defined(_MSC_VER)
  _aligned_free(p);
 #else
  std::free(p);
 #endif
}
void operator delete[](void* p,std::align_val_t a) noexcept{::operator delete(p,a);}
void operator delete(void* p,std::size_t,std::align_val_t a) noexcept{::operator delete(p,a);}
void operator delete[](void* p,std::size_t,std::align_val_t a) noexcept{::operator delete(p,a);}

namespace {
void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
void set(VirtualCortexProcessor& p,const char* id,float value){auto* parameter=p.parameters.getParameter(id);check(parameter!=nullptr,"Missing test parameter");parameter->setValueNotifyingHost(parameter->convertTo0to1(value));}
void prepare(VirtualCortexProcessor& p,double rate=48000,int block=128){p.setRateAndBufferSizeDetails(rate,block);p.prepareToPlay(rate,block);}
void layout(VirtualCortexProcessor& p,int inputs,int outputs){auto b=p.getBusesLayout();b.inputBuses.set(0,inputs==1?juce::AudioChannelSet::mono():juce::AudioChannelSet::stereo());b.outputBuses.set(0,outputs==1?juce::AudioChannelSet::mono():juce::AudioChannelSet::stereo());check(p.setBusesLayout(b),"Requested mono/stereo layout rejected");}
void grid(VirtualCortexProcessor& p,vc::BlockType type){for(std::size_t r=0;r<4;++r){p.setGridLaneEnabled(r,r==0);for(std::size_t c=0;c<8;++c)p.setGridBlock(r,c,{vc::BlockType::Empty,true});}p.setGridBlock(0,0,{type,true});set(p,"gridMode",1);}
float settle(VirtualCortexProcessor& p,float input,int blocks=80){juce::AudioBuffer<float> b(p.getTotalNumOutputChannels(),128);juce::MidiBuffer midi;for(int block=0;block<blocks;++block){for(int ch=0;ch<b.getNumChannels();++ch)for(int i=0;i<128;++i)b.setSample(ch,i,input);p.processBlock(b,midi);}return b.getSample(0,127);}
juce::MemoryBlock state(VirtualCortexProcessor& p){juce::MemoryBlock b;p.getStateInformation(b);return b;}
void restore(VirtualCortexProcessor& p,const juce::MemoryBlock& b){p.setStateInformation(b.getData(),(int)b.getSize());}
void saveModel(const juce::File& f){std::unique_ptr<juce::FileOutputStream> out(f.createOutputStream());check(out!=nullptr,"Model fixture write failed");*out<<"VCMLP1\n";for(int i=0;i<80;++i)*out<<"0 ";*out<<"0.25\n";}
void saveIR(const juce::File& f){juce::WavAudioFormat format;auto* stream=f.createOutputStream().release();check(stream!=nullptr,"IR fixture write failed");std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(stream,48000.,1,16,{},0));if(!writer){delete stream;throw std::runtime_error("IR fixture encoder failed");}juce::AudioBuffer<float> ir(1,1);ir.setSample(0,0,.5f);check(writer->writeFromAudioSampleBuffer(ir,0,1),"IR fixture output failed");}
void serialDry(VirtualCortexProcessor& p){for(const char* id:{"gateOn","ampOn","cabOn","eqOn","delayOn","reverbOn","tremOn"})set(p,id,0);}
}
int runProcessorAudioTests(){
 try {
  auto folder=juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("VirtualCortexAudio",{},false);
  check(folder.createDirectory().wasOk(),"Fixture directory failed");
  struct Cleanup {juce::File dir;~Cleanup(){dir.deleteRecursively();}} cleanup{folder};
  {
   auto render=[](int channel,bool follow,bool split=false,int sequence=0){
    auto p=std::make_unique<VirtualCortexProcessor>();
    layout(*p,1,2);grid(*p,vc::BlockType::ChordalResonator);prepare(*p);
    check(p->acceptsMidi(),"Host MIDI input unavailable");
    p->setAdvancedValue(0,0,13,follow?1.f:0.f);
    const auto saved=p->getAdvancedValues(0,0);
    juce::AudioBuffer<float> audio(2,128);juce::MidiBuffer midi;std::vector<float> output;
    for(int block=0;block<12;++block){
     const int eventAt=block==1?37:block==9?13:0;
     for(int offset=0;offset<128;){
      const int length=(split&&eventAt>offset)?eventAt-offset:128-offset;
      audio.setSize(2,length,false,false,true);
      midi.clear();
      if(eventAt>=offset&&eventAt<offset+length){
       if(block==1)midi.addEvent(juce::MidiMessage::noteOn(channel,69,(juce::uint8)100),eventAt-offset);
       if(sequence==1){
        if(block==2)midi.addEvent(juce::MidiMessage::noteOn(channel,69,(juce::uint8)80),eventAt-offset);
        if(block==3)midi.addEvent(juce::MidiMessage::noteOff(channel,69),eventAt-offset);
        if(block==4)midi.addEvent(juce::MidiMessage::controllerEvent(channel,64,127),eventAt-offset);
        if(block==5)midi.addEvent(juce::MidiMessage::noteOff(channel,69),eventAt-offset);
        if(block==9)midi.addEvent(juce::MidiMessage::controllerEvent(channel,64,0),eventAt-offset);
       }else if(block==9)midi.addEvent(juce::MidiMessage::allNotesOff(channel),eventAt-offset);
      }
      for(int i=0;i<length;++i)audio.setSample(0,i,.25f*std::sin(.035f*(block*128+offset+i)));
      p->processBlock(audio,midi);
      check(midi.isEmpty(),"Input MIDI echoed to output");
      output.insert(output.end(),audio.getReadPointer(0),audio.getReadPointer(0)+length);
      offset+=length;
     }
    }
    check(p->getAdvancedValues(0,0)==saved,"Incoming MIDI overwrote saved voicing");
    return output;
   };
   const auto enabled=render(1,true),disabled=render(1,false),other=render(2,true);
   check(disabled==other,"Unselected MIDI channel retuned chord");
   check(std::equal(disabled.begin(),disabled.begin()+165,enabled.begin()),"Chord retuned before MIDI offset");
   check(enabled!=disabled,"Host note did not retune resonator");
   check(enabled==render(1,true,true),"In-block MIDI and host-boundary events produced different audio");
   // Same sounding pitch throughout: two key presses, two releases and a sustain pedal
   // must render exactly like one held note released at the pedal-up sample.
   check(enabled==render(1,true,false,1),"Repeated key or sustain changed the sounding chord early");
   check(enabled==render(1,true,true,1),"Pedal release timing depends on host buffer boundaries");
   auto p=std::make_unique<VirtualCortexProcessor>();
   grid(*p,vc::BlockType::ChordalResonator);prepare(*p);
   p->applyResonatorShape(0,0,0);
   p->setAdvancedValue(0,0,12,-7);p->setAdvancedValue(0,0,13,1);
   const auto expected=p->getAdvancedValues(0,0);
   const auto saved=state(*p);
   auto xml=juce::AudioProcessor::getXmlFromBinary(saved.getData(),(int)saved.getSize());
   check(xml&&xml->hasAttribute("slot_0_0_advanced_crMidi"),"Missing resonator state");
   xml->removeAttribute("slot_0_0_advanced_crMidi");
   xml->removeAttribute("slot_0_0_advanced_crTranspose");
   juce::MemoryBlock legacy;
   juce::AudioProcessor::copyXmlToBinary(*xml,legacy);
   restore(*p,legacy);
   auto old=expected;old[12]=old[13]=0;
   check(p->getAdvancedValues(0,0)==old,"Legacy recall changed notes or enabled MIDI/transpose");
   restore(*p,saved);
   check(p->getAdvancedValues(0,0)==expected,"Resonator voicing recall lost settings");
  }
  {
   struct TransportHead:juce::AudioPlayHead {
    bool playing=true;
    juce::Optional<PositionInfo> getPosition() const override {
     PositionInfo position;
     position.setIsPlaying(playing);
     return position;
    }
   };
   auto render=[](bool hostStop,bool sendPanic,bool hostBypass=false,bool sendMonitoredNote=true){
    TransportHead host;
    auto p=std::make_unique<VirtualCortexProcessor>();
    layout(*p,1,2);grid(*p,vc::BlockType::ChordalResonator);prepare(*p);
    p->setAdvancedValue(0,0,13,1.f);
    p->setPlayHead(&host);
    juce::AudioBuffer<float> audio(2,128);
    juce::MidiBuffer midi;
    std::vector<float> output;
    for(int block=0;block<32;++block){
     host.playing=!hostStop||block<16||block>=24;
     midi.clear();
     if(block==1)midi.addEvent(juce::MidiMessage::noteOn(1,69,(juce::uint8)100),37);
     if(block==2)midi.addEvent(juce::MidiMessage::controllerEvent(1,64,127),0);
     if(block==3)midi.addEvent(juce::MidiMessage::noteOff(1,69),0);
     if(block==16&&sendPanic)midi.addEvent(juce::MidiMessage::allNotesOff(1),0);
     if(block==20&&sendMonitoredNote)midi.addEvent(juce::MidiMessage::noteOn(1,57,(juce::uint8)100),17);
     if(block==28)midi.addEvent(juce::MidiMessage::noteOff(1,57),0);
     audio.clear();
     if(hostBypass&&block>=16&&block<24){
      audio.setSample(0,0,.125f);
      const auto eventCount=midi.getNumEvents();
      p->processBlockBypassed(audio,midi);
      check(audio.getSample(0,0)==.125f&&midi.getNumEvents()==eventCount,
            "Host bypass changed dry audio or MIDI passthrough");
     }else{
      if(block<16||block>=(hostBypass?28:20))
       for(int i=0;i<128;++i)audio.setSample(0,i,.25f*std::sin(.035f*(block*128+i)));
      p->processBlock(audio,midi);
     }
     output.insert(output.end(),audio.getReadPointer(0),audio.getReadPointer(0)+128);
    }
    return output;
   };
   const auto stopped=render(true,false),reference=render(false,true);
   check(stopped==reference,"Transport stop differed from MIDI panic or cut monitored notes");
   check(stopped!=render(false,false),"Transport fixture did not detect a stuck pitch");
   float tailEnergy=0.f;
   for(int i=16*128;i<20*128;++i)tailEnergy+=stopped[i]*stopped[i];
   check(tailEnergy>1.e-8f,"Transport stop cleared the resonator tail");

   const auto bypassedStop=render(true,false,true);
   check(bypassedStop==render(false,true,true),"Host bypass missed the transport stop");
   check(bypassedStop!=render(false,false,true),"Host bypass did not detect stale sustain");
   check(bypassedStop!=render(true,false,true,false),"Host bypass missed live MIDI while stopped");
   tailEnergy=0.f;
   for(int i=24*128;i<28*128;++i)tailEnergy+=bypassedStop[i]*bypassedStop[i];
   check(tailEnergy>1.e-8f,"Host bypass cleared the resonator tail");
  }
  // A new branch uses spare rows and round-trips through normal preset state.
  {
   auto p=std::make_unique<VirtualCortexProcessor>();
   layout(*p,1,2);grid(*p,vc::BlockType::Gain);
   auto gain=vc::SlotParameters{};gain.drive=1.f;
   p->setGridSlotParameters(0,0,gain);
   const auto revision=p->routingRevision();
   const auto recall=p->stateRecallRevision();
   p->setRoutingMode(1);
   check(!p->addParallelEffect(0,0,1,vc::BlockType::Delay,0,revision,recall)
         &&p->availableParallelRows(0,0,1)==0,"Series routing allowed parallel insertion");
   p->setRoutingMode(0);
   check(p->availableParallelRows(0,0,0)==14u,"Parallel rows did not expose spare destinations");
   check(!p->addParallelEffect(0,0,0,vc::BlockType::Delay,0,revision,recall),"Parallel insert replaced an enabled row");
   check(p->addParallelEffect(0,0,1,vc::BlockType::Delay,0,revision,recall),"Direct-input parallel insert failed");
   check(p->getRowRouting().rows[1].sources==1&&p->isGridLaneEnabled(1),"Parallel insert changed hidden custom sources or left the row muted");
   p->setRoutingMode(3);
   auto routes=p->getRowRouting();
    routes.rows[2].sourceTaps[0]=3;
    check(p->setRowRouting(routes),"Dormant tap fixture failed");
    check(p->availableParallelRows(0,0,3)==8u,"Custom branch offered a row with a saved tap");
    check(!p->addParallelEffect(0,0,2,vc::BlockType::Delay,3,p->routingRevision(),recall)
          &&!p->isGridLaneEnabled(2)&&p->getRowRouting().rows[2].sourceTaps[0]==3,
          "Custom insert overwrote a dormant tap");
    routes.rows[2]=vc::RowRoute{};
   routes.rows[2].gainDb=-6.f;
   check(p->setRowRouting(routes),"Custom spare row fixture failed");
   check(p->availableParallelRows(0,0,3)==8u,"Custom branch offered an existing or configured row");
   check(!p->addParallelEffect(0,0,3,vc::BlockType::Delay,3,revision,recall),"Stale branch menu changed routing");
   const auto source=*p->getEditableGrid().get(0,0);
   const auto menuRouting=p->routingRevision();
   check(p->setGridBlock(0,0,{vc::BlockType::EQ,true}),"Could not replace parallel source");
   check(!p->addParallelEffect(0,0,3,vc::BlockType::Reverb,3,menuRouting,recall,source)
         &&!p->isGridLaneEnabled(3),"Stale menu inserted a branch after a replacement block");
   check(p->setGridBlock(0,0,{source.type,false}),"Could not bypass parallel source");
   check(!p->addParallelEffect(0,0,3,vc::BlockType::Reverb,3,menuRouting,recall,source)
         &&!p->isGridLaneEnabled(3),"Stale menu inserted a branch after the source was bypassed");
   check(p->setGridBlock(0,0,source),"Could not restore parallel source");
   p->setGridSlotParameters(0,0,gain);
   check(p->addParallelEffect(0,0,3,vc::BlockType::Reverb,3,menuRouting,recall,source),"Tapped parallel insert failed");
   const auto saved=state(*p);
   auto q=std::make_unique<VirtualCortexProcessor>();layout(*q,1,2);restore(*q,saved);
   check(q->getRoutingMode()==3&&q->isGridLaneEnabled(3)&&q->getEditableGrid().get(3,0)->type==vc::BlockType::Reverb,
         "Parallel device or lane flag failed to recall");
   const auto restored=q->getRowRouting();
   check(restored.rows[3].sources==2&&restored.rows[3].sourceTaps[0]==1&&restored.rows[3].entryColumn==0&&
         restored.rows[3].output&&restored.rows[0].output&&restored.rows[2].gainDb==-6.f,
         "Branch changed unrelated routing or failed to recall its tap");
   auto spare=q->getRowRouting();
   spare.rows[2]=vc::RowRoute{};
   check(q->setRowRouting(spare)&&q->availableParallelRows(0,0,3)==4u,"Recall guard fixture row unavailable");
   check(!q->addParallelEffect(0,0,2,vc::BlockType::Delay,3,q->routingRevision(),recall),"Stale menu survived preset recall");
   check(q->setRowRouting(restored),"Could not restore the reference routing");
   auto render=[](VirtualCortexProcessor& processor){
    prepare(processor);
    juce::AudioBuffer<float> block(2,128);
    juce::MidiBuffer midi;
    std::vector<float> output;
    for(int i=0;i<160;++i){
     block.clear();
     if(i<12)for(int j=0;j<128;++j)block.setSample(0,j,.06f*std::sin(.03f*(128*i+j)));
     processor.processBlock(block,midi);
     output.insert(output.end(),block.getReadPointer(0),block.getReadPointer(0)+128);
    }
    return output;
   };
   const auto direct=render(*p),recalled=render(*q);
   check(direct==recalled,"Recalled parallel branch changed audio");
   p->setGridLaneEnabled(3,false);
   const auto muted=render(*p);
   check(direct!=muted,"Added reverb branch did not contribute output");
  }
  // Host BPM wins over manual fallback; synchronized output matches equal manual ms.
  {
   struct TempoHead:juce::AudioPlayHead {juce::Optional<PositionInfo> getPosition() const override {PositionInfo p;p.setBpm(120.);return p;}} host;
   auto render=[&](bool sync,float beats,float bpm,bool useHost){auto p=std::make_unique<VirtualCortexProcessor>();layout(*p,1,2);grid(*p,vc::BlockType::Empty);prepare(*p);set(*p,"scOn",1);set(*p,"scMix",1);set(*p,"scMode",2);set(*p,"scBits",8);set(*p,"scStepMs",125);set(*p,"scSync",sync?1:0);set(*p,"scBpm",bpm);set(*p,"scBeats",beats);if(useHost)p->setPlayHead(&host);juce::AudioBuffer<float>b(2,128);juce::MidiBuffer midi;std::vector<float>out;out.reserve(25600);
    for(int block=0;block<200;++block){for(int i=0;i<128;++i)b.setSample(0,i,.2f*std::sin((block*128+i)*.057f));p->processBlock(b,midi);for(int i=0;i<128;++i)out.push_back(b.getSample(0,i));}p->setPlayHead(nullptr);return out;};
   const auto manual=render(false,.25f,120,false),fallback=render(true,.25f,120,false),hosted=render(true,.25f,60,true),slower=render(true,.5f,120,false);
   double difference=0;for(std::size_t i=0;i<manual.size();++i){check(std::abs(manual[i]-fallback[i])<1.e-6f,"Fallback sync timing differs");check(std::abs(manual[i]-hosted[i])<1.e-6f,"Host BPM did not override fallback");difference+=std::abs(manual[i]-slower[i]);}check(difference>1,"Beat division did not alter sequence");
  }
  // New pitch mode remains allocation-free with prepared buffers and recalls state.
  {
   auto p=std::make_unique<VirtualCortexProcessor>();layout(*p,1,2);grid(*p,vc::BlockType::Empty);prepare(*p);set(*p,"scOn",1);set(*p,"scPitch",1);set(*p,"scMix",1);set(*p,"scRate",48000);set(*p,"scBits",24);for(auto id:{"scStep1","scStep2","scStep3","scStep4","scStep5","scStep6"})set(*p,id,1);
   juce::AudioBuffer<float>b(2,128);juce::MidiBuffer midi;int crossings=0;float previous=0;
   for(int block=0;block<750;++block){for(int i=0;i<128;++i)b.setSample(0,i,.2f*std::sin(float(6.283185307179586*220*(block*128+i)/48000.)));allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"Pitch sequencer allocated on audio thread");for(int i=0;i<128;++i){const float x=b.getSample(0,i);check(std::isfinite(x),"Pitch processor nonfinite");if(block>=375&&previous<=0&&x>0)++crossings;previous=x;}}
   check(std::abs(crossings-440)<12,"Native pitch processor did not shift octave");auto saved=state(*p);auto q=std::make_unique<VirtualCortexProcessor>();restore(*q,saved);check(q->parameters.getRawParameterValue("scPitch")->load()>.5f,"Pitch switch recall failed");
  }
  // Monophonic audio-to-MIDI is emitted at valid sample offsets, never a stuck note.
  {
   auto p=std::make_unique<VirtualCortexProcessor>();layout(*p,1,2);serialDry(*p);prepare(*p);set(*p,"syOn",1);set(*p,"syMidi",1);set(*p,"scOn",1);
   check(p->producesMidi(),"MIDI output capability absent");juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;midi.ensureSize(4096);int ons=0,offs=0;
   for(int block=0;block<200;++block){for(int i=0;i<128;++i)b.setSample(0,i,.2f*std::sin(float(6.283185307*220.*(block*128+i)/48000.)));
    allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"Tracking DSP allocated with reserved MIDI buffer");
    for(const auto metadata:midi){const auto msg=metadata.getMessage();check(metadata.samplePosition>=0&&metadata.samplePosition<128,"MIDI offset invalid");if(msg.isNoteOn()){check(msg.getNoteNumber()==57,"Wrong tracked MIDI note");++ons;}if(msg.isNoteOff())++offs;}
   }
   check(ons==1&&offs==0,"Tracking retriggered stable note");set(*p,"bypass",1);p->processBlock(b,midi);for(const auto m:midi)if(m.getMessage().isNoteOff())++offs;check(offs==1,"Bypass left MIDI note active");
   auto saved=state(*p);auto q=std::make_unique<VirtualCortexProcessor>();restore(*q,saved);check(q->parameters.getRawParameterValue("syMidi")->load()>.5f,"Tracking state lost");
  }
  // A 1-in/2-out guitar route must produce matching dry audio on both outputs.
  {
   auto p=std::make_unique<VirtualCortexProcessor>();layout(*p,1,2);set(*p,"bypass",1);prepare(*p);
   juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;b.clear();
   for(int i=0;i<128;++i)b.setSample(0,i,.25f*std::sin(i*.1f));
   b.setSample(0,5,std::numeric_limits<float>::quiet_NaN());b.setSample(0,6,std::numeric_limits<float>::infinity());
   p->processBlock(b,midi);
   for(int i=0;i<128;++i){check(std::isfinite(b.getSample(0,i))&&std::isfinite(b.getSample(1,i)),"Bypass passed non-finite input");check(b.getSample(0,i)==b.getSample(1,i),"Mono guitar was not copied to stereo outputs");}
  }
  // Output trim must work in Grid mode and remain smoothed after changes.
  {
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,vc::BlockType::Empty);prepare(*p);
   check(std::abs(settle(*p,.25f)-.25f)<1.e-5f,"Grid unity gain changed");
   set(*p,"outputTrim",0);check(std::abs(settle(*p,.25f,160))<1.e-6f,"Grid output trim did not mute");
   set(*p,"outputTrim",2);check(std::abs(settle(*p,.25f,160)-.5f)<1.e-5f,"Grid output trim gain is wrong");
   set(*p,"outputTrim",1);set(*p,"gridMode",0);serialDry(*p);prepare(*p);set(*p,"outputTrim",0);check(std::abs(settle(*p,.25f,160))<1.e-6f,"Serial trim mute regressed");
  }
  // Host EQ automation must not allocate C++ objects in the processing callback.
  {
   auto p=std::make_unique<VirtualCortexProcessor>();prepare(*p);settle(*p,.01f,2);
   juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;b.clear();
   for(int i=0;i<12;++i){set(*p,"eqLow",(float)(i-6));set(*p,"eqMid",(float)(6-i));set(*p,"eqHigh",(float)(i-3));allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"EQ automation allocated C++ objects in audio callback");}
  }
  // UTF-8 filenames, bypassed model recall, empty presets and missing assets.
  const auto model=folder.getChildFile(juce::String::fromUTF8("amplifier-\xc3\xa9.vcmlp"));saveModel(model);
  {
   auto parallel=std::make_unique<VirtualCortexProcessor>();grid(*parallel,vc::BlockType::Empty);
   for(std::size_t row=0;row<4;++row)parallel->setGridLaneEnabled(row,true);
   parallel->setGridBlock(3,0,{vc::BlockType::Amp,true});prepare(*parallel);
   check(parallel->loadGridNeuralModel(model,3,0),"Fourth parallel row model failed to load");
   check(std::abs(settle(*parallel,0)-.0625f)<1.e-5f,"Four enabled rows were not averaged");
   for(std::size_t row=0;row<3;++row)parallel->setGridLaneEnabled(row,false);
   check(std::abs(settle(*parallel,0)-.25f)<1.e-5f,"Fourth row could not process independently");
   parallel->setGridLaneEnabled(3,false);check(std::abs(settle(*parallel,.1f)-.1f)<1.e-5f,"All rows disabled did not return dry input");
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,vc::BlockType::Amp);prepare(*p);
   check(p->loadGridNeuralModel(model,0,0),"Unicode model path did not load");check(std::abs(settle(*p,0)-.25f)<1.e-5f,"Loaded model did not reach audio");
   p->setGridBlock(0,0,{vc::BlockType::Amp,false});const auto disabledState=state(*p);
   auto restored=std::make_unique<VirtualCortexProcessor>();prepare(*restored);restore(*restored,disabledState);check(restored->getGridNeuralModelName(0,0)==model.getFileName(),"Bypassed amp model was lost on recall");restored->setGridBlock(0,0,{vc::BlockType::Amp,true});check(std::abs(settle(*restored,0)-.25f)<1.e-5f,"Re-enabled recalled amp did not use its model");
   auto fresh=std::make_unique<VirtualCortexProcessor>();grid(*fresh,vc::BlockType::Amp);auto noModel=state(*fresh);restore(*p,noModel);check(p->getGridNeuralModelName(0,0)=="No neural model","Empty preset kept model name");check(std::abs(settle(*p,0))<1.e-6f,"Empty preset kept stale neural audio");
   p->setGridBlock(0,0,{vc::BlockType::Amp,true});check(p->loadGridNeuralModel(model,0,0),"Model reload failed");settle(*p,0);const auto withModel=state(*p);model.deleteFile();restore(*p,withModel);check(p->getGridNeuralModelName(0,0)=="No neural model","Missing model name was retained");check(std::abs(settle(*p,0))<1.e-6f,"Missing model kept stale audio");
  }
  const auto ir=folder.getChildFile(juce::String::fromUTF8("cabinet-\xc3\xa9.wav"));saveIR(ir);
  {
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,vc::BlockType::Cabinet);prepare(*p);
   check(p->loadGridCabinetIR(ir,0,0),"Unicode cabinet path did not load");check(std::abs(settle(*p,.2f)-.1f)<1.e-4f,"Cabinet fixture was not applied");
   auto fresh=std::make_unique<VirtualCortexProcessor>();grid(*fresh,vc::BlockType::Cabinet);restore(*p,state(*fresh));check(p->getGridCabinetIRName(0,0)=="No grid IR","Empty preset kept cabinet name");check(std::abs(settle(*p,.2f)-.2f)<1.e-4f,"Empty preset kept stale IR audio");
   check(p->loadGridCabinetIR(ir,0,0),"IR reload failed");settle(*p,.2f);const auto withIR=state(*p);ir.replaceWithText("invalid WAV");restore(*p,withIR);check(p->getGridCabinetIRName(0,0)=="No grid IR","Corrupt IR was reported loaded");check(std::abs(settle(*p,.2f)-.2f)<1.e-4f,"Corrupt IR kept stale audio");
   check(!p->loadCabinetIR(ir),"Serial cabinet accepted invalid WAV");
  }
  // The new blocks must survive JUCE state recall and stay allocation-free while automated.
  for(auto type:{vc::BlockType::Compressor,vc::BlockType::Overdrive,vc::BlockType::Distortion,vc::BlockType::Chorus,vc::BlockType::Flanger,vc::BlockType::Phaser,vc::BlockType::Wah,vc::BlockType::BitCrusher,vc::BlockType::Vibrato,vc::BlockType::RingModulator,vc::BlockType::Gain,vc::BlockType::LowHighCut,vc::BlockType::ToneEQ,vc::BlockType::RoomReverb}){
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,type);prepare(*p);vc::SlotParameters controls;controls.mix=1.f;controls.time=0.f;controls.depth=.3f;p->setGridSlotParameters(0,0,controls);settle(*p,.1f);
   auto recalled=std::make_unique<VirtualCortexProcessor>();prepare(*recalled);restore(*recalled,state(*p));check(recalled->getEditableGrid().get(0,0)->type==type,"New block type lost on state recall");check(std::abs(recalled->getGridSlotParameters(0,0).depth-.3f)<1.e-6f,"New block controls lost on state recall");
   juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;
   for(int step=0;step<8;++step){controls.drive=step/8.f;p->setGridSlotParameters(0,0,controls);for(int ch=0;ch<2;++ch)for(int i=0;i<128;++i)b.setSample(ch,i,.1f*std::sin((i+step*128)*.1f));allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"New effect automation allocated in callback");for(int ch=0;ch<2;++ch)for(int i=0;i<128;++i)check(std::isfinite(b.getSample(ch,i)),"New effect produced non-finite samples");}
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,vc::BlockType::Delay);prepare(*p);vc::SlotParameters controls;controls.repeatFx=true;controls.mix=.5f;p->setGridSlotParameters(0,0,controls);settle(*p,.1f);
   auto recalled=std::make_unique<VirtualCortexProcessor>();prepare(*recalled);restore(*recalled,state(*p));check(recalled->getGridSlotParameters(0,0).repeatFx,"Repeat FX was lost on recall");
   auto oldPreset=state(*recalled);auto xml=juce::AudioProcessor::getXmlFromBinary(oldPreset.getData(),(int)oldPreset.getSize());check(xml!=nullptr,"Preset XML missing");xml->removeAttribute("slot_0_0_repeatFx");juce::MemoryBlock legacy;juce::AudioProcessor::copyXmlToBinary(*xml,legacy);restore(*recalled,legacy);check(!recalled->getGridSlotParameters(0,0).repeatFx,"Legacy preset did not disable Repeat FX");
   juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;
   for(int step=0;step<10;++step){controls.time=step/10.f;controls.depth=1.f-step/10.f;p->setGridSlotParameters(0,0,controls);b.clear();allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"Repeat FX allocated in the audio callback");}
  }
  {
   struct TempoHead final:juce::AudioPlayHead {juce::Optional<PositionInfo> getPosition() const override {PositionInfo p;p.setBpm(100.);return p;}} playhead;
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,vc::BlockType::Empty);prepare(*p);p->setPlayHead(&playhead);set(*p,"stereoDelayOn",1);set(*p,"sdSync",1);set(*p,"sdBpm",120);set(*p,"sdBeatsL",.25f);set(*p,"sdBeatsR",.5f);set(*p,"sdMix",1);set(*p,"sdFeedback",0);set(*p,"sdFilterMix",0);settle(*p,0,120);
   juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;float peak=0;int peakIndex=-1;
   for(int block=0;block<125;++block){b.clear();if(block==0)b.setSample(0,0,.1f);p->processBlock(b,midi);for(int i=0;i<128;++i)if(std::abs(b.getSample(0,i))>peak){peak=std::abs(b.getSample(0,i));peakIndex=block*128+i;}}
   check(std::abs(peakIndex-7200)<=1&&std::abs(peak-.1f)<.0001f,"Host tempo did not control stereo delay timing");
   const auto saved=state(*p);auto restored=std::make_unique<VirtualCortexProcessor>();prepare(*restored);restore(*restored,saved);check(restored->parameters.getRawParameterValue("stereoDelayOn")->load()>.5f,"Stereo delay on-state lost on recall");check(std::abs(restored->parameters.getRawParameterValue("sdBeatsL")->load()-.25f)<.001,"Stereo tempo setting lost on recall");
   auto xml=juce::AudioProcessor::getXmlFromBinary(saved.getData(),(int)saved.getSize());auto tree=juce::ValueTree::fromXml(*xml);for(const auto* id:vc::stereoDelayIDs)tree.removeChild(tree.getChildWithProperty("id",id),nullptr);for(const auto* id:vc::stereoDelayFlagIDs)tree.removeChild(tree.getChildWithProperty("id",id),nullptr);auto legacyXml=tree.createXml();juce::MemoryBlock legacy;juce::AudioProcessor::copyXmlToBinary(*legacyXml,legacy);restore(*restored,legacy);
   check(restored->parameters.getRawParameterValue("stereoDelayOn")->load()<.5f,"Old preset retained enabled stereo delay");check(std::abs(restored->parameters.getRawParameterValue("sdBeatsL")->load()-1.f)<.001,"Old preset did not restore new-parameter defaults");
   set(*p,"sdSync",0);set(*p,"sdModDepth",2);set(*p,"sdDucking",.6f);
   for(int step=0;step<10;++step){set(*p,"sdTimeL",20.f+step*37);set(*p,"sdTape",(float)(step%2));b.clear();allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"Stereo delay automation allocated in callback");for(int ch=0;ch<2;++ch)for(int i=0;i<128;++i)check(std::isfinite(b.getSample(ch,i)),"Stereo delay produced non-finite audio");}
   for(int mode=0;mode<2;++mode){if(mode)grid(*p,vc::BlockType::Empty);else{set(*p,"gridMode",0);serialDry(*p);}set(*p,"outputTrim",1);settle(*p,.1f,100);set(*p,"outputTrim",0);check(std::abs(settle(*p,.1f,200))<1.e-6f,"Global trim did not mute stereo delay wet output");}
   p->setPlayHead(nullptr);
  }
  // Exercise actual JUCE processor buffers at the common Anubis rate/buffer range.
  for(double rate:{44100.,48000.,96000.,192000.})for(int size:{32,64,128,256,512}){
   auto p=std::make_unique<VirtualCortexProcessor>();prepare(*p,rate,size);juce::AudioBuffer<float> b(2,size);juce::MidiBuffer midi;
   for(int mode=0;mode<2;++mode){set(*p,"gridMode",(float)mode);for(int block=0;block<4;++block){for(int ch=0;ch<2;++ch)for(int i=0;i<size;++i)b.setSample(ch,i,.15f*std::sin((i+block*size)*.15f));b.setSample(0,0,std::numeric_limits<float>::quiet_NaN());p->processBlock(b,midi);for(int ch=0;ch<2;++ch)for(int i=0;i<size;++i)check(std::isfinite(b.getSample(ch,i))&&std::abs(b.getSample(ch,i))<=1.f,"Processor produced invalid output at rate/buffer combination");}}
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,vc::BlockType::Empty);prepare(*p);set(*p,"stereoReverbOn",1);set(*p,"srDecay",4);set(*p,"srPreGlide",0);set(*p,"srMix",.5f);set(*p,"srDetailRead",1);settle(*p,.1f,100);const auto saved=state(*p);auto restored=std::make_unique<VirtualCortexProcessor>();prepare(*restored);restore(*restored,saved);check(restored->parameters.getRawParameterValue("stereoReverbOn")->load()>.5f,"Reverb enable lost on recall");check(std::abs(restored->parameters.getRawParameterValue("srDecay")->load()-4)<.001f,"Reverb decay lost on recall");check(restored->parameters.getRawParameterValue("srPreGlide")->load()<.5f,"Clean pre-delay mode lost on recall");
   check(restored->parameters.getRawParameterValue("srDetailRead")->load()>.5f,"Reverb detail lost on recall");
   auto xml=juce::AudioProcessor::getXmlFromBinary(saved.getData(),(int)saved.getSize());auto tree=juce::ValueTree::fromXml(*xml);for(const auto* id:vc::stereoReverbIDs)tree.removeChild(tree.getChildWithProperty("id",id),nullptr);tree.removeChild(tree.getChildWithProperty("id","stereoReverbOn"),nullptr);tree.removeChild(tree.getChildWithProperty("id","srPreGlide"),nullptr);tree.removeChild(tree.getChildWithProperty("id","srDetailRead"),nullptr);auto oldXml=tree.createXml();juce::MemoryBlock legacy;juce::AudioProcessor::copyXmlToBinary(*oldXml,legacy);restore(*restored,legacy);check(restored->parameters.getRawParameterValue("stereoReverbOn")->load()<.5f,"Old preset retained enabled reverb");check(std::abs(restored->parameters.getRawParameterValue("srDecay")->load()-2.5f)<.001f,"Old preset reverb defaults wrong");check(restored->parameters.getRawParameterValue("srPreGlide")->load()>.5f,"Old preset did not preserve glide behavior");
   check(restored->parameters.getRawParameterValue("srDetailRead")->load()<.5f,"Old preset retained reverb detail");
   juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;for(int step=0;step<20;++step){set(*p,"srPreGlide",step%3?0:1);set(*p,"srDetailRead",step%2?0:1);set(*p,"srPreDelay",step%2?0:500);set(*p,"srSize",step%2?.5f:2);set(*p,"srDecay",.2f+step);b.clear();allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"Reverb automation allocated in callback");for(int ch=0;ch<2;++ch)for(int i=0;i<128;++i)check(std::isfinite(b.getSample(ch,i)),"Reverb non-finite output");}
   for(int mode=0;mode<2;++mode){if(mode)grid(*p,vc::BlockType::Empty);else{set(*p,"gridMode",0);serialDry(*p);}set(*p,"outputTrim",1);settle(*p,.1f,100);set(*p,"outputTrim",0);check(std::abs(settle(*p,.1f,200))<1.e-6f,"Output trim did not mute reverb");}
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,vc::BlockType::Empty);prepare(*p);
   set(*p,"stereoDelayOn",1);set(*p,"sdDiffusion",.8f);set(*p,"sdFeedback",.8f);
   const auto saved=state(*p);auto restored=std::make_unique<VirtualCortexProcessor>();prepare(*restored);restore(*restored,saved);
   check(std::abs(restored->parameters.getRawParameterValue("sdDiffusion")->load()-.8f)<.001f,"Diffusion lost on recall");
   auto xml=juce::AudioProcessor::getXmlFromBinary(saved.getData(),(int)saved.getSize());auto tree=juce::ValueTree::fromXml(*xml);
   tree.removeChild(tree.getChildWithProperty("id","sdDiffusion"),nullptr);auto oldXml=tree.createXml();juce::MemoryBlock oldState;juce::AudioProcessor::copyXmlToBinary(*oldXml,oldState);restore(*restored,oldState);
   check(restored->parameters.getRawParameterValue("sdDiffusion")->load()==0.f,"Legacy preset retained diffusion");
   juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;
   for(int step=0;step<100;++step){set(*p,"sdDiffusion",step%2?0:1);b.clear();b.setSample(0,0,.1f);allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;
    check(allocationProbe::count==0,"Diffusion automation allocated in callback");for(int i=0;i<128;++i)check(std::isfinite(b.getSample(0,i)),"Non-finite diffusion output");}
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,vc::BlockType::Empty);prepare(*p);set(*p,"mhOn",1);set(*p,"mhMix",.7f);set(*p,"mh4Time",789);
   auto saved=state(*p);auto restored=std::make_unique<VirtualCortexProcessor>();prepare(*restored);restore(*restored,saved);check(std::abs(restored->parameters.getRawParameterValue("mh4Time")->load()-789)<.01f,"Echo state lost");
   juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;
   for(int step=0;step<100;++step){set(*p,"mh1Time",step%2?1:4000);set(*p,"mh1Pan",step%2?-1:1);set(*p,"mhOn",step%3?1:0);b.clear();b.setSample(0,0,.1f);allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"Echo allocated in callback");for(int i=0;i<128;++i)check(std::isfinite(b.getSample(0,i)),"Echo non-finite output");}
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,vc::BlockType::Empty);prepare(*p);set(*p,"llOn",1);set(*p,"llLevel",1);p->loopCommand(vc::LayerLoom::Record);
   juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;
   for(int block=0;block<40;++block){for(int i=0;i<128;++i){b.setSample(0,i,.1f);b.setSample(1,i,-.1f);}allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"Loop recording allocated");}
   p->loopCommand(vc::LayerLoom::Record);b.clear();p->processBlock(b,midi);check((p->loopStatus()&255)==1,"Processor loop recording failed");
   double energy=0;for(int block=0;block<20;++block){b.clear();p->processBlock(b,midi);for(int i=0;i<128;++i)energy+=std::abs(b.getSample(0,i));}check(energy>100,"Recorded loop is inaudible");
   p->loopCommand(vc::LayerLoom::Undo);b.clear();p->processBlock(b,midi);check((p->loopStatus()&255)==0,"Processor loop undo failed");p->loopCommand(vc::LayerLoom::Redo);b.clear();p->processBlock(b,midi);check((p->loopStatus()&255)==1,"Processor loop redo failed");
   set(*p,"ieOn",1);set(*p,"ieA",12);set(*p,"llRate",.5f);auto saved=state(*p);auto q=std::make_unique<VirtualCortexProcessor>();prepare(*q);restore(*q,saved);check(q->parameters.getRawParameterValue("ieA")->load()==12,"Interval recall failed");check(q->loopStatus()==0,"Session-only audio incorrectly reported restored");
   p->loopCommand(vc::LayerLoom::Clear);for(int block=0;block<50;++block){set(*p,"ieA",block%2?-12:12);set(*p,"ieTime",block%2?1:4000);b.clear();allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"Creative automation allocated");for(int i=0;i<128;++i)check(std::isfinite(b.getSample(0,i)),"Creative non-finite audio");}
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();prepare(*p);grid(*p,vc::BlockType::Delay);
   check(!p->recallScene(0)&&!p->storeScene(-1)&&!p->hasScene(8),"Invalid or empty scene accepted");
   for(int i=0;i<8;++i){
    set(*p,"ieA",(float)i);set(*p,"scPitch",i%2);p->setGridLaneEnabled(1,i%2!=0);
    auto slot=p->getGridSlotParameters(0,0);slot.mix=.1f*(i+1);p->setGridSlotParameters(0,0,slot);
    auto block=*p->getEditableGrid().get(0,0);block.enabled=i%2!=0;p->setGridBlock(0,0,block);
    check(p->storeScene(i),"Scene store failed");
   }
   const auto saved=state(*p);auto q=std::make_unique<VirtualCortexProcessor>();prepare(*q);restore(*q,saved);
   check(q->selectedScene()==7,"Selected scene not persisted");
   juce::AudioBuffer<float> audio(2,128);juce::MidiBuffer midi;
   for(int i=0;i<8;++i){
    check(q->hasScene(i)&&q->recallScene(i),"Scene lost on state restore");
    check(q->parameters.getRawParameterValue("ieA")->load()==(float)i,"Scene parameter recall failed");
    check((q->parameters.getRawParameterValue("scPitch")->load()>.5f)==(i%2!=0),"Scene boolean recall failed");
    check(q->isGridLaneEnabled(1)==(i%2!=0),"Scene lane recall failed");
    check(q->getEditableGrid().get(0,0)->enabled==(i%2!=0),"Scene bypass recall failed");
    check(std::abs(q->getGridSlotParameters(0,0).mix-.1f*(i+1))<1.e-6f,"Scene slot recall failed");
    audio.clear();allocationProbe::count=0;allocationProbe::enabled=true;q->processBlock(audio,midi);allocationProbe::enabled=false;
    check(allocationProbe::count==0,"Post-scene audio callback allocated");
    for(int ch=0;ch<2;++ch)for(int j=0;j<128;++j)check(std::isfinite(audio.getSample(ch,j)),"Scene produced invalid audio");
   }
   auto replacement=*q->getEditableGrid().get(0,0);replacement.type=vc::BlockType::Amp;q->setGridBlock(0,0,replacement);
   auto slot=q->getGridSlotParameters(0,0);slot.mix=.37f;q->setGridSlotParameters(0,0,slot);q->recallScene(0);
   check(q->getEditableGrid().get(0,0)->type==vc::BlockType::Amp&&std::abs(q->getGridSlotParameters(0,0).mix-.37f)<1.e-6f,"Scene changed replacement device");
   auto xml=juce::AudioProcessor::getXmlFromBinary(saved.getData(),(int)saved.getSize());auto tree=juce::ValueTree::fromXml(*xml);
   tree.removeChild(tree.getChildWithName("ScenesV1"),nullptr);auto legacyXml=tree.createXml();juce::MemoryBlock legacy;
   juce::AudioProcessor::copyXmlToBinary(*legacyXml,legacy);restore(*q,legacy);
   check(q->selectedScene()==-1&&!q->hasScene(0)&&!q->hasScene(7),"Old preset retained unrelated scenes");
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();prepare(*p);grid(*p,vc::BlockType::Empty);
   p->setRoutingMode(2);auto saved=state(*p);auto q=std::make_unique<VirtualCortexProcessor>();prepare(*q);restore(*q,saved);check(q->getRoutingMode()==2,"Routing mode not saved");
   set(*q,"stereoDelayOn",1);set(*q,"sdPingPong",1);set(*q,"syOn",1);
   juce::AudioBuffer<float> audio(2,128);juce::MidiBuffer midi;
   for(int block=0;block<20;++block){audio.clear();for(int i=0;i<128;++i)audio.setSample(0,i,.1f);q->processBlock(audio,midi);for(int i=0;i<128;++i)check(audio.getSample(1,i)==0.f,"Dual routing crossed channels");}
   auto xml=juce::AudioProcessor::getXmlFromBinary(saved.getData(),(int)saved.getSize());auto tree=juce::ValueTree::fromXml(*xml);tree.removeProperty("routingMode",nullptr);auto old=tree.createXml();juce::MemoryBlock legacy;juce::AudioProcessor::copyXmlToBinary(*old,legacy);restore(*q,legacy);check(q->getRoutingMode()==0,"Legacy preset not parallel");
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();prepare(*p);grid(*p,vc::BlockType::Delay);
   auto a=p->getGridSlotParameters(0,0);a.mix=.73f;p->setGridSlotParameters(0,0,a);
   p->setGridBlock(3,7,{vc::BlockType::Empty,true});p->storeScene(0);
   check(p->swapGridSlots(0,0,3,7),"Move rejected");
   check(p->getEditableGrid().get(3,7)->type==vc::BlockType::Delay,"Moved type lost");
   check(p->getEditableGrid().get(0,0)->type==vc::BlockType::Empty,"Source not emptied");
   check(std::abs(p->getGridSlotParameters(3,7).mix-.73f)<1.e-6f,"Moved controls lost");
   p->recallScene(0);check(std::abs(p->getGridSlotParameters(3,7).mix-.73f)<1.e-6f,"Scene failed to follow device");
   check(!p->swapGridSlots(-1,0,0,0),"Invalid move accepted");
   auto saved=state(*p);auto q=std::make_unique<VirtualCortexProcessor>();prepare(*q);restore(*q,saved);
   check(q->getEditableGrid().get(3,7)->type==vc::BlockType::Delay,"Moved device not saved");
  }
  {
   for(int type=vc::firstAdvanced;type<=vc::lastAdvanced;++type){
    auto p=std::make_unique<VirtualCortexProcessor>();prepare(*p);grid(*p,(vc::BlockType)type);
    p->setGridBlock(0,1,{(vc::BlockType)type,true});const auto untouched=p->getAdvancedValues(0,1);
    const auto& def=vc::advancedDefinitions[type-30];
    for(int i=0;i<def.count;++i){
     if(type<=static_cast<int>(vc::BlockType::GridOttocrush)){
      auto* global=p->parameters.getParameter(def.controls[i].id);check(global!=nullptr,"Advanced control metadata missing");
      check(std::abs(global->convertFrom0to1(global->getDefaultValue())-def.controls[i].initial)<.01f,"Advanced default differs from existing effect");
     }
     const float v=def.controls[i].toggle?1.f:def.controls[i].low+.37f*(def.controls[i].high-def.controls[i].low);
     check(p->setAdvancedValue(0,0,i,v),"Full advanced parameter write rejected");
    }
    check(p->getAdvancedValues(0,1)==untouched,"Advanced instances share controls");
    const auto values=p->getAdvancedValues(0,0);p->storeScene(0);
    check(p->swapGridSlots(0,0,2,7),"Advanced move rejected");
    check(p->getAdvancedValues(2,7)==values,"Advanced move lost controls");
    p->setAdvancedValue(2,7,0,def.controls[0].initial);p->recallScene(0);
    check(p->getAdvancedValues(2,7)==values,"Advanced scene did not follow move");
    auto saved=state(*p);auto q=std::make_unique<VirtualCortexProcessor>();prepare(*q);restore(*q,saved);
    check(q->getEditableGrid().get(2,7)->type==static_cast<vc::BlockType>(type),"Advanced preset lost device type");
    for(int i=0;i<def.count;++i)check(std::abs(q->getAdvancedValues(2,7)[i]-values[i])<.01f,"Advanced preset lost full settings");
    q->setGridLaneEnabled(2,true); // Exercise all parameters and callbacks, including MIDI with preallocated output.
    juce::AudioBuffer<float> b(2,128);juce::MidiBuffer midi;midi.ensureSize(16384);
    for(int block=0;block<10;++block){b.clear();b.setSample(0,0,.1f);allocationProbe::count=0;allocationProbe::enabled=true;q->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"Advanced callback allocated");for(int ch=0;ch<2;++ch)for(int i=0;i<128;++i)check(std::isfinite(b.getSample(ch,i)),"Advanced callback nonfinite");}
   }
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();prepare(*p);grid(*p,vc::BlockType::GridLayerLoom);p->gridLoopCommand(0,0,vc::LayerLoom::Record);settle(*p,.1f,20);
   p->gridLoopCommand(0,0,vc::LayerLoom::Record);settle(*p,0,1);check((p->gridLoopStatus(0,0)&255)==1,"Grid loop recording failed");
   p->swapGridSlots(0,0,0,7);settle(*p,0,1);check((p->gridLoopStatus(0,7)&255)==1,"Grid loop audio lost on move");
   p->gridLoopCommand(0,7,vc::LayerLoom::Undo);settle(*p,0,1);check((p->gridLoopStatus(0,7)&255)==0,"Grid loop undo failed");
   p->gridLoopCommand(0,7,vc::LayerLoom::Redo);settle(*p,0,1);check((p->gridLoopStatus(0,7)&255)==1,"Grid loop redo failed");
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();prepare(*p);grid(*p,vc::BlockType::GridStereoDelay);
   auto legacy=state(*p);auto xml=juce::AudioProcessor::getXmlFromBinary(legacy.getData(),(int)legacy.getSize());auto tree=juce::ValueTree::fromXml(*xml);
   tree.removeProperty("slot_0_0_advanced_advancedVersion",nullptr);tree.setProperty("slot_0_0_time",.25f,nullptr);tree.setProperty("slot_0_0_depth",.7f,nullptr);
   auto old=tree.createXml();juce::AudioProcessor::copyXmlToBinary(*old,legacy);restore(*p,legacy);auto v=p->getAdvancedValues(0,0);
   check(std::abs(v[0]-1000.75f)<.01f&&std::abs(v[3]-.7f)<.001f&&v[17]==0,"6.22 grid delay migration changed sound");
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();prepare(*p);grid(*p,vc::BlockType::GridPrismSynth);p->setAdvancedValue(0,0,10,1);
   juce::AudioBuffer<float>b(2,128);juce::MidiBuffer midi;midi.ensureSize(8192);int ons=0,offs=0;
   for(int block=0;block<160;++block){for(int i=0;i<128;++i){b.setSample(0,i,.2f*std::sin(float(6.283185307*220*(block*128+i)/48000.)));b.setSample(1,i,0);}p->processBlock(b,midi);
    for(const auto m:midi){auto msg=m.getMessage();if(msg.isNoteOn()){check(msg.getChannel()==2&&msg.getNoteNumber()==57,"Grid synth wrong MIDI channel/note");++ons;}}
   }
   p->setGridBlock(0,0,{vc::BlockType::GridPrismSynth,false});b.clear();p->processBlock(b,midi);for(const auto m:midi)if(m.getMessage().isNoteOff())++offs;
   check(ons>0&&offs>0,"Grid synth missing MIDI or bypass note-off");
  }
  {
   auto p=std::make_unique<VirtualCortexProcessor>();grid(*p,vc::BlockType::Empty);
   for(int r=0;r<4;++r)p->setGridLaneEnabled(r,true);
   vc::RowRouting config;config.rows[0].gainDb=-6;config.rows[0].output=config.rows[1].output=config.rows[2].output=false;
   config.rows[1].sources=config.rows[2].sources=2;config.rows[3].sources=12;config.rows[1].entryColumn=4;config.rows[1].sourceTaps[0]=3;
   check(p->setRowRouting(config),"Custom routing rejected");p->setRoutingMode(3);prepare(*p);
   check(std::abs(settle(*p,.2f)-.2f*std::pow(10.f,-6.f/20.f))<1e-5f,"Native split merge level wrong");
   juce::AudioBuffer<float> b(2,128);b.clear();juce::MidiBuffer midi;midi.ensureSize(8192);
   allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;check(allocationProbe::count==0,"Custom routing callback allocated");
   const auto saved=state(*p);auto q=std::make_unique<VirtualCortexProcessor>();restore(*q,saved);prepare(*q);
   check(q->getRoutingMode()==3&&q->getRowRouting().rows[3].sources==12&&q->getRowRouting().rows[0].gainDb==-6,"Custom routing preset lost");
   check(q->getRowRouting().rows[1].entryColumn==4&&q->getRowRouting().rows[1].sourceTaps[0]==3,"Column routing preset lost");
   check(std::abs(settle(*q,.2f)-.2f*std::pow(10.f,-6.f/20.f))<1e-5f,"Restored custom mix differs");
   q->swapGridSlots(0,0,3,7);check(q->getRowRouting().rows[3].sources==12,"Moving blocks changed row connections");
   auto noOutput=config;for(auto& row:noOutput.rows)row.output=false;q->setRowRouting(noOutput);check(settle(*q,.2f,2)==0,"Disconnected output must mute");
   auto xml=juce::AudioProcessor::getXmlFromBinary(saved.getData(),(int)saved.getSize());auto tree=juce::ValueTree::fromXml(*xml);
   for(int r=0;r<4;++r)for(const char* key:{"sources","channel","gain","balance","invert","output","entry","tap_0","tap_1","tap_2","tap_3"})tree.removeProperty("route_"+juce::String(r)+"_"+key,nullptr);
   tree.removeProperty("rowRoutingAverage",nullptr);tree.setProperty("routingMode",0,nullptr);auto old=tree.createXml();juce::MemoryBlock oldState;juce::AudioProcessor::copyXmlToBinary(*old,oldState);restore(*q,oldState);
   check(q->getRoutingMode()==0&&q->getRowRouting().rows[0].gainDb==0&&q->getRowRouting().rows[3].sources==1,"Legacy preset inherits stale custom settings");
   check(q->getRowRouting().rows[1].entryColumn==0&&q->getRowRouting().rows[1].sourceTaps[0]==8,"Legacy column defaults wrong");
  }
  // Verify the live processor path, including stateful effects after the grid.
  {
   constexpr int blockSize=128, switchBlock=192, inputEnd=224, endBlock=416;
   auto immediate=std::make_unique<VirtualCortexProcessor>();
   auto smooth=std::make_unique<VirtualCortexProcessor>();
   for(auto* processor:{immediate.get(),smooth.get()}){
    layout(*processor,2,2);
    grid(*processor,vc::BlockType::Empty);
    vc::RowRouting routes;
    routes.rows[0].gainDb=-12.f;
    routes.smoothRoutingModes=processor==smooth.get();
    check(processor->setRowRouting(routes),"Output transition setup failed");
    processor->setRoutingMode(0);
    set(*processor,"outputTrim",1.f);
    set(*processor,"stereoDelayOn",1.f);
    set(*processor,"sdSync",0.f);
    set(*processor,"sdTimeL",42.f);
    set(*processor,"sdTimeR",67.f);
    set(*processor,"sdMix",.3f);
    set(*processor,"sdFeedback",.5f);
    set(*processor,"stereoReverbOn",1.f);
    set(*processor,"srMix",.3f);
    set(*processor,"srDecay",1.5f);
    prepare(*processor,48000,blockSize);
   }
   juce::AudioBuffer<float> raw(2,blockSize), corrected(2,blockSize);
   juce::MidiBuffer rawMidi,correctedMidi;
   rawMidi.ensureSize(8192);
   correctedMidi.ensureSize(8192);
   std::array<float,2> prevRaw{},prevCorrected{};
   double rawStep=0,correctedStep=0,rawTail=0,correctedTail=0;
   for(int block=0;block<endBlock;++block){
    if(block==switchBlock){
     immediate->setRoutingMode(3);
     smooth->setRoutingMode(3);
    }
    for(int i=0;i<blockSize;++i){
     const int n=(block-switchBlock)*blockSize+i;
     const float input=block<inputEnd ? .2f*std::cos(n*.03125f) : 0.f;
     raw.setSample(0,i,input);raw.setSample(1,i,-.7f*input);
     corrected.setSample(0,i,input);corrected.setSample(1,i,-.7f*input);
    }
    rawMidi.clear();correctedMidi.clear();
    immediate->processBlock(raw,rawMidi);
    smooth->processBlock(corrected,correctedMidi);
    for(int ch=0;ch<2;++ch)for(int i=0;i<blockSize;++i){
     const float a=raw.getSample(ch,i), b=corrected.getSample(ch,i);
     check(std::isfinite(a)&&std::isfinite(b),"Nonfinite processor transition");
     if(block<switchBlock) check(a==b,"Opt-in affected audio before mode switch");
     if(block==switchBlock&&i==0){
      rawStep=std::max(rawStep,static_cast<double>(std::abs(a-prevRaw[ch])));
      correctedStep=std::max(correctedStep,static_cast<double>(std::abs(b-prevCorrected[ch])));
     }
     if(block>=inputEnd){rawTail+=a*a;correctedTail+=b*b;}
     prevRaw[ch]=a;
     prevCorrected[ch]=b;
    }
   }
   std::cout<<"POST_CHAIN_MODE rate=48000 immediate_step="<<rawStep<<" smooth_step="<<correctedStep
            <<" immediate_tail_energy="<<rawTail<<" smooth_tail_energy="<<correctedTail<<"\n";
   check(rawStep>.01&&correctedStep<rawStep*.25,"Mode switch discontinuity reached final output");
   check(rawTail>1.e-6&&correctedTail>1.e-6,"Post-chain tail lost after switching");
  }
#if VC_HAS_NAM
  {
   const auto file=folder.getChildFile("live-amp.nam");check(file.replaceWithText(R"({"version":"0.5.4","architecture":"Linear","config":{"receptive_field":2,"bias":false},"weights":[0.5,0.25],"sample_rate":48000,"metadata":{}})"),"NAM fixture failed");
   auto p=std::make_unique<VirtualCortexProcessor>();set(*p,"outputTrim",1);prepare(*p);grid(*p,vc::BlockType::Amp);
   check(p->loadGridNeuralModel(file,0,0)&&p->isGridNAM(0,0),"Native NAM load failed");
   juce::AudioBuffer<float>b(2,1);juce::MidiBuffer midi;b.clear();b.setSample(0,0,.2f);
   allocationProbe::count=0;allocationProbe::enabled=true;p->processBlock(b,midi);allocationProbe::enabled=false;
   check(allocationProbe::count==0,"Native NAM callback allocated");check(std::abs(b.getSample(0,0)-.1f)<2.e-6f&&b.getSample(1,0)==0,"Native NAM oracle/latency/channel isolation failed");
   p->swapGridSlots(0,0,0,7);b.clear();p->processBlock(b,midi);check(std::abs(b.getSample(0,0)-.05f)<2.e-6f&&p->isGridNAM(0,7),"NAM move lost state/path");
   auto settings=p->getGridSlotParameters(0,7);settings.drive=.625f;settings.mix=.375f;p->setGridSlotParameters(0,7,settings);
   const auto saved=state(*p);auto q=std::make_unique<VirtualCortexProcessor>();prepare(*q);restore(*q,saved);
   check(q->isGridNAM(0,7)&&q->getGridSlotParameters(0,7).drive==.625f&&q->getGridSlotParameters(0,7).mix==.375f,"NAM preset lost model/trims");
   q->setGridBlock(0,7,{vc::BlockType::Empty,true});const auto dormant=state(*q);restore(*q,dormant);q->setGridBlock(0,7,{vc::BlockType::Amp,true});check(q->getGridNeuralModelName(0,7).contains("[NAM]"),"Dormant NAM lost on preset recall");
   prepare(*q,44100);check(q->getGridNeuralModelName(0,7).contains("rate mismatch"),"NAM rate mismatch invisible");check(settle(*q,.1f,4)==0,"Wrong-rate NAM was audible");
   prepare(*q,48000);check(q->getGridNeuralModelName(0,7).contains("[NAM]"),"NAM rate recovery failed");
   const auto broken=folder.getChildFile("broken.nam");broken.replaceWithText("{}");check(!q->loadGridNeuralModel(broken,0,7)&&q->getGridNeuralModelName(0,7).startsWith("live-amp.nam"),"Invalid model replaced good NAM");
   check(q->clearGridNeuralModel(0,7)&&!q->isGridNAM(0,7),"NAM unload failed");
   file.deleteFile();restore(*q,saved);check(q->getGridNeuralModelName(0,7).contains("unavailable NAM")&&settle(*q,.1f,4)==0,"Missing NAM silently became basic amp");
  }
  {
   const auto file=folder.getChildFile("96k.nam");file.replaceWithText(R"({"version":"0.5.4","architecture":"Linear","config":{"receptive_field":1,"bias":false},"weights":[0.5],"sample_rate":96000,"metadata":{}})");
   auto p=std::make_unique<VirtualCortexProcessor>();prepare(*p,96000);grid(*p,vc::BlockType::Amp);check(p->loadGridNeuralModel(file,0,0),"96k load failed");const auto saved=state(*p);
   auto q=std::make_unique<VirtualCortexProcessor>();restore(*q,saved);prepare(*q,96000);
   check(q->getGridNeuralModelName(0,0).contains("[NAM]"),"State-before-prepare NAM recall failed");check(std::abs(settle(*q,.2f,10)-.1f)<.001f,"96k restored NAM output wrong");
  }
#endif
  std::cout<<"PASS: mono/stereo, trim, callback allocations, UTF-8 assets, preset clearing, and rate/buffer matrix\n";return 0;
 }catch(const std::exception& e){allocationProbe::enabled=false;std::cerr<<e.what()<<'\n';return 1;}
}
