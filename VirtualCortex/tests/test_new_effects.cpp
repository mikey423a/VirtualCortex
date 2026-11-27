#include "DSP/PlateReverb.h"
#include "DSP/PolyphonicPitchShift.h"
#include "DSP/ReverseDelay.h"
#include "DSP/RotarySpeaker.h"
#include "DSP/TapeEcho.h"
#include <chrono>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using Frame=std::array<float,2>;
constexpr double pi=vc::timefx::pi;

void check(bool condition,const char* message) {
 if(!condition)throw std::runtime_error(message);
}

float tone(double cycles) {
 return static_cast<float>(std::sin(2*pi*cycles));
}

struct Band {
 void add(float sample,double cycles) {
  sine+=sample*std::sin(2*pi*cycles);
  cosine+=sample*std::cos(2*pi*cycles);
  ++count;
 }
 double amplitude() const {return 2.*std::hypot(sine,cosine)/count;}
 double sine=0.,cosine=0.;
 int count=0;
};

void checkPlate(double rate) {
 vc::PlateReverb shortPlate,longPlate,delayed,darker;
 shortPlate.prepare(rate);
 longPlate.prepare(rate);
 delayed.prepare(rate);
 darker.prepare(rate);
 shortPlate.configure(.4f,0.f,6500.f,.7f,1.f,1.f);
 longPlate.configure(3.6f,0.f,6500.f,.7f,1.f,1.f);
 delayed.configure(3.6f,20.f,6500.f,.7f,1.f,1.f);
 darker.configure(3.6f,0.f,1400.f,.7f,1.f,1.f);
 const int offset=static_cast<int>(rate*.02);
 std::vector<Frame> history(static_cast<std::size_t>(offset));
 double shortTail=0.,longTail=0.,side=0.,brightHigh=0.,darkHigh=0.;
 float previousBright=0.f,previousDark=0.f;
 for(int i=0;i<static_cast<int>(rate*1.5);++i){
  const float x=i==0?.7f:0.f;
  const auto brief=shortPlate.process(x,0.f);
  const auto late=longPlate.process(x,0.f);
  const auto later=delayed.process(x,0.f);
  const auto dark=darker.process(x,0.f);
  auto& delayedReference=history[static_cast<std::size_t>(i%offset)];
  check(later==delayedReference,"Plate pre-delay did not shift the entire wet impulse");
  delayedReference=late;
  if(i<static_cast<int>(rate*.02))check(late==Frame{},"Full-wet plate leaked dry");
  if(i>static_cast<int>(rate*.5)){
   shortTail+=brief[0]*brief[0];
   longTail+=late[0]*late[0];
  }
  side+=(late[0]-late[1])*(late[0]-late[1]);
  brightHigh+=(late[0]-previousBright)*(late[0]-previousBright);
  darkHigh+=(dark[0]-previousDark)*(dark[0]-previousDark);
  previousBright=late[0];
  previousDark=dark[0];
 }
 check(longTail>1.e-7&&longTail>30.*shortTail,"Plate Decay did not extend the tail");
 check(darkHigh<brightHigh*.6,"Plate Damping did not reduce high-frequency energy");
 check(side>1.e-4,"Plate wet output is not stereo");

 longPlate.prepare(rate);
 longPlate.configure(3.6f,0.f,6500.f,.7f,0.f,1.f);
 for(int i=0;i<static_cast<int>(rate*.1);++i){
  const auto output=longPlate.process(i==0?.2f:0.f,0.f);
  check(output[0]==output[1],"Plate width zero did not collapse the wet signal");
 }
 longPlate.prepare(rate);
 longPlate.configure(3.6f,0.f,6500.f,.7f,1.f,0.f);
 check(longPlate.process(.3f,-.12f)==Frame{.3f,-.12f},"Plate zero mix changed dry signal");
 std::cout<<"plate "<<rate<<" Hz tail energy "<<shortTail<<" -> "<<longTail
          <<", bright/dark difference energy "<<brightHigh<<" / "<<darkHigh<<'\n';
}

void checkPreDelayCrossfade(double rate) {
 vc::PlateReverb fixed,glide,fade;
 const auto settings=[](vc::PlateReverb& effect,float delay){
  effect.configure(.8f,delay,4400.f,.65f,1.f,1.f);
 };
 for(auto* effect:{&fixed,&glide,&fade}){
  effect->prepare(rate);
  settings(*effect,0.f);
 }
 fade.setPreDelayCrossfade(true);
 const int change=static_cast<int>(rate*.45);
 const int end=change+static_cast<int>(rate*.2);
 double glideError=0.,fadeError=0.,wetEnergy=0.;
 for(int i=0;i<end;++i){
  if(i==change){
   settings(glide,100.f);
   settings(fade,100.f);
  }
  // The two fixed taps have the same phase for these carriers. This
  // isolates the pitch error from moving a read head during the change.
  const float left=.2f*tone(400.*i/rate),right=.16f*tone(700.*i/rate);
  const auto a=fixed.process(left,right);
  const auto b=glide.process(left,right);
  const auto c=fade.process(left,right);
  if(i<change)continue;
  for(int ch=0;ch<2;++ch){
   glideError+=(a[ch]-b[ch])*(a[ch]-b[ch]);
   fadeError+=(a[ch]-c[ch])*(a[ch]-c[ch]);
   wetEnergy+=a[ch]*a[ch];
  }
 }
 check(wetEnergy>.1&&glideError>wetEnergy*.025,"Pre-delay motion test did not exercise the glide");
 check(fadeError<wetEnergy*1.e-5&&fadeError<glideError*1.e-4,"Fixed-head pre-delay shift altered the phase-matched tones");
 std::cout<<"pre-delay "<<rate<<" Hz relative wet error glide "<<glideError/wetEnergy
          <<", crossfade "<<fadeError/wetEnergy<<'\n';
}

