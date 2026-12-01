#include "DSP/ResonatorVoicing.h"
#include "AdvancedEditorPages.h"
#include "DSP/PortableAudioEngine.h"
#include <iostream>
#include <stdexcept>
#include <limits>
#include <initializer_list>
#include <string_view>
using namespace vc;
static void check(bool value,const char* why){if(!value)throw std::runtime_error(why);}

static void checkGridTailDetail(double rate){
 constexpr int detail=19;
 auto settings=advancedDefaults(31);
 check(settings[detail]==0.f,"Grid Tail Detail must default off");
 settings[5]=1.f;
 settings[11]=1.f;

 // Three real grid renders keep independent histories through the same feed.
 PortableAudioEngine linear,cubic,moving;
 SignalGrid grid;
 grid.set(0,0,{BlockType::GridStereoReverb,true});
 for(auto* engine:{&linear,&cubic,&moving}){
  engine->prepare(rate,64);
  check(engine->configure(grid,{true,false,false,false}),"Configure grid reverb");
  engine->prepareAdvancedSlot(0,0,31);
  settings[detail]=engine==&cubic ? 1.f : 0.f;
  engine->configureAdvancedSlot(0,0,settings,120.f);
 }
 const auto fade=static_cast<int>(std::lround(rate*.005));
 const auto stop=static_cast<int>(rate*.25);
 double difference=0.,tailEnergy=0.;
 for(int frame=0;frame<stop+4*fade+4000;++frame){
  if(frame==stop||frame==stop+2*fade){
   settings[detail]=frame==stop ? 1.f : 0.f;
   moving.configureAdvancedSlot(0,0,settings,120.f);
  }
  const std::array<float,2> input=frame<stop
      ? std::array<float,2>{.12f*std::sin(frame*.61f),.08f*std::cos(frame*.37f)}
      : std::array<float,2>{};
  auto a=input,b=input,y=input;
  check(linear.process(a.data(),1,2)&&cubic.process(b.data(),1,2)&&moving.process(y.data(),1,2),
        "Render Grid Stereo Reverb");
  const int weightFrames=frame<stop+2*fade ? std::clamp(frame-stop+1,0,fade)
      : std::clamp(stop+3*fade-frame-1,0,fade);
  const float weight=static_cast<float>(weightFrames)/fade;
  for(int ch=0;ch<2;++ch){
   check(std::abs(y[ch]-(a[ch]+weight*(b[ch]-a[ch])))<2.e-6f,"Grid reverb detail fade");
   if(weightFrames==0)check(y[ch]==a[ch],"Grid reverb failed to restore the linear tail");
   if(weightFrames==fade){
    check(y[ch]==b[ch],"Grid reverb did not reach the cubic tail");
    difference+=std::abs(b[ch]-a[ch]);
   }
   if(frame>=stop+3*fade)tailEnergy+=y[ch]*y[ch];
  }
 }
 check(difference>1.e-5&&tailEnergy>1.e-5,"Grid reverb detail fixture needs a distinct surviving tail");
 std::cout<<"GRID_REVERB_DETAIL rate="<<rate<<" abs_difference_sum="<<difference
          <<" retained_tail_energy="<<tailEnergy<<"\n";
}
static void checkBassDrive(double rate){
 const int type=static_cast<int>(BlockType::BassParallelDrive);
 PortableAudioEngine engine;
 SignalGrid grid;
 check(grid.set(0,0,{BlockType::BassParallelDrive,true}),"Bass Drive grid type not registered");
 auto prepare=[&](const AdvancedValues& settings){
  engine.prepare(rate,64);
  engine.prepareAdvancedSlot(0,0,type);
  check(engine.configure(grid,{true,false,false,false}),"Configure Bass Drive");
  engine.configureAdvancedSlot(0,0,settings,0.f);
 };
 auto tick=[&](float input){
  std::array<float,2> frame{input,0.f};
  check(engine.process(frame.data(),1,2),"Render Bass Drive");
  check(std::isfinite(frame[0])&&frame[1]==0.f,"Bass Drive must render finite and isolated channels");
  return frame[0];
 };
 auto p=advancedDefaults(type);
 p[2]=0.f;
 prepare(p);
 for(int i=0;i<1000;++i){
  const float x=.3f*std::sin(i*.123f);
  check(tick(x)==x,"Unity Bass Drive must pass dry samples exactly with Drive Blend at zero");
 }
 p[3]=-6.f;
 p[4]=-6.f;
 prepare(p);
 float settled=0.f;
 for(int i=0;i<int(rate*.15);++i)settled=tick(.3f);
 check(std::abs(settled-.3f*std::pow(10.f,-.6f))<2.e-6f,"Lean bass and output trims did not reach the expected gain");
 p[4]=0.f;
 engine.configureAdvancedSlot(0,0,p,0.f);
 const float first=tick(.3f);
 check(first>settled&&first<settled+.001f,"Bass Drive output automation did not ramp");
 p=advancedDefaults(type);p[0]=360.f;p[1]=12.f;p[2]=1.f;
 auto characterize=[&](double frequency){
  prepare(p);
  const int warmup=static_cast<int>(rate*.15),frames=static_cast<int>(rate*.25);
  double fundamentalSin=0.,fundamentalCos=0.,thirdSin=0.,thirdCos=0.;
  constexpr double twoPi=6.283185307179586;
  for(int i=0;i<warmup+frames;++i){
   const double phase=twoPi*frequency*i/rate;
   const float out=tick(.18f*static_cast<float>(std::sin(phase)));
   if(i<warmup)continue;
   fundamentalSin+=out*std::sin(phase);fundamentalCos+=out*std::cos(phase);
   thirdSin+=out*std::sin(3.*phase);thirdCos+=out*std::cos(3.*phase);
  }
  return std::array<double,2>{2.*std::hypot(fundamentalSin,fundamentalCos)/frames,
                              2.*std::hypot(thirdSin,thirdCos)/frames};
 };
 const auto low=characterize(40.),high=characterize(800.);
 check(std::abs(low[0]-.18)<.015&&low[1]<.001,"Bass Drive did not retain the low fundamental");
 check(high[0]>.25&&high[1]>.01&&high[1]>low[1]*20.,"Bass Drive upper band must gain level and harmonics");
 std::cout<<"BASS_DRIVE rate="<<rate<<" low_fundamental="<<low[0]<<" low_third="<<low[1]
          <<" upper_fundamental="<<high[0]<<" upper_third="<<high[1]<<"\n";
}
static void checkStereoWidth(double rate){
 const int type=static_cast<int>(BlockType::StereoWidth);
 PortableAudioEngine engine;
 SignalGrid grid;
 check(grid.set(0,0,{BlockType::StereoWidth,true}),"Stereo Width grid type not registered");
 auto p=advancedDefaults(type);
 engine.prepareAdvancedSlot(0,0,type);
 check(engine.configure(grid,{true,false,false,false}),"Configure Stereo Width");
 auto prepare=[&]{engine.prepare(rate,64);engine.configureAdvancedSlot(0,0,p,0.f);};
 auto tick=[&](float l,float r){
  std::array<float,2> frame{l,r};
  check(engine.process(frame.data(),1,2),"Render Stereo Width");
  return frame;
 };
 prepare();
 check(tick(.21f,-.15f)==std::array<float,2>{.21f,-.15f},"Default width must pass samples exactly");
 p[0]=2.f;
 prepare();
 auto wide=tick(.3f,-.1f);
 check(std::abs(wide[0]-.5f)<1.e-6f&&std::abs(wide[1]+.3f)<1.e-6f,"2x width must double the side signal");
 p[0]=0.f;
 engine.configureAdvancedSlot(0,0,p,0.f);
 const auto first=tick(.3f,-.1f);
 check(first[0]<wide[0]&&first[0]>.49f,"Width automation must ramp");
 std::array<float,2> frame{};
 for(int i=0;i<int(rate*.15);++i)frame=tick(.3f,-.1f);
 check(std::abs(frame[0]-.1f)<2.e-6f&&std::abs(frame[1]-.1f)<2.e-6f,"0x width must converge to mono");

 p[0]=1.f;p[1]=1.f;
 auto remainingSide=[&](double frequency){
  prepare();
  double outputEnergy=0.,inputEnergy=0.;
  for(int i=0;i<int(rate*.4);++i){
   const float x=.2f*std::sin(float(6.283185307179586*frequency*i/rate));
   const auto y=tick(.11f+x,.11f-x);
   check(std::abs((y[0]+y[1])-.22f)<1.e-6f,"Mono bass altered the mid signal");
   if(i<int(rate*.15))continue;
   const double side=.5*(y[0]-y[1]);
   outputEnergy+=side*side;
   inputEnergy+=x*x;
  }
  return std::sqrt(outputEnergy/inputEnergy);
 };
 const auto low=remainingSide(40.),high=remainingSide(1600.);
 check(low<.25&&high>.96,"Mono Bass must suppress low side energy while retaining upper width");

 p[3]=-6.f;
 prepare();
 float mono=.4f;
 check(engine.process(&mono,1,1)&&std::abs(mono-.4f*std::pow(10.f,-.3f))<1.e-6f,
       "A mono grid must apply only the output trim");
 std::cout<<"STEREO_WIDTH rate="<<rate<<" low_side_ratio="<<low<<" high_side_ratio="<<high<<"\n";
}
static void checkStereoLinkedCompressor(double rate){
 const int type=static_cast<int>(BlockType::StereoLinkedCompressor);
 PortableAudioEngine engine;
 SignalGrid grid;
 check(grid.set(0,0,{BlockType::StereoLinkedCompressor,true}),"Linked Compressor type not registered");
 engine.prepareAdvancedSlot(0,0,type);
 check(engine.configure(grid,{true,false,false,false}),"Configure Linked Compressor");
 auto p=advancedDefaults(type);
 auto prepare=[&]{engine.prepare(rate,64);engine.configureAdvancedSlot(0,0,p,0.f);};
 auto tick=[&](float l,float r){
  std::array<float,2> frame{l,r};
  check(engine.process(frame.data(),1,2),"Render Linked Compressor");
  return frame;
 };
 prepare();
 check(tick(.5f,.05f)==std::array<float,2>{.5f,.05f},"Attack must preserve the first sample under threshold");
 std::array<float,2> output{};
 for(int i=0;i<int(rate*.25);++i)output=tick(.5f,.05f);
 const float expected=std::pow(std::pow(10.f,-18.f/20.f)/.5f,.75f);
 check(std::abs(output[0]-.5f*expected)<2.e-5f&&std::abs(output[1]-.05f*expected)<2.e-6f,
       "Peak transfer or stereo linking drifted");
 output=tick(.05f,-.5f);
 check(std::abs(output[0]-.05f*expected)<2.e-6f&&std::abs(output[1]+.5f*expected)<2.e-5f,
       "The right channel must be able to trigger the linked gain");
 check(tick(.05f,.05f)[1]<.03f,"Release should hold attenuation after a loud peak");
 for(int i=0;i<int(rate*.5);++i)output=tick(.05f,.05f);
 check(output==std::array<float,2>{.05f,.05f},"Release did not return to unity");

 p[5]=0.f;prepare();
 for(int i=0;i<int(rate*.15);++i)
  check(tick(.5f,-.05f)==std::array<float,2>{.5f,-.05f},"Zero wet mix must pass dry audio exactly");
 p[5]=.5f;prepare();
 for(int i=0;i<int(rate*.25);++i)output=tick(.5f,.05f);
 check(std::abs(output[0]-.25f*(1.f+expected))<2.e-5f,"Parallel compression blend is incorrect");

 p[5]=1.f;
 auto measure=[&](float cutoff){
  p[6]=cutoff;prepare();
  double wet=0.,dry=0.;
  for(int i=0;i<int(rate*.5);++i){
   const float input=.5f*std::sin(float(6.283185307179586*40.*i/rate));
   const auto frame=tick(input,.05f);
   if(i>=int(rate*.25)){wet+=frame[0]*frame[0];dry+=input*input;}
  }
  return std::sqrt(wet/dry);
 };
 const auto unfiltered=measure(0.f),filtered=measure(250.f);
 check(unfiltered<.7&&filtered>.98,"Sidechain high-pass did not reduce low-frequency gain pumping");
 prepare();
 float mono=.05f;
 check(engine.process(&mono,1,1)&&mono==.05f,"Mono grid should retain quiet unity");
 std::cout<<"LINKED_COMP rate="<<rate<<" linked_gain="<<expected
          <<" bass_rms_without_hp="<<unfiltered<<" bass_rms_with_hp="<<filtered<<"\n";
}
static void checkHarmonicTremolo(double rate){
 const int type=static_cast<int>(BlockType::HarmonicTremolo);
 PortableAudioEngine engine;
 SignalGrid grid;
 check(grid.set(0,0,{BlockType::HarmonicTremolo,true}),"Harmonic Tremolo grid type not registered");
 engine.prepareAdvancedSlot(0,0,type);
 check(engine.configure(grid,{true,false,false,false}),"Configure Harmonic Tremolo");
 auto settings=advancedDefaults(type);
 auto prepare=[&](float tempo=0.f){
  engine.prepare(rate,64);
  engine.configureAdvancedSlot(0,0,settings,tempo);
 };
 auto tick=[&](float l,float r){
  std::array<float,2> frame{l,r};
  check(engine.process(frame.data(),1,2),"Render Harmonic Tremolo");
  return frame;
 };
 settings[4]=0.f;
 prepare();
 for(int i=0;i<1000;++i){
  const float x=.25f*std::sin(i*.038f);
  check(tick(x,-.3f*x)==std::array<float,2>{x,-.3f*x},"Zero Mix must pass dry samples exactly");
 }
 settings[4]=1.f;settings[1]=0.f;
 prepare();
 check(tick(.2f,-.35f)==std::array<float,2>{.2f,-.35f},"Zero Depth altered the dry signal");
 settings[0]=2.f;settings[1]=1.f;settings[3]=0.f;
 auto bandContrast=[&](float frequency){
  prepare();
  double positive=0.,negative=0.;
  for(int i=0;i<int(rate*.4);++i){
   const double time=i/rate;
   const float input=.2f*static_cast<float>(std::sin(6.283185307179586*frequency*time));
   const auto frame=tick(input,0.f);
   check(frame[1]==0.f,"Harmonic Tremolo leaked between channels");
   if(std::abs(time-.125)<.0125)positive+=frame[0]*frame[0];
   if(std::abs(time-.375)<.0125)negative+=frame[0]*frame[0];
  }
  return std::sqrt(positive/negative);
 };
 const auto low=bandContrast(80.f),high=bandContrast(6000.f);
 check(low>7.&&high<.16,"Low and high bands did not alternate in opposite directions");

 settings[3]=180.f;prepare();
 std::array<float,2> split{};
 for(int i=0;i<=int(rate*.125);++i)split=tick(.24f,.24f);
 check(split[0]>.239f&&split[1]<.001f,"Stereo phase did not oppose the channels");
 prepare();
 float mono=0.f;
 for(int i=0;i<=int(rate*.125);++i){
  mono=.24f;
  check(engine.process(&mono,1,1),"Render Harmonic Tremolo in mono");
 }
 check(mono>.239f,"Stereo phase must not cancel the mono modulation");
 settings[5]=1.f;settings[6]=60.f;settings[7]=1.f;
 auto quarterSecond=[&](float hostTempo){
  prepare(hostTempo);
  float out=0.f;
  for(int i=0;i<=int(rate*.25);++i)out=tick(.24f,0.f)[0];
  return out;
 };
 const float fallback=quarterSecond(0.f),synced=quarterSecond(120.f);
 check(fallback>.239f&&std::abs(synced-.12f)<2.e-5f,"Host tempo or fallback rate did not drive the LFO");
 engine.configureAdvancedSlot(0,0,settings,60.f);
 check(std::abs(tick(.24f,0.f)[0]-synced)<.0002f,"Tempo change reset LFO phase");
 std::cout<<"HARMONIC_TREMOLO rate="<<rate<<" low_phase_ratio="<<low<<" high_phase_ratio="<<high
          <<" fallback_sample="<<fallback<<" host_sync_sample="<<synced<<"\n";
}
static void checkSpringReverb(double rate){
 const int type=static_cast<int>(BlockType::SpringReverb);
 PortableAudioEngine engine;
 SignalGrid grid;
 check(grid.set(0,0,{BlockType::SpringReverb,true}),"Spring Reverb grid type not registered");
 engine.prepareAdvancedSlot(0,0,type);
 check(engine.configure(grid,{true,false,false,false}),"Configure Spring Reverb");
 auto settings=advancedDefaults(type);
 auto prepare=[&]{
  engine.prepare(rate,64);
  engine.configureAdvancedSlot(0,0,settings,0.f);
 };
 auto tick=[&](float left,float right){
  std::array<float,2> frame{left,right};
  check(engine.process(frame.data(),1,2),"Render Spring Reverb");
  check(std::isfinite(frame[0])&&std::isfinite(frame[1]),"Spring Reverb produced non-finite audio");
  return frame;
 };
 settings[5]=0.f;
 prepare();
 for(int i=0;i<1000;++i){
  const float x=.23f*std::sin(i*.125f);
  check(tick(x,-.3f*x)==std::array<float,2>{x,-.3f*x},"Spring Reverb at zero Mix must pass dry exactly");
 }
 settings[5]=1.f;
 settings[3]=1.f;
 const int firstDrip=static_cast<int>(std::lround(.0133*rate));
 const int firstTail=firstDrip+static_cast<int>(std::lround(.0297*rate));
 auto frontEnergy=[&](float drip,float tension){
  settings[3]=drip;settings[2]=tension;
  prepare();
  double energy=0.;
  for(int i=0;i<firstTail;++i){
   const auto y=tick(i==0?.5f:0.f,0.f);
   check(y[1]==0.f,"Unity width Spring Reverb leaked into the quiet channel");
   if(i<firstDrip)check(y[0]==0.f,"Full-wet Spring Reverb leaked dry or arrived early");
   energy+=y[0]*y[0];
  }
  return energy;
 };
 const double drip=frontEnergy(1.f,.5f);
 check(drip>1.e-5&&frontEnergy(0.f,.5f)==0.,"Drip control did not isolate the early reflection");
 check(std::abs(frontEnergy(1.f,.05f)-frontEnergy(1.f,.95f))>1.e-5,
       "Tension did not alter the early impulse response");

 settings[2]=.5f;settings[3]=0.f;
 struct Measures {double tail=0.,ending=0.,highBand=0.;float peak=0.f;};
 auto measure=[&](float dwell,float tone){
  settings[0]=dwell;settings[1]=tone;
  prepare();
  Measures result;
  float previous=0.f;
  const int end=static_cast<int>(rate*3.5);
  for(int i=0;i<end;++i){
   const float y=tick(i==0?.75f:0.f,0.f)[0];
   result.peak=std::max(result.peak,std::abs(y));
   const double time=i/rate;
   if(time>.45&&time<.75)result.tail+=y*y;
   if(time>3.2)result.ending+=y*y;
   if(time>.09&&time<.45)result.highBand+=(y-previous)*(y-previous);
   previous=y;
  }
  return result;
 };
 const auto shortTail=measure(.25f,4200.f),longTail=measure(3.f,4200.f);
 const auto dark=measure(1.6f,900.f),bright=measure(1.6f,9000.f);
 const auto maximum=measure(5.f,9000.f);
 check(longTail.tail>.00001&&longTail.tail>100.*shortTail.tail,"Dwell did not extend the spring tail");
 check(bright.highBand>2.*dark.highBand,"Tone did not increase high-frequency tail energy");
 check(maximum.peak<.7f&&maximum.ending<maximum.tail*.02,"Maximum Dwell tail rang up");

 settings=advancedDefaults(type);settings[4]=0.f;settings[5]=1.f;
 prepare();
 double collapseEnergy=0.;
 for(int i=0;i<int(rate*.1);++i){
  const auto y=tick(i==0?.5f:0.f,0.f);
  check(y[0]==y[1],"At zero Width the wet response must be mono");
  collapseEnergy+=y[0]*y[0];
 }
 check(collapseEnergy>1.e-5,"Mono wet blend was silent");
 prepare();
 double monoEnergy=0.;
 for(int i=0;i<int(rate*.1);++i){
  float x=i==0?.5f:0.f;
  check(engine.process(&x,1,1),"Render Spring Reverb in mono");
  monoEnergy+=x*x;
 }
 check(monoEnergy>1.e-5,"Mono grid lost Spring Reverb");
 prepare();
 for(int i=0;i<int(rate*.075);++i)check(tick(0.f,0.f)==std::array<float,2>{},"Restart did not clear Spring Reverb state");
 std::cout<<"SPRING_REVERB rate="<<rate<<" first_drip_ms="<<1000.*firstDrip/rate<<" early_energy="<<drip
          <<" short_tail="<<shortTail.tail<<" long_tail="<<longTail.tail
          <<" dark_high_band="<<dark.highBand<<" bright_high_band="<<bright.highBand
          <<" max_dwell_late_energy="<<maximum.ending<<"\n";
}
static void checkNewEffectMonoGrid(double rate){
 constexpr std::array<int,6> mixControls{5,5,7,5,7,1};
 for(std::size_t index=0;index<mixControls.size();++index){
  const int type=static_cast<int>(BlockType::StereoPlateReverb)+static_cast<int>(index);
  PortableAudioEngine engine;
  SignalGrid grid;
  engine.prepare(rate,64);
  check(grid.set(0,0,{static_cast<BlockType>(type),true}),"Register new effect in mono grid");
  check(engine.configure(grid,{true,false,false,false}),"Configure mono grid");
  engine.prepareAdvancedSlot(0,0,type);
  auto settings=advancedDefaults(type);
  settings[mixControls[index]]=1.f;
  engine.configureAdvancedSlot(0,0,settings,120.f);

  double wetEnergy=0.,difference=0.;
  for(int i=0;i<static_cast<int>(rate*.9);++i){
   const float dry=i<static_cast<int>(rate*.3)?.15f*std::sin(i*220.*2.*timefx::pi/rate):0.f;
   float output=dry;
   check(engine.process(&output,1,1),"Render new effect in mono grid");
   check(std::isfinite(output),"New effect produced nonfinite mono output");
   wetEnergy+=output*output;
   difference+=(output-dry)*(output-dry);
  }
  check(wetEnergy>1.e-5&&difference>1.e-5,"New effect lost its wet path in mono");
 }
}

