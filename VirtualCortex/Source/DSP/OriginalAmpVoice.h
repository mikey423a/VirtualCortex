#pragma once
#include "TimeEffectPrimitives.h"
#include <array>

namespace vc {
// Two original guitar preamp and power-stage voices. Speaker shaping belongs
// to a separate Cabinet block or IR.
class OriginalAmpVoice {
 struct HalfBand {
  void push(float sample) noexcept {
   if(++position==samples.size())position=0;
   samples[position]=sample;
  }

  float filtered() const noexcept {
   return .5f*at(8)
       -.00357721924f*(at(1)+at(15))
       +.0208017836f*(at(3)+at(13))
       -.0728529197f*(at(5)+at(11))
       +.305628355f*(at(7)+at(9));
  }

 private:
  float at(std::size_t distance) const noexcept {
   return samples[position>=distance?position-distance:position+samples.size()-distance];
  }
  std::array<float,17> samples{};
  std::size_t position=0;
 };

 struct Channel {
  HalfBand up,down;
  float inputLow=0.f,brightLow=0.f,stageLow=0.f,supply=0.f;
  float dc=0.f,toneLow=0.f,toneMid=0.f,presenceLow=0.f;
 };

 enum Control {Drive,Bass,Mid,Treble,Presence,Sag,Output,Shape,controlCount};

public:
 enum class Voice {AmericanClean,TightHighGain};

 explicit OriginalAmpVoice(Voice voice) noexcept : highGain(voice==Voice::TightHighGain), zeroBias(std::tanh(highGain?.15f:.12f)) {
  if(highGain)settings={27.f,0.f,0.f,0.f,0.f,.25f,-5.f,.75f};
 }

 void prepare(double sampleRate) noexcept {
  rate=timefx::sampleRate(sampleRate);
  smoothing=timefx::step(rate,.020);
  brightPole=timefx::pole(rate,1650.);
  stagePole=timefx::pole(2.*rate,135.);
  attack=timefx::step(2.*rate,.008);
  recovery=timefx::step(2.*rate,.115);
  dcPole=timefx::pole(rate,18.);
  bassPole=timefx::pole(rate,highGain?220.:180.);
  midPole=timefx::pole(rate,highGain?1700.:1450.);
  presencePole=timefx::pole(rate,3600.);
  channels={};
  started=false;
  update();
  current=target;
  inputPole=targetInputPole;
 }

 void configure(float gain,float bass,float mid,float treble,float presence,
                float sag,float output,float shape) noexcept {
  const std::array<float,controlCount> values{gain,bass,mid,treble,presence,sag,output,shape};
  if(values==settings)return;
  settings=values;
  update();
  if(!started){
   current=target;
   inputPole=targetInputPole;
  }
 }

 std::array<float,2> process(float left,float right) noexcept {
  if(rate==0.)return {left,right};
  started=true;
  for(std::size_t i=0;i<current.size();++i)
   current[i]=timefx::approach(current[i],target[i],smoothing);
  inputPole=timefx::approach(inputPole,targetInputPole,smoothing);
  return {processChannel(timefx::clean(left),channels[0]),
          processChannel(timefx::clean(right),channels[1])};
 }

private:
 void update() noexcept {
  if(rate==0.)return;
  target=settings;
  for(const auto control:{Drive,Bass,Mid,Treble,Presence,Output})
   target[control]=std::pow(10.f,settings[control]/20.f);
  targetInputPole=timefx::pole(rate,highGain?48.+145.*settings[Shape]:36.);
 }

 float amplify(float input,Channel& state) const noexcept {
  const float driven=input*current[Drive];
  float preamp;
  if(highGain){
   // AC coupling between the two clipped stages cuts low-end buildup.
   const float first=std::tanh(.83f*driven+.15f)-zeroBias;
   state.stageLow+=stagePole*(first-state.stageLow);
   preamp=std::tanh(2.6f*(first-state.stageLow));
  }else{
   // A mild bias and gentler drive preserve the clean response at low level.
   preamp=std::tanh(.9f*driven+.12f)-zeroBias;
  }
  const float load=std::abs(preamp);
  state.supply=timefx::approach(state.supply,load,load>state.supply?attack:recovery);
  const float supplyGain=1.f/(1.f+.8f*current[Sag]*state.supply);
  return .92f*std::tanh((highGain?1.34f:1.10f)*preamp*supplyGain);
 }

 float processChannel(float input,Channel& state) const noexcept {
  state.inputLow+=inputPole*(input-state.inputLow);
  float ac=input-state.inputLow;
  if(!highGain){
   state.brightLow+=brightPole*(ac-state.brightLow);
   ac+=.55f*current[Shape]*(ac-state.brightLow);
  }

  // Two-times oversampling with the same symmetric half-band on both
  // sides of the nonlinearity. The pair adds eight base-rate samples.
  state.up.push(ac);
  state.down.push(amplify(2.f*state.up.filtered(),state));
  const float stage=state.down.filtered();
  state.up.push(0.f);
  state.down.push(amplify(2.f*state.up.filtered(),state));

  state.dc+=dcPole*(stage-state.dc);
  const float audio=stage-state.dc;
  state.toneLow+=bassPole*(audio-state.toneLow);
  state.toneMid+=midPole*(audio-state.toneMid);
  const float equalized=current[Bass]*state.toneLow
      +current[Mid]*(state.toneMid-state.toneLow)
      +current[Treble]*(audio-state.toneMid);
  state.presenceLow+=presencePole*(equalized-state.presenceLow);
  return current[Output]*(state.presenceLow+current[Presence]*(equalized-state.presenceLow));
 }

 const bool highGain;
 const float zeroBias;
 double rate=0.;
 float smoothing=0.f,brightPole=0.f,stagePole=0.f,attack=0.f,recovery=0.f;
 float dcPole=0.f,bassPole=0.f,midPole=0.f,presencePole=0.f;
 float inputPole=0.f,targetInputPole=0.f;
 bool started=false;
 std::array<Channel,2> channels{};
 std::array<float,controlCount> settings{4.f,0.f,0.f,0.f,0.f,.32f,-2.f,0.f};
 std::array<float,controlCount> current{},target{};
};
}