void checkPreDelayRetarget(double rate,bool pitched) {
 vc::PlateReverb rapid(pitched),reference(pitched);
 const auto settings=[](vc::PlateReverb& effect,float delay){
  effect.configure(2.2f,delay,5200.f,.5f,1.f,.85f,12.f,.5f,6200.f);
 };
 for(auto* effect:{&rapid,&reference}){
  effect->prepare(rate);
  effect->setPreDelayCrossfade(true);
  settings(*effect,18.f);
 }
 const int length=static_cast<int>(std::lround(rate*.03));
 const int change=static_cast<int>(rate*.25);
 for(int i=0;i<change+4*length;++i){
  if(i==change){settings(rapid,170.f);settings(reference,170.f);}
  if(i==change+length/4)settings(rapid,1.f);
  if(i==change+length/2)settings(rapid,250.f);
  if(i==change+length)settings(reference,250.f);
  if(i==change+length+3)rapid.setPreDelayCrossfade(false);
  if(i==change+2*length)reference.setPreDelayCrossfade(false);
  const auto left=.13f*tone(333.*i/rate),right=.07f*tone(477.*i/rate);
  const auto actual=rapid.process(left,right);
  const auto expected=reference.process(left,right);
  check(std::isfinite(actual[0])&&std::isfinite(actual[1]),"Pre-delay retarget produced non-finite audio");
  check(actual==expected,"Rapid edits or disabling crossfade interrupted the in-progress fade");
 }
 // A restart must snap directly to the saved delay and clear the old tail.
 rapid.prepare(rate);
 reference.prepare(rate);
 rapid.setPreDelayCrossfade(true);
 reference.setPreDelayCrossfade(false);
 for(int i=0;i<static_cast<int>(rate*.5);++i){
  const float input=i==10?.7f:0.f;
  check(rapid.process(input,0.f)==reference.process(input,0.f),"Pre-delay retained a fade after restart");
 }

 // A pre-delay change during an already ringing tail should not restart
 // or attenuate the tank when both pre-delay taps contain silence.
 rapid.prepare(rate);
 reference.prepare(rate);
 settings(rapid,0.f);
 settings(reference,0.f);
 const int tailChange=static_cast<int>(rate*.36);
 for(int i=0;i<tailChange+2*length;++i){
  if(i==tailChange)settings(rapid,250.f);
  const float input=i==10?.7f:0.f;
  const auto actual=rapid.process(input,0.f);
  const auto expected=reference.process(input,0.f);
  check(std::abs(actual[0]-expected[0])<1.e-6f&&std::abs(actual[1]-expected[1])<1.e-6f,
        "Pre-delay edit disturbed the established tail");
 }
}

void checkShimmer(double rate) {
 vc::PlateReverb plate,neutral(true),pitched(true);
 for(auto* effect:{&plate,&neutral,&pitched})effect->prepare(rate);
 plate.configure(5.f,0.f,8000.f,.6f,1.f,1.f);
 neutral.configure(5.f,0.f,8000.f,.6f,1.f,1.f,12.f,0.f,12000.f);
 pitched.configure(5.f,0.f,8000.f,.6f,1.f,1.f,12.f,1.f,12000.f);
 constexpr double frequency=330.;
 Band oldOctave,newOctave;
 for(int i=0;i<static_cast<int>(rate*1.2);++i){
  const double seconds=i/rate;
  const float x=seconds<.4?.2f*tone(frequency*seconds):0.f;
  const auto dryShimmer=neutral.process(x,.4f*x);
  const auto unpitched=plate.process(x,.4f*x);
  const auto shifted=pitched.process(x,.4f*x);
  check(dryShimmer==unpitched,"Zero pitched feedback no longer matches the plate");
  if(seconds>.18&&seconds<.39){
   oldOctave.add(unpitched[0],2*frequency*seconds);
   newOctave.add(shifted[0],2*frequency*seconds);
  }
 }
 check(newOctave.amplitude()>.0005&&newOctave.amplitude()>oldOctave.amplitude()*3.,
       "Shimmer did not add the selected octave");

 pitched.prepare(rate);
 pitched.configure(12.f,0.f,14000.f,1.f,1.5f,1.f,-12.f,1.f,14000.f);
 double early=0.,late=0.;
 for(int i=0;i<static_cast<int>(rate*15);++i){
  const double seconds=i/rate;
  const float x=seconds<.1?.6f*tone(frequency*seconds):0.f;
  if(i==static_cast<int>(rate*.2))pitched.configure(12.f,200.f,14000.f,1.f,1.5f,1.f,12.f,1.f,14000.f);
  const auto output=pitched.process(x,-x*.5f);
  check(std::abs(output[0])<1.5f&&std::abs(output[1])<1.5f,"Maximum Shimmer feedback ran away");
  if(seconds>.15&&seconds<.65)early+=output[0]*output[0];
  if(seconds>14.5)late+=output[0]*output[0];
 }
 check(early>1.e-3&&late<early*1.e-6,"Maximum Shimmer feedback did not decay");
 std::cout<<"shimmer "<<rate<<" Hz octave amplitude "<<oldOctave.amplitude()<<" -> "
          <<newOctave.amplitude()<<", max tail energy "<<early<<" -> "<<late<<'\n';
}