static void checkNewDelayTempo(double rate,BlockType block,int sync,int tempo,int beats){
 const auto type=static_cast<int>(block);
 for(float host:{0.f,150.f}){
  AdvancedGridEffect reference(type),synced(type);
  reference.prepare(rate);
  synced.prepare(rate);
  auto settings=advancedDefaults(type);
  settings[0]=host>0.f?200.f:250.f;
  reference.configure(settings);
  settings[0]=489.f;
  settings[sync]=1.f;
  settings[tempo]=120.f;
  settings[beats]=.5f;
  synced.configure(settings,host);
  for(int i=0;i<static_cast<int>(rate*.7);++i){
   const float input=i==430?.6f:0.f;
   check(reference.process(input,-.4f*input)==synced.process(input,-.4f*input),
         "New delay tempo sync did not follow host or fallback BPM");
  }
 }
}

static void checkGridPreDelayEndpoint(double rate){
 for(const auto block:{BlockType::StereoPlateReverb,BlockType::ShimmerReverb}){
  const int type=static_cast<int>(block);
  const int mode=block==BlockType::StereoPlateReverb?6:9;
  auto values=advancedDefaults(type);
  check(values[mode]==0.f,"Pre-delay crossfade changed the preset default");
  AdvancedGridEffect changing(type),fixed(type);
  changing.prepare(rate);
  fixed.prepare(rate);
  values[1]=0.f;
  values[5]=1.f;
  values[mode]=1.f;
  changing.configure(values);
  values[1]=225.f;
  fixed.configure(values);
  double wet=0.;
  const int pulse=static_cast<int>(rate*.07);
  for(int i=0;i<static_cast<int>(rate*.44);++i){
   if(i==9)changing.configure(values);
   const float input=i==pulse?.6f:0.f;
   const auto actual=changing.process(input,-.4f*input);
   const auto reference=fixed.process(input,-.4f*input);
   check(actual==reference,"Grid pre-delay crossfade failed to arrive at the new fixed tap");
   wet+=actual[0]*actual[0]+actual[1]*actual[1];
  }
  check(wet>1.e-5,"Grid pre-delay endpoint test never processed wet audio");
 }
}

