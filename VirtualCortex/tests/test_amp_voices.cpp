#include "DSP/PortableAudioEngine.h"
#include "ShredLeadRig.h"
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using Frame=std::array<float,2>;
using vc::AdvancedValues;
using vc::BlockType;

void check(bool value,const char* why) {
 if(!value)throw std::runtime_error(why);
}

struct Harmonic {
 void measure(double angle,float output) noexcept {
  sine+=std::sin(angle)*output;
  cosine+=std::cos(angle)*output;
 }
 double energy() const noexcept {return sine*sine+cosine*cosine;}
 double sine=0.,cosine=0.;
};

struct Response {double fundamental,distortion;};

Response measure(double rate,BlockType block,const AdvancedValues& settings,double hz,float peak) {
 const auto kind=static_cast<int>(block);
 vc::AdvancedGridEffect effect(kind);
 effect.prepare(rate);
 effect.configure(settings);
 std::array<Harmonic,5> harmonics{};
 const int start=static_cast<int>(rate*.45);
 const int finish=start+static_cast<int>(rate*.4);
 for(int i=0;i<finish;++i){
  const double angle=2.*vc::timefx::pi*hz*i/rate;
  const auto audio=effect.process(peak*static_cast<float>(std::sin(angle)),0.f);
  check(std::isfinite(audio[0])&&audio[1]==0.f,"Amp produced invalid output or stereo leakage");
  if(i>=start){
   for(std::size_t h=0;h<harmonics.size();++h)
    harmonics[h].measure((h+1)*angle,audio[0]);
  }
 }
 double harmonicsEnergy=0.;
 for(std::size_t h=1;h<harmonics.size();++h)harmonicsEnergy+=harmonics[h].energy();
 const double fundamental=harmonics[0].energy();
 check(fundamental>0.,"Amp test fundamental is silent");
 return {2.*std::sqrt(fundamental)/(finish-start),std::sqrt(harmonicsEnergy/fundamental)};
}

void checkVoices(double rate) {
 constexpr auto cleanKind=BlockType::AmpAmericanClean,highKind=BlockType::AmpTightHighGain;
 auto clean=vc::advancedDefaults(static_cast<int>(cleanKind));
 auto high=vc::advancedDefaults(static_cast<int>(highKind));
 const auto cleanTone=measure(rate,cleanKind,clean,500.,.035f);
 const auto highTone=measure(rate,highKind,high,500.,.035f);
 clean[0]=26.f;
 const auto pushed=measure(rate,cleanKind,clean,500.,.12f);
 check(cleanTone.fundamental>.015&&cleanTone.distortion<.015,"Clean voice clips lightly played notes");
 check(pushed.distortion>.10,"Gain does not bring American Clean into breakup");
 check(highTone.distortion>.10&&highTone.distortion>cleanTone.distortion*12.,"High gain voice is not distinct");

 clean[0]=4.f;
 const auto plain=measure(rate,cleanKind,clean,2750.,.025f);
 clean[7]=1.f;
 const auto bright=measure(rate,cleanKind,clean,2750.,.025f);
 check(bright.fundamental>plain.fundamental*1.15,"American Clean Bright does not raise upper harmonics");
 clean[7]=0.f;
 const auto normalBass=measure(rate,cleanKind,clean,125.,.025f);
 clean[1]=8.f;
 const auto boostedBass=measure(rate,cleanKind,clean,125.,.025f);
 check(boostedBass.fundamental>normalBass.fundamental*1.50,"Amp bass control did not change the response");

 high[0]=12.f;
 high[7]=0.f;
 const auto looseB=measure(rate,highKind,high,62.5,.032f);
 const auto looseHigh=measure(rate,highKind,high,1000.,.032f);
 high[7]=1.f;
 const auto tightB=measure(rate,highKind,high,62.5,.032f);
 const auto tightHigh=measure(rate,highKind,high,1000.,.032f);
 check(tightB.fundamental<looseB.fundamental*.55,"Tight did not cut low-B region before gain");
 check(tightHigh.fundamental>looseHigh.fundamental*.9,"Tight reduced high notes with the low end");

 high[5]=0.f;
 const auto stiff=measure(rate,highKind,high,500.,.30f);
 high[5]=1.f;
 const auto sagged=measure(rate,highKind,high,500.,.30f);
 check(sagged.fundamental<stiff.fundamental*.8,"Sag did not reduce power stage level under sustained load");
 std::cout<<rate<<" Hz: clean/driven/high THD "<<100.*cleanTone.distortion<<"% / "
          <<100.*pushed.distortion<<"% / "<<100.*highTone.distortion<<"%, Bright "
          <<20.*std::log10(bright.fundamental/plain.fundamental)<<" dB, Tight at 62.5 Hz "
          <<20.*std::log10(tightB.fundamental/looseB.fundamental)<<" dB, Sag "
          <<20.*std::log10(sagged.fundamental/stiff.fundamental)<<" dB\n";
}