void checkRotary(double rate) {
 vc::RotarySpeaker speaker,wide;
 for(auto* effect:{&speaker,&wide})effect->prepare(rate);
 speaker.configure(.9f,5.8f,.45f,850.f,1.f,1.f,0.f,1.f,0.f);
 wide.configure(.9f,5.8f,.45f,850.f,1.f,1.f,1.f,1.f,0.f);
 Band slow,wrongSlow,fast,wrongFast;
 float previous=0.f,largestJump=0.f;
 double stereoDifference=0.;
 for(int i=0;i<static_cast<int>(rate*9);++i){
  const double seconds=i/rate;
  const float input=.22f*tone(553.*seconds);
  if(i==static_cast<int>(rate*4))
   speaker.configure(.9f,5.8f,.45f,850.f,1.f,1.f,0.f,1.f,1.f);
  const auto output=speaker.process(input,input,true);
  const auto stereoOutput=wide.process(input,input,true);
  check(output[0]==output[1],"Rotary zero spread decorrelated identical channels");
  stereoDifference+=(stereoOutput[0]-stereoOutput[1])*(stereoOutput[0]-stereoOutput[1]);
  if(seconds>1.&&seconds<3.9){
   slow.add(output[0],(553.+.9)*seconds);
   wrongSlow.add(output[0],(553.+5.8)*seconds);
  }
  if(seconds>6.&&seconds<8.9){
   fast.add(output[0],(553.+5.8)*seconds);
   wrongFast.add(output[0],(553.+.9)*seconds);
  }
  if(seconds>3.97&&seconds<4.03)largestJump=std::max(largestJump,std::abs(output[0]-previous));
  previous=output[0];
 }
 check(stereoDifference>1.,"Rotary stereo spread made no audible-band difference");
 check(slow.amplitude()>.015&&slow.amplitude()>3.*wrongSlow.amplitude(),"Rotary slow sidebands missing");
 check(fast.amplitude()>.015&&fast.amplitude()>3.*wrongFast.amplitude(),"Rotary fast sidebands missing after ramp");
 check(largestJump<.12f,"Rotary speed switch introduced a discontinuity");

 speaker.prepare(rate);
 speaker.configure(.9f,5.8f,.45f,850.f,1.f,1.f,1.f,0.f,1.f);
 check(speaker.process(.18f,-.36f,true)==Frame{.18f,-.36f},"Rotary zero mix changed dry signal");
 std::cout<<"rotary "<<rate<<" Hz slow/fast sideband amplitude "<<slow.amplitude()<<" / "
          <<fast.amplitude()<<", switch max step "<<largestJump<<'\n';
}