static void checkTapeDriveBinding(){
 const int type=static_cast<int>(BlockType::TapeEcho);
 auto values=advancedDefaults(type);
 check(values[11]==0.f,"Smooth Drive changed the preset default");
 AdvancedGridEffect grid(type);
 TapeEcho direct,classic;
 constexpr double rate=48000.;
 grid.prepare(rate);
 direct.prepare(rate);
 classic.prepare(rate);
 values[7]=1.f;
 values[11]=1.f;
 grid.configure(values);
 for(auto* tape:{&direct,&classic})
  tape->configure(values[0],values[1],values[2],values[3],values[4],values[5],values[6],values[7]);
 direct.setSmoothDrive(true);
 double difference=0.;
 for(int i=0;i<32000;++i){
  const float left=.18f*std::sin(i*.76f),right=.12f*std::cos(i*.85f);
  const auto actual=grid.process(left,right);
  const auto other=classic.process(left,right);
  check(actual==direct.process(left,right),"Tape Smooth Drive control is unbound");
  difference+=(actual[0]-other[0])*(actual[0]-other[0]);
 }
 check(difference>.05,"Tape Smooth Drive binding test never reached saturation");
}

static void checkDelayDuckingBinding(){
 for(const auto block:{BlockType::ReverseDelay,BlockType::TapeEcho}){
  const bool tape=block==BlockType::TapeEcho;
  const int type=static_cast<int>(block),amount=tape?12:9;
  auto values=advancedDefaults(type);
  check(values[amount]==0.f&&values[amount+1]==250.f,"Delay ducking changed the preset defaults");
  AdvancedGridEffect ducked(type),original(type);
  ducked.prepare(48000.);
  original.prepare(48000.);
  values[0]=70.f;
  values[tape?7:5]=1.f;
  original.configure(values);
  values[amount]=1.f;
  values[amount+1]=150.f;
  ducked.configure(values);
  double before=0.,after=0.;
  for(int i=0;i<40000;++i){
   const float left=.2f*std::sin(i*.06f),right=.5f*std::cos(i*.1f);
   const auto a=original.process(left,right),b=ducked.process(left,right);
   if(i>14000){before+=a[0]*a[0];after+=b[0]*b[0];}
  }
  check(before>.01&&after<before*.35,"Grid ducking parameter was not bound to wet gain");
 }
}