void checkEngine(double rate,BlockType block) {
 const auto type=static_cast<int>(block);
 auto settings=vc::advancedDefaults(type);
 vc::SignalGrid grid;
 check(grid.set(0,0,{block,true}),"Amp voice is not registered as a grid device");
 vc::PortableAudioEngine engine;
 check(engine.configure(grid,{true,false,false,false}),"Amp grid configuration failed");
 engine.prepare(rate,64);
 engine.prepareAdvancedSlot(0,0,type);
 engine.configureAdvancedSlot(0,0,settings,0.f);
 vc::AdvancedGridEffect reference(type);
 reference.prepare(rate);
 reference.configure(settings);
 double energy=0.;
 for(int i=0;i<12000;++i){
  if(i==6000){
   settings[0]=block==BlockType::AmpAmericanClean?22.f:38.f;
   settings[2]=-9.f;
   settings[5]=.8f;
   settings[7]=1.f;
   engine.configureAdvancedSlot(0,0,settings,0.f);
   reference.configure(settings);
  }
  const float source=.14f*std::sin(i*.071f)+.06f*std::cos(i*.103f);
  const auto expected=reference.process(source,source,false);
  float actual=source;
  check(engine.process(&actual,1,1),"Amp voice failed in the mono grid");
  check(actual==std::clamp(expected[0],-1.f,1.f),"Amp voice is not bound to the grid controls");
  energy+=actual*actual;
 }
 check(energy>1.,"Amp engine remained silent");
 engine.prepare(rate,64);
 for(int i=0;i<80;++i){
  Frame silent{};
  check(engine.process(silent.data(),1,2)&&silent==Frame{},"Restart retained old amp state or DC offset");
 }
 Frame bad{std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()};
 check(engine.process(bad.data(),1,2)&&bad==Frame{},"Invalid amp input propagated noise");
}

struct LeadRender {
 double direct=0., tail=0., activeSide=0., tailSide=0.;
 float peak=0.f;
};

LeadRender renderLead(double rate,bool delay,bool plate,bool duck) {
 vc::ShredLeadRig rig;
 rig.grid.set(0,3,{rig.blocks[3],delay});
 rig.grid.set(0,4,{rig.blocks[4],plate});
 if(!duck)rig.advanced[3][9]=0.f;
 vc::PortableAudioEngine engine;
 check(engine.configure(rig.grid,rig.lanes),"Shred Lead routing rejected");
 engine.prepare(rate,128);
 for(std::size_t col=0;col<rig.blocks.size();++col){
  check(engine.setSlotParameters(0,col,rig.slots[col]),"Shred Lead slot values rejected");
  const int type=static_cast<int>(rig.blocks[col]);
  if(vc::isAdvanced(type)){
   check(vc::validAdvanced(type,rig.advanced[col]),"Shred Lead control values rejected");
   engine.prepareAdvancedSlot(0,col,type);
   engine.configureAdvancedSlot(0,col,rig.advanced[col],0.f);
  }
 }

 // Identical pickup feeds isolate stereo differences generated by the effects.
 const std::array<double,10> notes{123.47,185.,246.94,293.66,369.99,440.,493.88,587.33,739.99,880.};
 const int noteLength=static_cast<int>(rate*.1);
 const int inputLength=noteLength*static_cast<int>(notes.size());
 LeadRender result;
 for(int i=0;i<static_cast<int>(rate*1.8);++i){
  float input=0.f;
  if(i<inputLength){
   const int note=i/noteLength;
   const double age=(i%noteLength)/rate;
   const double angle=2.*vc::timefx::pi*notes[note]*age;
   const double envelope=std::min(1.,age/.0015)*std::min(1.,(.1-age)/.006)*std::exp(-age*(note<2?27.:7.));
   input=static_cast<float>(.19*envelope*(std::sin(angle)+.4*std::sin(2.*angle)+.2*std::sin(3.*angle)));
  }
  Frame frame{input,input};
  check(engine.process(frame.data(),1,2,rig.mode),"Shred Lead failed to render");
  check(std::isfinite(frame[0])&&std::isfinite(frame[1]),"Shred Lead produced non-finite samples");
  result.peak=std::max({result.peak,std::abs(frame[0]),std::abs(frame[1])});
  if(i<rate*.23)result.direct+=frame[0]*frame[0];
  const double side=frame[0]-frame[1];
  if(i>rate*.5&&i<rate*.95)result.activeSide+=side*side;
  if(i>rate*1.07){
   result.tail+=frame[0]*frame[0]+frame[1]*frame[1];
   result.tailSide+=side*side;
  }
 }
 return result;
}

void checkShredLead(double rate) {
 const auto full=renderLead(rate,true,true,true);
 const auto dry=renderLead(rate,false,false,false);
 const auto ducked=renderLead(rate,true,false,true);
 const auto unducked=renderLead(rate,true,false,false);
 check(full.peak>.05f&&full.peak<.95f,"Shred Lead fixture was too quiet or clipped");
 check(full.direct>dry.direct*.45,"Shred Lead space obscured the dry attack");
 check(full.tail>dry.tail+.01&&full.tailSide>.01,"Shred Lead lost its stereo tail");
 check(ducked.activeSide<unducked.activeSide*.8,"Shred Lead repeats did not duck beneath picked notes");
 check(ducked.tailSide>ducked.activeSide*.05,"Ducked repeats did not recover after the notes");
 std::cout<<rate<<" Hz Shred Lead: peak "<<20.*std::log10(full.peak)
          <<" dBFS, early energy "<<10.*std::log10(full.direct/dry.direct)
          <<" dB relative to dry, ducked side during notes "<<10.*std::log10(ducked.activeSide/unducked.activeSide)
          <<" dB relative to unducked, late side energy "<<full.tailSide<<'\n';
}
}

int main() {
 try{
  for(double rate:{44100.,48000.,96000.}){
   checkVoices(rate);
   checkEngine(rate,BlockType::AmpAmericanClean);
   checkEngine(rate,BlockType::AmpTightHighGain);
   checkShredLead(rate);
  }
  std::cout<<"PASS: original amp voices, grid binding and Shred Lead factory rig\n";
 }catch(const std::exception& error){
  std::cerr<<error.what()<<'\n';
  return 1;
 }
}