void checkReverse(double rate) {
 vc::ReverseDelay reverse,repeats;
 reverse.prepare(rate);
 repeats.prepare(rate);
 reverse.configure(100.f,0.f,.65f,16000.f,1.f,1.f);
 repeats.configure(100.f,.66f,.65f,16000.f,1.f,1.f);
 const int length=2*static_cast<int>(std::lround(rate*.05));
 const int firstStrike=length/8,secondStrike=3*length/8;
 const int firstEcho=2*length-secondStrike,secondEcho=2*length-firstStrike;
 double tail=0.;
 for(int i=0;i<8*length;++i){
  const float x=i==firstStrike?.7f:i==secondStrike?-.6f:0.f;
  const auto y=reverse.process(x,0.f);
  const auto z=repeats.process(x,0.f);
  if(i<firstEcho)check(y==Frame{},"Reverse delay was not causal or leaked dry");
  if(i==firstEcho)check(y[0]<-.02f,"The later strike was not heard first in reverse");
  if(i==secondEcho)check(y[0]>.03f,"The earlier strike was not heard second in reverse");
  check(y[1]==0.f&&z[1]==0.f,"Reverse delay leaked across channels at unity width");
  if(i>3*length)tail+=z[0]*z[0];
 }
 check(tail>.001,"Reverse delay feedback did not generate further repeats");
 double maximumJump=0.;
 float previous=0.f;
 for(int i=0;i<8*length;++i){
  if(i==3*length)repeats.configure(1800.f,.88f,1.f,18000.f,1.5f,1.f);
  if(i==3*length+int(rate*.005))repeats.configure(25.f,.88f,1.f,18000.f,1.5f,1.f);
  const auto y=repeats.process(.17f*tone(i*220./rate),.1f*tone(i*329./rate));
  check(std::abs(y[0])<2.f&&std::abs(y[1])<2.f,"Reverse time automation diverged");
  if(i>3*length-16&&i<4*length)maximumJump=std::max(maximumJump,static_cast<double>(std::abs(y[0]-previous)));
  previous=y[0];
 }
 check(maximumJump<.16,"Reverse time transition jumped");
 reverse.prepare(rate);
 reverse.configure(100.f,.3f,.65f,16000.f,1.f,0.f);
 check(reverse.process(.18f,-.36f)==Frame{.18f,-.36f},"Reverse delay zero mix changed dry signal");
 std::cout<<"reverse "<<rate<<" Hz echo order frames "<<firstEcho<<" / "<<secondEcho
          <<", time transition max step "<<maximumJump<<'\n';
}

void checkLongestDelayBuffers(double rate) {
 vc::ReverseDelay reverse;
 vc::TapeEcho tape;
 reverse.prepare(rate);
 tape.prepare(rate);
 reverse.configure(2000.f,.88f,1.f,18000.f,1.5f,1.f);
 tape.configure(2000.f,.94f,24.f,14000.f,1.f,1.f,1.f,1.f);
 double reverseEnergy=0.,tapeEnergy=0.;
 for(int i=0;i<static_cast<int>(rate*6.1);++i){
  const double seconds=i/rate;
  const float x=seconds<2.?.2f*tone(220.*seconds):0.f;
  const auto backwards=reverse.process(x,-x);
  const auto echoed=tape.process(x,-x);
  for(float y:backwards)check(std::abs(y)<2.f,"Reverse delay at maximum time exceeded bounds");
  for(float y:echoed)check(std::abs(y)<2.f,"Tape echo at maximum time exceeded bounds");
  if(seconds>2.){
   reverseEnergy+=backwards[0]*backwards[0];
   tapeEnergy+=echoed[0]*echoed[0];
  }
 }
 check(reverseEnergy>1.&&tapeEnergy>1.,"A delay lost wet audio at maximum time");
}

void checkTape(double rate) {
 vc::TapeEcho clean,driven,moving;
 for(auto* effect:{&clean,&driven,&moving})effect->prepare(rate);
 clean.configure(100.f,.72f,0.f,4200.f,0.f,0.f,0.f,1.f);
 driven.configure(100.f,.72f,24.f,4200.f,0.f,0.f,0.f,1.f);
 moving.configure(100.f,.72f,0.f,4200.f,1.f,1.f,1.f,1.f);
 const int delay=static_cast<int>(rate*.1);
 float first=0.f,second=0.f,drivenFirst=0.f;
 double firstRoughness=0.,secondRoughness=0.,stereoDifference=0.;
 for(int i=0;i<4*delay;++i){
  const float x=i==0?.8f:0.f;
  const auto y=clean.process(x,0.f);
  const auto z=driven.process(x,0.f);
  const auto w=moving.process(x,x);
  if(i<delay)check(y==Frame{},"Tape echo leaked dry before first repeat");
  if(i==delay){first=y[0];drivenFirst=z[0];}
  if(i==2*delay)second=y[0];
  if(i>=delay&&i<delay+64)firstRoughness+=y[0]*y[0];
  if(i>=2*delay&&i<2*delay+64)secondRoughness+=y[0]*y[0];
  stereoDifference+=(w[0]-w[1])*(w[0]-w[1]);
  check(y[1]==0.f&&z[1]==0.f,"Tape tracks unexpectedly share feedback");
 }
 check(first>.1f&&second>0.f&&second<.75f*first,"Tape echo feedback repeat too weak or too strong");
 check(drivenFirst<first*.5f,"Tape Drive did not round the transient");
 check(secondRoughness<firstRoughness*.5,"Tape feedback did not darken/attenuate the second repeat");
 check(stereoDifference>.01,"Tape spread and modulation produced identical tracks");

 for(int i=0;i<6*delay;++i){
  if(i==delay)moving.configure(2000.f,.94f,12.f,14000.f,1.f,1.f,1.f,1.f);
  if(i==2*delay)moving.configure(25.f,.94f,12.f,14000.f,1.f,1.f,1.f,1.f);
  const auto x=moving.process(.25f*tone(i*220./rate),0.f);
  check(std::abs(x[0])<2.f&&std::abs(x[1])<2.f,"Tape speed automation diverged");
 }
 moving.prepare(rate);
 moving.configure(1900.f,.94f,24.f,14000.f,1.f,1.f,1.f,1.f);
 for(int i=0;i<delay;++i)
  check(moving.process(0.f,0.f)==Frame{},"Tape prepare left samples behind");
 moving.configure(2000.f,.94f,24.f,14000.f,1.f,1.f,1.f,0.f);
 for(int i=0;i<6*delay;++i)moving.process(0.f,0.f);
 check(moving.process(.18f,-.36f)==Frame{.18f,-.36f},"Tape echo zero mix changed dry signal");
 std::cout<<"tape "<<rate<<" Hz first/repeated/driven transient "
          <<first<<" / "<<second<<" / "<<drivenFirst<<'\n';
}