static void checkAdvancedEditorPages(){
 for(int type=firstAdvanced;type<=lastAdvanced;++type){
  std::array<bool,advancedCapacity> seen{};
  const int count=advancedDefinitions[type-firstAdvanced].count;
  const int pages=advancedEditorPageCount(type);
  for(int page=0;page<pages;++page){
   const auto layout=advancedEditorPage(type,page);
   check(layout.count>0&&layout.count<=advancedPageCapacity,"Invalid advanced layout page size");
   for(int cell=0;cell<layout.count;++cell){
    const int index=layout.indices[cell];
    check(index>=0&&index<count&&!seen[index],"Invalid or duplicated advanced page control");
    seen[index]=true;
    if(!hasNamedAdvancedPages(type))
     check(index==page*advancedPageCapacity+cell,"Existing advanced control order changed");
   }
  }
  for(int index=0;index<count;++index)check(seen[index],"Advanced control was hidden by pagination");
  check(advancedEditorPage(type,-1).count==0&&advancedEditorPage(type,pages).count==0,"Invalid page had controls");
 }
 const auto assertPage=[](BlockType type,int page,const char* name,std::initializer_list<const char*> ids){
  const auto layout=advancedEditorPage(static_cast<int>(type),page);
  check(std::string_view(layout.name?layout.name:"")==name&&layout.count==int(ids.size()),"Effect page name/count changed");
  const auto& def=advancedDefinitions[static_cast<int>(type)-firstAdvanced];
  int i=0;
  for(const auto* id:ids)
   check(std::string_view(def.controls[layout.indices[i++]].id)==id,"Effect controls on wrong page");
 };
 assertPage(BlockType::ReverseDelay,1,"TEMPO / DUCK",
            {"rdTime","rdSync","rdBpm","rdBeats","rdDucking","rdDuckRelease"});
 assertPage(BlockType::TapeEcho,0,"SOUND",{"teFeedback","teDrive","teSmoothDrive","teTone","teWow",
                                        "teFlutter","teSpread","teMix"});
 assertPage(BlockType::TapeEcho,1,"TEMPO / DUCK",
            {"teTime","teSync","teBpm","teBeats","teDucking","teDuckRelease"});
 assertPage(BlockType::ShimmerReverb,0,"REVERB",
            {"shDecay","shPreDelay","shDamping","shDiffusion","shWidth","shMix","shPreCrossfade"});
 assertPage(BlockType::ShimmerReverb,1,"PITCH",{"shInterval","shFeedback","shTone"});
 assertPage(BlockType::RotarySpeaker,0,"SPEED",{"rsFastOn","rsSlow","rsFast","rsRamp"});
}