void checkTapeSmoothDrive(double rate) {
 vc::TapeEcho classic,smoothed;
 for(auto* effect:{&classic,&smoothed}){
  effect->prepare(rate);
  effect->configure(40.f,0.f,24.f,14000.f,0.f,0.f,0.f,1.f);
 }
 smoothed.setSmoothDrive(true);

 // Fractional Nyquist test: the third harmonic folds to .46 * rate
 // and the fifth to .10 * rate. Ratios are normalized to each output's
 // fundamental, so a reduction cannot come from turning it down.
 constexpr double carrier=.18,thirdFold=.46,fifthFold=.10;
 std::array<Band,3> original{},averaged{};
 for(int i=0;i<static_cast<int>(rate*.6);++i){
  const float x=.8f*tone(carrier*i);
  const auto a=classic.process(x,0.f);
  const auto b=smoothed.process(x,0.f);
  check(a[1]==0.f&&b[1]==0.f,"Smooth Drive leaked into the silent tape track");
  if(i<static_cast<int>(rate*.3))continue;
  for(std::size_t line=0;line<original.size();++line){
   constexpr std::array<double,3> frequencies{carrier,thirdFold,fifthFold};
   original[line].add(a[0],frequencies[line]*i);
   averaged[line].add(b[0],frequencies[line]*i);
  }
 }
 const auto carrierClassic=original[0].amplitude(),carrierSmooth=averaged[0].amplitude();
 check(carrierSmooth>.8*carrierClassic&&carrierSmooth>.04,"Smooth Drive excessively attenuated the carrier");
 const double third=(averaged[1].amplitude()/carrierSmooth)/(original[1].amplitude()/carrierClassic);
 const double fifth=(averaged[2].amplitude()/carrierSmooth)/(original[2].amplitude()/carrierClassic);
 check(third<.67&&fifth<.07,"Smooth Drive did not sufficiently reduce the folded components");
 std::cout<<"tape Smooth Drive "<<rate<<" Hz fold reduction "<<-20*std::log10(third)
          <<" dB / "<<-20*std::log10(fifth)<<" dB\n";

 classic.prepare(rate);
 smoothed.prepare(rate);
 for(auto* effect:{&classic,&smoothed})
  effect->configure(40.f,.65f,0.f,14000.f,0.f,0.f,0.f,1.f);
 for(int i=0;i<static_cast<int>(rate*.15);++i){
  const float x=.2f*tone(1280.*i/rate);
  check(classic.process(x,0.f)==smoothed.process(x,0.f),"Smooth Drive modified zero-drive audio");
 }
 smoothed.configure(30.f,.94f,24.f,14000.f,.8f,.7f,1.f,1.f);
 const int stop=static_cast<int>(rate*.24);
 std::array<float,2> previous{};
 double early=0.,late=0.;
 for(int i=0;i<static_cast<int>(rate*2.5);++i){
  if(i<stop&&i%293==0)smoothed.setSmoothDrive((i/293)%3!=0);
  if(i==stop)smoothed.setSmoothDrive(true);
  if(i==stop+50)smoothed.configure(30.f,.94f,.01f,14000.f,.8f,.7f,1.f,1.f);
  const float x=i<stop?.2f*tone(769.*i/rate):0.f;
  const auto y=smoothed.process(x,-.4f*x);
  for(std::size_t ch=0;ch<y.size();++ch)
   check(std::abs(y[ch])<1.f&&std::abs(y[ch]-previous[ch])<.25f,"Tape drive automation diverged");
  if(i>stop&&i<stop+static_cast<int>(rate*.12))early+=y[0]*y[0];
  if(i>static_cast<int>(rate*2.25))late+=y[0]*y[0];
  previous=y;
 }
 check(early>1.e-4&&late<early*.01,"Smooth Drive did not retain a decaying feedback tail");
 smoothed.prepare(rate);
 for(int i=0;i<static_cast<int>(rate*.07);++i)
  check(smoothed.process(0.f,0.f)==Frame{},"Smooth Drive restart retained the tape history");
}

template<class Effect,class Configure>
void checkDelayDucking(double rate,const char* name,Configure configure) {
 Effect original,quick,slow;
 for(auto* delay:{&original,&quick,&slow}){
  delay->prepare(rate);
  configure(*delay,1.f);
 }
 quick.setDucking(1.f,25.f);
 slow.setDucking(1.f,850.f);
 double body=0.,attenuated=0.,recovery=0.,quickRecovery=0.,slowRecovery=0.,tail=0.;
 int linkedFrames=0;
 for(int i=0;i<static_cast<int>(rate*1.7);++i){
  const double t=i/rate;
  const float left=t<.64?.41f*tone(473.*t):0.f;
  const float right=t<.8?.62f*tone(361.*t):0.f;
  if(i==static_cast<int>(rate*1.02))slow.setDucking(0.f,850.f);
  const auto dryRun=original.process(left,right);
  const auto a=quick.process(left,right),b=slow.process(left,right);
  if(t>.65&&t<.75){
   body+=dryRun[0]*dryRun[0]+dryRun[1]*dryRun[1];
   attenuated+=b[0]*b[0]+b[1]*b[1];
   if(std::abs(dryRun[0])>.005f&&std::abs(dryRun[1])>.005f){
    check(std::abs(b[0]/dryRun[0]-b[1]/dryRun[1])<.0001f,
          "Delay wet gain differs between channels with right-only input");
    ++linkedFrames;
   }
  }
  if(t>.92&&t<.99){
   recovery+=dryRun[0]*dryRun[0];
   quickRecovery+=a[0]*a[0];
   slowRecovery+=b[0]*b[0];
  }
  if(t>1.45){
   check(b==dryRun,"Turning ducking off revealed altered feedback memory");
   tail+=dryRun[0]*dryRun[0];
  }
 }
 check(linkedFrames>20&&body>.1&&attenuated<body*.12,"Delay did not duck both outputs under playing");
 check(recovery>1.e-4&&quickRecovery>recovery*.65&&slowRecovery<recovery*.2,
       "Ducking release did not keep the slower wet recovery");
 check(tail>1.e-7,"Feedback comparison never exercised the tail");
 std::cout<<name<<" duck "<<rate<<" Hz active "<<10.*std::log10(attenuated/body)
          <<" dB, recovery fast/slow "<<10.*std::log10(quickRecovery/recovery)<<" / "
          <<10.*std::log10(slowRecovery/recovery)<<" dB\n";

 slow.prepare(rate);
 slow.setDucking(1.f,850.f);
 configure(slow,0.f);
 for(int i=0;i<static_cast<int>(rate*.45);++i){
  const float x=.18f*tone(330.*i/rate);
  check(slow.process(x,-.4f*x)==Frame{x,-.4f*x},"Ducking changed zero-mix dry signals");
 }
}

void checkPitch(double rate,float semitones,bool lowChord=false,bool shortDelay=false) {
 vc::PolyphonicPitchShift shifted(shortDelay);
 shifted.prepare(rate);
 shifted.configure(semitones,1.f,shortDelay);
 const std::array<double,3> notes=lowChord
     ?std::array<double,3>{61.735412657,92.498605677,123.470825314}
     :std::array<double,3>{220.,329.6275569,493.8833013};
 std::array<Band,3> pitched{},dry{};
 const double ratio=std::exp2(semitones/12.);
 const auto latency=shifted.wetLatencySamples(shortDelay);
 if(shortDelay){
  check(latency*8==shifted.wetLatencySamples()*5,"Unexpected shorter pitch processing window");
 }else{
  check(latency/rate>=.03&&latency/rate<=.065,"Unexpected pitch processing window");
 }
 float rightPeak=0.f;
 double total=0.;
 for(int i=0;i<static_cast<int>(rate*1.4);++i){
  const double seconds=i/rate;
  float x=0.f;
  for(double frequency:notes)x+=.1f*tone(frequency*seconds);
  const auto y=shifted.process(x,0.f);
  check(std::abs(y[0])<1.f&&std::abs(y[1])<1.f,"Pitch shifter was unstable");
  rightPeak=std::max(rightPeak,std::abs(y[1]));
  if(seconds>.3){
   total+=y[0]*y[0];
   for(std::size_t j=0;j<notes.size();++j){
    pitched[j].add(y[0],notes[j]*ratio*seconds);
    dry[j].add(y[0],notes[j]*seconds);
   }
  }
 }
 check(rightPeak==0.f,"Pitch shifter leaked into the quiet channel");
 check(total>10.,"Pitch shifter wet output too weak");
 for(std::size_t j=0;j<notes.size();++j){
  check(pitched[j].amplitude()>.055,"Pitch shifter lost a chord voice");
  // A transposed voice can land on a note from the original chord.
  const bool overlaps=std::any_of(notes.begin(),notes.end(),[&](double other){
   return std::abs(other*ratio-notes[j])<1.;
  });
  if(!overlaps)check(dry[j].amplitude()<.025,"Pitch shift has excessive dry-frequency content");
 }
 shifted.prepare(rate);
 shifted.configure(0.f,1.f);
 check(shifted.process(.2f,-.3f)==Frame{.2f,-.3f},"Zero-semitone pitch shift changed dry signal");
 shifted.prepare(rate);
 shifted.configure(-12.f,0.f);
 check(shifted.process(.2f,-.3f)==Frame{.2f,-.3f},"Zero-mix pitch shift changed dry signal");
 std::cout<<"pitch "<<rate<<" Hz "<<semitones<<" st nominal "<<1000.*latency/rate
          <<" ms wet delay ("<<(shortDelay?"shorter":"standard")<<"), "<<(lowChord?"low ":"")<<"chord amplitudes "<<pitched[0].amplitude()<<" / "<<pitched[1].amplitude()
          <<" / "<<pitched[2].amplitude()<<'\n';
}