static void checkAutoSwell(double rate){
 AdvancedGridEffect effect(static_cast<int>(BlockType::AutoSwell));
 effect.prepare(rate);
 auto settings=advancedDefaults(effect.kind());
 settings[1]=180.f;
 effect.configure(settings);
 const auto run=[&](double seconds,float left,float right){
  std::array<float,2> last{};
  for(std::size_t i=0;i<timefx::frames(rate,seconds);++i)last=effect.process(left,right);
  return last;
 };
 const auto onset=run(.01f,.08f,.02f);
 check(onset[0]<.001f&&onset[0]>0.f&&onset[0]==4.f*onset[1],"Swell onset or stereo gain link failed");
 const auto halfway=run(.08f,.08f,.02f);
 check(std::abs(halfway[0]-.04f)<.0002f,"Swell rise time did not follow the setting");
 const auto hold=run(.10f,.08f,.02f);
 check(hold[0]==.08f&&hold[1]==.02f,"A sustained note lost volume after the swell");
 run(.02f,0.f,0.f);
 check(effect.process(.08f,.02f)==hold,"A short gap incorrectly retriggered the swell");
 run(.18f,0.f,0.f);
 check(run(.01f,.08f,.02f)==onset,"A quiet gap did not rearm the swell");
 effect.prepare(rate);
 check(run(.01f,.08f,.02f)==onset,"Swell restart retained its previous envelope");

 run(.30f,.08f,.02f);
 settings[3]=0.f;
 effect.configure(settings);
 run(.30f,0.f,0.f);
 check(effect.process(.08f,.02f)==hold,"Swell Mix at zero did not pass dry signal");
 std::cout<<rate<<" Hz auto swell: 10 ms gain "<<onset[0]/.08f
          <<", 90 ms gain "<<halfway[0]/.08f<<", sustained gain 1\n";
}

static std::array<double,3> fuzzSpectrum(double rate,float blend,float tone){
 AdvancedGridEffect effect(static_cast<int>(BlockType::OctaveFuzz));
 effect.prepare(rate);
 auto settings=advancedDefaults(effect.kind());
 settings[1]=blend;
 settings[2]=tone;
 effect.configure(settings);
 double dc=0.;
 std::array<double,2> sine{},cosine{};
 const auto count=timefx::frames(rate,.25);
 for(std::size_t i=0;i<count*2;++i){
  const double phase=2.*timefx::pi*440.*i/rate;
  const auto output=effect.process(.16f*static_cast<float>(std::sin(phase)),0.f);
  check(std::isfinite(output[0])&&std::abs(output[0])<1.f&&output[1]==0.f,
        "Octave Fuzz produced invalid output or crosstalk");
  if(i<count)continue;
  dc+=output[0];
  for(std::size_t harmonic=0;harmonic<sine.size();++harmonic){
   const double angle=phase*(harmonic+1);
   sine[harmonic]+=output[0]*std::sin(angle);
   cosine[harmonic]+=output[0]*std::cos(angle);
  }
 }
 effect.prepare(rate);
 check(effect.process(0.f,0.f)==std::array<float,2>{},"Octave Fuzz restart retained filter history");
 return {std::abs(dc)/count,std::hypot(sine[0],cosine[0])/count,std::hypot(sine[1],cosine[1])/count};
}

static void checkOctaveFuzz(double rate){
 const auto direct=fuzzSpectrum(rate,0.f,4200.f);
 const auto octave=fuzzSpectrum(rate,1.f,4200.f);
 const auto dark=fuzzSpectrum(rate,1.f,650.f);
 check(direct[1]>.15&&octave[2]>.03,"Octave Fuzz lost the original or octave voice");
 check(octave[2]>direct[2]*100.&&octave[1]<direct[1]*.01,
       "Octave blend did not switch from the fundamental to its upper octave");
 check(octave[0]<.0001,"Octave waveshaper leaked DC");
 check(dark[2]<octave[2]*.75,"Octave Fuzz tone did not filter the octave");
 std::cout<<rate<<" Hz octave fuzz: octave coefficient "<<octave[2]
          <<", dark tone change "<<20.*std::log10(dark[2]/octave[2])<<" dB\n";
}

static void checkStereoADT(double rate){
 AdvancedGridEffect effect(static_cast<int>(BlockType::StereoADT));
 effect.prepare(rate);
 auto settings=advancedDefaults(effect.kind());
 settings[2]=0.f;
 settings[5]=1.f;
 effect.configure(settings);
 std::array<int,2> first{-1,-1};
 for(int i=0;i<static_cast<int>(rate*.05);++i){
  const float input=i==0?.5f:0.f;
  const auto frame=effect.process(input,input);
  for(int ch=0;ch<2;++ch)
   if(first[ch]<0&&frame[ch]>0.f)first[ch]=i;
 }
 check(std::abs(first[0]-rate*.016)<=1.&&std::abs(first[1]-rate*.025)<=1.,
       "ADT did not apply the separate left and right delay times");

 effect.prepare(rate);
 settings[1]=0.f;
 effect.configure(settings);
 for(int i=0;i<static_cast<int>(rate*.04);++i)
  effect.process(.22f*std::sin(.1f*i),.22f*std::sin(.1f*i));
 settings[2]=.8f;
 effect.configure(settings);
 double driftDifference=0.;
 for(int i=0;i<static_cast<int>(rate*.14);++i){
  const float input=.22f*std::sin(.1f*i);
  const auto frame=effect.process(input,input);
  driftDifference+=std::abs(frame[0]-frame[1]);
 }
 check(driftDifference>rate*.002,"ADT Drift did not move the two wet taps independently");

 effect.prepare(rate);
 settings[0]=35.f;
 settings[1]=14.f;
 settings[2]=1.5f;
 effect.configure(settings);
 double stereoDifference=0.;
 for(int i=0;i<static_cast<int>(rate*.4);++i){
  const float input=.23f*static_cast<float>(std::sin(2.*timefx::pi*249.*i/rate));
  const auto frame=effect.process(input,input);
  check(std::isfinite(frame[0])&&std::isfinite(frame[1]),"ADT maximum delay produced a non-finite sample");
  if(i>=rate*.08)stereoDifference+=std::abs(frame[0]-frame[1]);
 }
 check(stereoDifference>rate*.01,"ADT did not widen a duplicated input");
 for(int i=0;i<static_cast<int>(rate*.09);++i)effect.process(.1f,0.f);
 check(effect.process(.1f,0.f)[1]==0.f,"ADT crossed into the silent channel");
 settings[5]=0.f;
 effect.configure(settings);
 effect.prepare(rate);
 check(effect.process(.23f,-.11f)==std::array<float,2>{.23f,-.11f},"ADT dry signal acquired latency");
 std::cout<<rate<<" Hz ADT: first wet frames "<<first[0]<<", "<<first[1]<<'\n';
}