void checkPitchNyquist(bool shortDelay=false) {
 constexpr double rate=48000.;
 vc::PolyphonicPitchShift shift(shortDelay);
 shift.prepare(rate);
 shift.configure(12.f,1.f,shortDelay);
 Band expected,folded;
 for(int i=0;i<48000;++i){
  const double seconds=i/rate;
  const float x=.12f*tone(440.*seconds)+.12f*tone(17000.*seconds);
  const auto output=shift.process(x,0.f);
  if(i>12000){
   expected.add(output[0],880.*seconds);
   folded.add(output[0],14000.*seconds);
  }
 }
 check(expected.amplitude()>.09&&folded.amplitude()<.001,"Pitch conversion folded an above-Nyquist voice");
 std::cout<<"pitch octave-up low voice "<<expected.amplitude()
          <<", at 14 kHz fold frequency "<<folded.amplitude()<<'\n';
}

void checkPitchLatency(double rate) {
 vc::PolyphonicPitchShift standard,shorter(true);
 standard.prepare(rate);
 shorter.prepare(rate);
 constexpr float almostUnison=.0001f;
 standard.configure(almostUnison,1.f);
 shorter.configure(almostUnison,1.f,true);
 const auto earlier=shorter.wetLatencySamples(true),later=standard.wetLatencySamples();
 // Three separated, FFT-bin-centred tones probe the wet path. At almost
 // unison, transposition is too small to affect the comparison appreciably.
 std::vector<float> input(static_cast<std::size_t>(rate*.27));
 double errors[2][3]{},referenceEnergy=0.;
 for(std::size_t i=0;i<input.size();++i){
  const auto phase=static_cast<double>(i)/(2*later);
  input[i]=.08f*(tone(31*phase)+tone(127*phase)+tone(211*phase));
  const float result[]{standard.process(input[i],0.f)[0],shorter.process(input[i],0.f)[0]};
  if(i<3*later)continue;
  referenceEnergy+=input[i]*input[i];
  const std::size_t delay[]{later,earlier};
  for(std::size_t path=0;path<2;++path){
   for(std::size_t offset=0;offset<3;++offset){
    const float difference=result[path]-input[i-delay[path]+offset-1];
    errors[path][offset]+=difference*difference;
   }
  }
 }
 for(const auto& path:errors){
  check(path[1]<referenceEnergy*.005,"Selected pitch latency does not align the rendered signal");
  check(path[1]<.12*std::min(path[0],path[2]),"Pitch latency misaligned by a frame");
 }
 std::cout<<"pitch alignment "<<rate<<" Hz "<<later<<" -> "<<earlier<<" frames; normalized error "
          <<errors[0][1]/referenceEnergy<<" / "<<errors[1][1]/referenceEnergy<<'\n';
}

void checkShortDelayToggle() {
 constexpr double rate=48000.;
 constexpr int switchSample=12000,fadeSamples=960;
 constexpr int reverseAt=500;
 vc::PolyphonicPitchShift standard,shorter(true),live(true);
 for(auto* p:{&standard,&shorter,&live})p->prepare(rate);
 standard.configure(-2.f,1.f);
 shorter.configure(-2.f,1.f,true);
 live.configure(-2.f,1.f);
 Frame previous{};
 float maximum=0.f;
 double differenceEnergy=0.;
 for(int i=0;i<2*switchSample;++i){
  if(i==switchSample||i==switchSample+2*fadeSamples)live.configure(-2.f,1.f,true);
  if(i==switchSample+reverseAt||i==switchSample+4*fadeSamples)live.configure(-2.f,1.f,false);
  const float l=.16f*tone(440.*i/rate),r=.09f*tone(287.*i/rate);
  const auto a=standard.process(l,r),b=shorter.process(l,r),y=live.process(l,r);
  const int age=i-switchSample;
  if(age<0|| (age>=2*reverseAt&&age<2*fadeSamples)||age>=5*fadeSamples)
   check(y==a,"Shorter Delay did not restore the standard path exactly");
  if(age>=3*fadeSamples&&age<4*fadeSamples)
   check(y==b,"Shorter Delay did not reach the continuously running shorter path exactly");
  if(age>=0&&age<5*fadeSamples){
   maximum=std::max(maximum,std::abs(y[0]-previous[0]));
   differenceEnergy+=(a[0]-y[0])*(a[0]-y[0]);
  }
  previous=y;
 }
 check(differenceEnergy>1.,"Shorter Delay toggle failed to select different output");
 check(maximum<.045f,"Shorter Delay toggle introduced a large discontinuity in the sustained fixture");
 live.prepare(rate);
 live.configure(-12.f,0.f,true);
 for(int i=0;i<4000;++i)
  check(live.process(.2f,-.3f)==Frame{.2f,-.3f},"Shorter Delay changed the zero-mix dry path");
 std::cout<<"pitch delay toggle max sample step "<<maximum<<"; reversal and both endpoints matched\n";
}