static void checkHighBandTamer(double rate){
 AdvancedGridEffect effect(static_cast<int>(BlockType::HighBandTamer));
 effect.prepare(rate);
 const auto tone=[](double rate,int i,double frequency,float amplitude){
  return amplitude*static_cast<float>(std::sin(2.*timefx::pi*frequency*i/rate));
 };
 double lows=0.,highs=0.,dryLow=0.,dryHigh=0.;
 for(int i=0;i<static_cast<int>(rate*.34);++i){
  const float left=tone(rate,i,180.,.23f),right=tone(rate,i,7100.,.41f);
  const auto frame=effect.process(left,right);
  if(i>rate*.16){
   lows+=frame[0]*frame[0];highs+=frame[1]*frame[1];
   dryLow+=left*left;dryHigh+=right*right;
  }
 }
 check(lows>dryLow*.98&&highs<dryHigh*.65,"Tamer failed to preserve the lows while reducing bright peaks");

 // Following a loud burst, the detector keeps reducing a soft probe
 // until the stored envelope releases back below threshold.
 double early=0.,earlyDry=0.;
 for(int i=0;i<static_cast<int>(rate*.54);++i){
  const float right=tone(rate,i,7100.,.019f);
  const auto frame=effect.process(0.f,right);
  if(i<rate*.01){early+=frame[1]*frame[1];earlyDry+=right*right;}
  if(i>rate*.52)check(frame[1]==right,"Tamer kept cutting a sub-threshold signal after release");
 }
 check(early<earlyDry*.8,"Tamer released immediately after a loud peak");

 effect.prepare(rate);
 for(int i=0;i<static_cast<int>(rate*.18);++i){
  const float left=tone(rate,i,7100.,.42f);
  const auto frame=effect.process(left,left*.25f);
  check(std::abs(frame[0]*.25f-frame[1])<.000001f,"The high band detector was not stereo-linked");
 }
 auto settings=advancedDefaults(effect.kind());
 settings[5]=0.f;
 effect.configure(settings);
 effect.prepare(rate);
 check(effect.process(.37f,-.29f)==std::array<float,2>{.37f,-.29f},"Tamer at zero mix was not dry");
 std::cout<<rate<<" Hz high band tamer: low change "<<10.*std::log10(lows/dryLow)
          <<" dB, high change "<<10.*std::log10(highs/dryHigh)<<" dB\n";
}

static void checkGlitchRepeat(double rate){
 AdvancedGridEffect effect(static_cast<int>(BlockType::GlitchRepeat));
 effect.prepare(rate);
 auto controls=advancedDefaults(effect.kind());
 controls[1]=120.f;
 controls[2]=.25f;
 controls[4]=4.f;
 controls[5]=.75f;
 controls[6]=1.f;
 controls[7]=1.f;
 effect.configure(controls,150.f);
 const auto step=timefx::frames(rate,.100);
 const auto burst=step/4;
 const auto input=[](std::size_t index,std::size_t length){
  return .15f+.5f*static_cast<float>(index)/static_cast<float>(length);
 };
 for(std::size_t i=0;i<step;++i)
  check(effect.process(input(i,burst),0.f)[1]==0.f,"Glitch history crossed channels");
 const auto middle=burst/3;
 for(std::size_t i=0;i<step;++i){
  const auto frame=effect.process(0.f,0.f);
  check(frame[1]==0.f&&std::isfinite(frame[0]),"Glitch repeat leaked channels or became nonfinite");
  if(i==burst+middle)
   check(std::abs(frame[0]-input(burst-1-middle,burst))<.002f,"Alternate burst did not reverse the slice");
  if(i==2*burst+middle)
   check(std::abs(frame[0]-input(middle,burst))<.002f,"Third burst did not replay the initial slice");
  if(i==burst*7/8)check(frame[0]==0.f,"Glitch gate passed audio after its duty cycle");
 }
 for(std::size_t i=0;i<step;++i)
  check(effect.process(0.f,0.f)==std::array<float,2>{},"Glitch fed back into its capture history");

 // Shortening the clock mid-step must finish the current step before
 // using the new capture length. Exercise the largest supported history.
 effect.prepare(rate);
 controls[2]=.5f;
 controls[4]=8.f;
 effect.configure(controls,20.f);
 for(std::size_t i=0;i<timefx::frames(rate,3.05);++i){
  if(i==timefx::frames(rate,2.05))effect.configure(controls,300.f);
  const auto frame=effect.process(.2f,-.2f);
  check(std::isfinite(frame[0])&&frame[0]==-frame[1],"Glitch clock change corrupted the stereo history");
 }
 effect.prepare(rate);
 check(effect.process(0.f,0.f)==std::array<float,2>{},"Glitch restart retained audio");
 std::cout<<rate<<" Hz glitch: 150 BPM step "<<step<<" frames, four gated bursts\n";
}

static void checkVoicings(){
 const auto original=advancedDefaults(int(BlockType::ChordalResonator));
 auto v=original;
 const std::array<std::array<int,6>,3> shapes{{{40,47,50,54,55,64},{40,47,52,59,64,71},{40,45,47,52,57,59}}};
 for(int shape=0;shape<3;++shape){
  applyResonatorShape(v,shape);
  for(int i=0;i<6;++i)check(v[6+i]==shapes[shape][i],"Factory chord interval");
 }
 v[6]=96;applyResonatorShape(v,1);check(v[6]==60&&v[11]==91,"Fifths must fit editor range");
 ResonatorKeys keys;
 auto event=[&](unsigned char status,unsigned char key,unsigned char velocity){
  const unsigned char message[]={status,key,velocity};return keys.event(message,3);
 };
 event(0x90,64,90);event(0x90,40,100);event(0x90,55,80);
 v=original;keys.apply(v);check(v==original,"MIDI changed disabled preset");
 v[13]=1;keys.apply(v);
 check(v[6]==40&&v[7]==55&&v[8]==64&&v[9]==40,"Held chord assignment");
 check(!event(0x91,24,127),"Wrong channel accepted");
 event(0x90,55,0);event(0x80,64,100);keys.apply(v);check(v[11]==40,"Released key retained");
 event(0xb0,123,0);v=original;v[13]=1;keys.apply(v);check(v[7]==47,"Panic lost saved chord");
 auto sounding=[&](int first,int second){
  auto pitches=original;
  pitches[13]=1;
  keys.apply(pitches);
  return pitches[6]==first&&pitches[7]==second;
 };
 event(0x90,60,100);event(0x90,60,80);event(0x90,67,90);
 event(0x80,60,0);
 check(sounding(60,67),"First release cut a repeated pitch");
 event(0xb0,64,64);event(0x90,60,0);
 check(sounding(60,67),"Pedal failed to hold released pitch");
 event(0xb1,64,0);
 check(sounding(60,67),"Other channel lifted sustain");
 event(0x90,60,90);event(0xb0,64,63);
 check(sounding(60,67),"Lifting pedal cut a restruck pitch");
 event(0x80,60,0);
 check(sounding(67,67),"Restruck pitch remained latched");
 event(0xb0,64,127);event(0x80,67,0);event(0x90,52,50);
 event(0xb0,121,0);
 check(sounding(52,52),"Controller reset lost held pitch or kept pedal latch");
 for(int panic:{120,123}){
  event(0xb0,64,127);event(0x90,60,100);event(0x80,60,0);
  event(0xb0,static_cast<unsigned char>(panic),0);
  check(sounding(40,47),"Panic retained a pedal-held pitch");
  event(0x90,71,100);event(0x80,71,0);
  check(sounding(40,47),"Panic left the pedal engaged");
 }

}

static void checkChordalResonator(double rate){
 AdvancedGridEffect effect(static_cast<int>(BlockType::ChordalResonator));
 auto p=advancedDefaults(effect.kind());
 p[1]=1.5f;p[2]=0.f;p[5]=1.f;
 std::fill(p.begin()+6,p.begin()+12,57.f);
 const double targets[]={440.,1100.,220.*2.756};
 for(int material=0;material<3;++material){
  p[0]=float(material);effect.prepare(rate);effect.configure(p);
  std::array<std::complex<double>,3> bins{};
  double early=0.,late=0.;
  for(int i=0;i<int(rate*.8);++i){
   const auto out=effect.process(i==0?.2f:0.f,0.f);
   check(std::isfinite(out[0])&&out[1]==0.f,"Modal tail or stereo isolation failed");
   if(i>rate*.02&&i<rate*.22){
    early+=out[0]*out[0];
    for(int j=0;j<3;++j)bins[j]+=double(out[0])*std::polar(1.,-2.*timefx::pi*i*targets[j]/rate);
   }
   if(i>rate*.6)late+=out[0]*out[0];
  }
  check(early>rate*.00001 && late<early*.01,"Modal impulse decay");
  for(int j=0;j<3;++j)if(j!=material)
   check(std::abs(bins[material])>6.*std::abs(bins[j]),"Material partials do not match selected model");
 }
 p[5]=0.f;effect.prepare(rate);effect.configure(p);
 check(effect.process(.22f,-.31f)==std::array<float,2>{.22f,-.31f},"Resonator dry identity");
 p[5]=1.f;effect.prepare(rate);effect.configure(p);
 check(effect.process(0.f,0.f)==std::array<float,2>{},"Resonator restart leaked old tail");
}

static void checkSpectralGlitch(double rate){
 AdvancedGridEffect effect(static_cast<int>(BlockType::SpectralGlitch));
 auto controls=advancedDefaults(effect.kind());
 controls[0]=1800.f;
 controls[1]=2.f;
 controls[2]=40.f;
 controls[5]=0.f;
 controls[7]=.3f;
 controls[9]=1.f;
 auto difference=[&](double hz){
  effect.prepare(rate);
  effect.configure(controls);
  double energy=0.;
  for(int i=0;i<int(rate*.35);++i){
   const auto input=float(.3*std::sin(2.*timefx::pi*hz*i/rate));
   const auto out=effect.process(input,0.f);
   check(std::isfinite(out[0]) && out[1]==0.f,"Spectral glitch stereo isolation");
   if(i<int(rate*.039))check(out[0]==input,"Capture step should pass dry");
   if(i>rate*.15)energy+=std::pow(out[0]-input,2);
  }
  return energy;
 };
 const auto mid=difference(1800.);
 check(mid>rate*.0002 && difference(82.)<mid*.02,"Low fundamental disturbed by mid-band slicing");
 controls[0]=180.f;
 check(difference(180.)>8.*difference(3500.),"Spectral glitch tuning did not move the affected band");
 controls[9]=0.f;
 check(difference(180.)==0.,"Spectral glitch zero mix dry mismatch");
}

static void checkSympatheticStrings(double rate){
 AdvancedGridEffect effect(static_cast<int>(BlockType::SympatheticStrings));
 auto settings=advancedDefaults(effect.kind());
 settings[0]=57.f; // A3
 settings[2]=.6f;
 settings[4]=1.f;
 auto tail=[&](double hz,bool minor,double start){
  settings[1]=minor?1.f:0.f;
  effect.prepare(rate);
  effect.configure(settings);
  double energy=0.;
  for(int n=0;n<int(rate*(.5+start+.08));++n){
   const float in=n<int(.5*rate)?float(.3*std::sin(2.*timefx::pi*hz*n/rate)):0.f;
   const auto out=effect.process(in,0.f);
   check(std::isfinite(out[0]) && out[1]==0.f,"Resonator stereo isolation");
   if(n>=int(rate*(.5+start)))energy+=out[0]*out[0];
  }
  return energy;
 };
 const auto root=tail(220.,false,0.);
 check(root>rate*.0002 && root>15.*tail(233.08,false,0.),"Resonator tuning selectivity");
 check(tail(261.626,true,0.)>12.*tail(261.626,false,0.),"Minor third selection");
 check(tail(220.,false,.6)<root*.00001,"Resonator tail decay");
 settings[4]=0.f;
 effect.configure(settings);
 check(effect.process(.125f,-.25f)==std::array<float,2>{.125f,-.25f},"Resonator dry mix");
 effect.prepare(rate);
 settings[4]=1.f;
 effect.configure(settings);
 check(effect.process(0.f,0.f)==std::array<float,2>{},"Resonator restart");
}

static void checkFeedbackOvertone(double rate){
 AdvancedGridEffect effect(static_cast<int>(BlockType::FeedbackOvertone));
 effect.prepare(rate);
 auto controls=advancedDefaults(effect.kind());
 controls[2]=120.f;
 controls[3]=90.f;
 controls[4]=.8f;
 effect.configure(controls);
 auto measure=[&](float harmonic){
  controls[1]=harmonic;
  effect.configure(controls);
  effect.prepare(rate);
  double early=0.,late=0.,onSine=0.,onCosine=0.,offSine=0.,offCosine=0.;
  for(int i=0;i<static_cast<int>(rate*.72);++i){
   const double phase=2.*timefx::pi*220.*i/rate;
   const float source=.22f*static_cast<float>(std::sin(phase));
   const auto frame=effect.process(source,0.f);
   const double wet=frame[0]-source;
   check(std::isfinite(frame[0])&&frame[1]==0.f,"Overtone output leaked to a silent channel");
   if(i<rate*.10)early+=wet*wet;
   if(i>=rate*.50){
    late+=wet*wet;
    onSine+=wet*std::sin(phase*harmonic);onCosine+=wet*std::cos(phase*harmonic);
    offSine+=wet*std::sin(phase*(5.f-harmonic));offCosine+=wet*std::cos(phase*(5.f-harmonic));
   }
  }
  check(late>rate*.001&&early<late*.15,"The overtone did not bloom on a sustained note");
  check(std::hypot(onSine,onCosine)>20.*std::hypot(offSine,offCosine),
        "Harmonic control did not select the requested pitch");
 };
 measure(2.f);
 measure(3.f);
 double releaseEnergy=0.;
 for(int i=0;i<static_cast<int>(rate*1.7);++i){
  const auto frame=effect.process(0.f,0.f);
  if(i<rate*.1)releaseEnergy+=frame[0]*frame[0];
  if(i>rate*1.65)check(std::abs(frame[0])<.000001f,"Overtone continued after its release");
 }
 check(releaseEnergy>rate*.0001,"The overtone vanished immediately instead of releasing");
 controls[4]=0.f;
 effect.configure(controls);
 effect.prepare(rate);
 check(effect.process(.22f,-.15f)==std::array<float,2>{.22f,-.15f},"Zero amount altered the dry path");
 std::cout<<rate<<" Hz overtone: 440 and 660 Hz tracked from 220 Hz, followed by bounded release\n";
}