void checkPitchRouting(bool shortDelay) {
 constexpr double rate=48000.;
 vc::PolyphonicPitchShift stereo(true),routed(true);
 for(auto* effect:{&stereo,&routed}){
  effect->prepare(rate);
  effect->configure(-5.f,1.f,shortDelay);
 }
 for(int i=0;i<48000;++i){
  const float left=.16f*tone(440.*i/rate);
  const bool isMono=i>=14000&&i<25317;
  // First diverge from identical stereo, then pass identical samples for
  // the mono section so both input histories are directly comparable.
  const float right=i<7123||isMono?left:.11f*tone(287.*i/rate);
  const auto reference=stereo.process(left,right);
  const auto switched=routed.process(left,right,!isMono);
  check(reference[0]==switched[0],"Routing mode switch changed the pitch left channel");
  if(isMono)check(switched[0]==switched[1],"Pitch mono output did not duplicate the left channel");
  else check(reference[1]==switched[1],"Pitch right channel lost spectral history after mono routing");
 }
}

void checkPitchTransitions() {
 constexpr double rate=48000.;
 vc::PolyphonicPitchShift a;
 a.prepare(rate);
 a.configure(-12.f,1.f);
 double maximumBlockMs=0.,maximumStep=0.,right=0.;
 const auto begin=std::chrono::steady_clock::now();
 float previous=0.f;
 for(int block=0;block<750;++block){
  if(block==128)a.configure(7.f,1.f);
  if(block==512)a.configure(-5.f,.6f);
  const auto start=std::chrono::steady_clock::now();
  for(int sample=0;sample<128;++sample){
   const double seconds=(128*block+sample)/rate;
   const auto output=a.process(.11f*tone(440.*seconds),.15f*tone(392.*seconds));
   check(std::abs(output[0])<.5f&&std::abs(output[1])<.5f,"Pitch automation diverged");
   maximumStep=std::max(maximumStep,static_cast<double>(std::abs(output[0]-previous)));
   right+=output[1]*output[1];
   previous=output[0];
  }
  const auto duration=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  maximumBlockMs=std::max(maximumBlockMs,duration);
 }
 const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
 check(right>100.&&maximumStep<.3,"Pitch automation broke channel output or produced a large step");
 a.prepare(rate);
 for(int i=0;i<3000;++i)check(a.process(0.f,0.f)==Frame{},"Pitch restart left spectral history");
 std::cout<<"pitch stereo automation 2 s render "<<elapsed<<" ms total, max 128-frame block "
          <<maximumBlockMs<<" ms, max sample step "<<maximumStep<<'\n';
}
}

int main() {
 try{
  for(double rate:{44100.,48000.,96000.}){
   checkPlate(rate);
   checkPreDelayCrossfade(rate);
   checkPreDelayRetarget(rate,false);
   checkPreDelayRetarget(rate,true);
   checkShimmer(rate);
   checkRotary(rate);
   checkReverse(rate);
   checkTape(rate);
   checkTapeSmoothDrive(rate);
   checkDelayDucking<vc::ReverseDelay>(rate,"reverse",[](auto& delay,float mix){
    delay.configure(85.f,.84f,.65f,9000.f,1.f,mix);
   });
   checkDelayDucking<vc::TapeEcho>(rate,"tape",[](auto& delay,float mix){
    delay.configure(55.f,.91f,6.f,9000.f,0.f,0.f,0.f,mix);
   });
   checkPitch(rate,-5.f);
   checkPitch(rate,-5.f,true,true);
   checkPitchLatency(rate);
  }
  checkLongestDelayBuffers(8000.);
  checkLongestDelayBuffers(192000.);
  checkPitch(48000.,12.f);
  checkPitch(48000.,-12.f);
  checkPitch(48000.,-2.f,true);
  checkPitch(48000.,-5.f,true);
  checkPitchNyquist();
  checkPitchNyquist(true);
  checkShortDelayToggle();
  checkPitchRouting(false);
  checkPitchRouting(true);
  checkPitchTransitions();
  std::cout<<"PASS: all six new processors\n";
 }catch(const std::exception& error){
  std::cerr<<error.what()<<'\n';
  return 1;
 }
}