static void checkPetalAndVowel(double rate){
 AdvancedGridEffect cascade{static_cast<int>(BlockType::PetalCascade)};
 auto p=advancedDefaults(cascade.kind());
 p[0]=100.f;p[1]=12.f;p[2]=0.f;p[3]=14000.f;p[5]=1.f;
 cascade.prepare(rate);cascade.configure(p);
 double fundamentalX=0.,fundamentalY=0.,octaveX=0.,octaveY=0.;
 for(int i=0;i<int(rate);++i){
  const double angle=2.*timefx::pi*200.*i/rate;
  const auto frame=cascade.process(float(.15*std::sin(angle)),0.f);
  check(frame[1]==0.f,"Petal leaked into a silent side with feedback off");
  if(i>rate*.5){
   fundamentalX+=frame[0]*std::cos(angle);fundamentalY+=frame[0]*std::sin(angle);
   octaveX+=frame[0]*std::cos(2.*angle);octaveY+=frame[0]*std::sin(2.*angle);
  }
 }
 check(std::hypot(octaveX,octaveY)>rate*.015 &&
       std::hypot(octaveX,octaveY)>20.*std::hypot(fundamentalX,fundamentalY),
       "Petal did not transpose a sustained note by an octave");
 p[1]=0.f;p[2]=.6f;p[4]=1.f;cascade.configure(p);cascade.prepare(rate);
 double first=0.,second=0.;
 for(int i=0;i<int(rate*.35);++i){
  const auto frame=cascade.process(i==0?.5f:0.f,0.f);
  if(i<rate*.20)first+=frame[0]*frame[0];
  if(i>rate*.24)second+=frame[1]*frame[1];
 }
 check(first>.01&&second>.002,"Petal cross feedback lost the second repeat");
 AdvancedGridEffect vowel{static_cast<int>(BlockType::VowelCurrent)};
 auto v=advancedDefaults(vowel.kind());
 auto energy=[&](float mouth,float touch){
  v[0]=mouth;v[1]=touch;v[3]=10.f;v[4]=0.f;v[5]=1.f;
  vowel.configure(v);vowel.prepare(rate);
  double sum=0.;
  for(int i=0;i<int(rate*.25);++i){
   const float x=float(.32*std::sin(2.*timefx::pi*2350.*i/rate));
   const auto frame=vowel.process(x,0.f);
   check(frame[1]==0.f,"Vowel linked audio across channels");
   if(i>rate*.125)sum+=frame[0]*frame[0];
  }
  return sum;
 };
 const double closed=energy(0.f,0.f),open=energy(1.f,0.f),picked=energy(0.f,4.f);
 check(open>20.*closed&&picked>10.*closed,"Static or pick-driven vowel did not open the upper formant");
 for(auto* effect:{&cascade,&vowel}){
  auto dry=advancedDefaults(effect->kind());dry[5]=0.f;effect->configure(dry);
  check(effect->process(.21f,-.17f)==std::array<float,2>{.21f,-.17f},"New device zero mix altered dry signal");
 }
}

static void checkGlassArp(double rate){
 const int type=static_cast<int>(BlockType::GlassArp);
 auto controls=advancedDefaults(type);
 controls[0]=57.f;controls[2]=.8f;controls[3]=1.f;controls[4]=80.f;
 controls[5]=60.f;controls[6]=.5f;controls[7]=1.f;
 // At 150 BPM the half-beat is 200 ms. Independent impulses probe all
 // four steps; compare the ringing tail across the following clock edge.
 constexpr int intervals[4][4]={{0,3,7,10},{0,4,7,11},{0,2,7,12},{0,7,12,19}};
 for(int shape=0;shape<4;++shape){
  controls[1]=float(shape);
  for(int step=0;step<4;++step){
   AdvancedGridEffect effect{type};effect.prepare(rate);effect.configure(controls,150.f);
   const int strike=int(rate*(.2*step+.12));
   const double frequency=220.*std::exp2(intervals[shape][step]/12.);
   for(int i=0;i<strike;++i)effect.process(0.f,0.f);
   const double peak=effect.process(.5f,0.f)[0];
   check(peak>0.,"Glass Arp failed to excite");
   for(int i=1;i<int(.16*rate);++i){
    const auto frame=effect.process(0.f,0.f);
    const double expected=peak*std::pow(.001,i/(rate*.8))*std::cos(2.*timefx::pi*frequency*i/rate);
    check(std::abs(frame[0]-expected)<peak*.0001&&frame[1]==0.f,
          "Glass Arp voicing, host clock, stereo isolation or decay across a step diverged");
   }
  }
 }
 AdvancedGridEffect effect{type};effect.prepare(rate);controls[3]=0.f;effect.configure(controls);
 check(effect.process(.23f,-.32f)==std::array<float,2>{.23f,-.32f},"Glass Arp zero mix altered dry audio");
}

int main(){try{
 checkAdvancedEditorPages();
 checkTapeDriveBinding();
 checkDelayDuckingBinding();
 for(int type=firstAdvanced;type<=lastAdvanced;++type){
  PortableAudioEngine moved,reference;moved.prepare(8000);reference.prepare(8000);
  SignalGrid g;g.set(0,0,{(BlockType)type,true});std::array<bool,4> enabled{true,false,false,false};
  moved.configure(g,enabled);reference.configure(g,enabled);
  moved.prepareAdvancedSlot(0,0,type);reference.prepareAdvancedSlot(0,0,type);
  auto v=advancedDefaults(type);if(type==31)v[19]=1.f;check(validAdvanced(type,v),"Invalid defaults");
  auto invalid=v;invalid[0]=std::numeric_limits<float>::quiet_NaN();check(!validAdvanced(type,invalid),"NaN accepted");
  moved.configureAdvancedSlot(0,0,v,123,type==34?LayerLoom::Record:0);reference.configureAdvancedSlot(0,0,v,123,type==34?LayerLoom::Record:0);
  for(int i=0;i<4000;++i){
   if(i==1000&&type==34){moved.configureAdvancedSlot(0,0,v,123,LayerLoom::Record);reference.configureAdvancedSlot(0,0,v,123,LayerLoom::Record);check(moved.advancedStatus(0,0)==reference.advancedStatus(0,0),"Loop status diverged");}
   if(i==1500){check(moved.swapSlots(0,0,0,7),"Move failed");g.swap(0,0,0,7);moved.configure(g,enabled);moved.configureAdvancedSlot(0,7,v,123);}
   if(i==1600)moved.configureAdvancedSlot(0,7,invalid,123); // rejected without poisoning the live state
   const float x=i<1500?.15f*std::sin(i*.17f):0;float a[2]{x,-.5f*x},b[2]{x,-.5f*x};
   moved.process(a,1,2);reference.process(b,1,2);
   check(std::isfinite(a[0])&&std::isfinite(a[1]),"Nonfinite advanced output");
   check(a[0]==b[0]&&a[1]==b[1],"Moving effect changed its live DSP state");
  }
  GridBytes bytes=encodeGrid(g);SignalGrid decoded;check(decodeGrid(bytes,decoded)&&(int)decoded.get(0,7)->type==type,"Advanced type not serializable");
 }
 for(double rate:{44100.,48000.,96000.}){
  checkGlassArp(rate);
  checkPetalAndVowel(rate);
  checkGlitchRepeat(rate);
  checkFeedbackOvertone(rate);
  checkSympatheticStrings(rate);
  checkSpectralGlitch(rate);
  checkVoicings();
  checkChordalResonator(rate);
  checkStereoADT(rate);
  checkHighBandTamer(rate);
  checkAutoSwell(rate);
  checkOctaveFuzz(rate);
  checkGridTailDetail(rate);
  checkBassDrive(rate);
  checkStereoWidth(rate);
  checkStereoLinkedCompressor(rate);
  checkHarmonicTremolo(rate);
  checkSpringReverb(rate);
  checkGridPreDelayEndpoint(rate);
  checkNewEffectMonoGrid(rate);
 }
 checkNewDelayTempo(48000.,BlockType::ReverseDelay,6,7,8);
 checkNewDelayTempo(48000.,BlockType::TapeEcho,8,9,10);
 std::cout<<"PASS: all "<<lastAdvanced-firstAdvanced+1<<" advanced types preserve sample-identical tails/state through moves\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
