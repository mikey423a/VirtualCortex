#pragma once
#include "TimeEffectPrimitives.h"
#include <array>

namespace vc {
// Blend a symmetric fuzz with its squared waveshape for even harmonics.
// Remove DC after the shaper and keep both voices in the same 2x path.
class OctaveFuzz {
 struct Channel {
  timefx::HalfBand2x up,down;
  float inputLow=0.f,dc=0.f,tone=0.f;
 };

public:
 void prepare(double sampleRate) noexcept {
  rate=timefx::sampleRate(sampleRate);
  smoothing=timefx::step(rate,.018);
  inputPole=timefx::pole(rate,75.);
  dcPole=timefx::pole(rate,22.);
  channels={};
  started=false;
  updateTargets();
  current=target;
 }

 void configure(float driveDb,float octave,float toneHz,float outputDb) noexcept {
  const std::array<float,4> next{driveDb,octave,toneHz,outputDb};
  if(settings==next)return;
  settings=next;
  updateTargets();
  if(!started)current=target;
 }

 std::array<float,2> process(float left,float right) noexcept {
  started=true;
  for(std::size_t i=0;i<current.size();++i)
   current[i]=timefx::approach(current[i],target[i],smoothing);
  return {shape(timefx::clean(left),channels[0]),shape(timefx::clean(right),channels[1])};
 }

private:
 void updateTargets() noexcept {
  target={std::pow(10.f,settings[0]/20.f),settings[1],timefx::pole(rate,settings[2]),
          std::pow(10.f,settings[3]/20.f)};
 }

 float drive(float sample) const noexcept {
  const float fuzz=std::tanh(sample*current[0]);
  return fuzz+current[1]*(fuzz*fuzz-fuzz);
 }

 float shape(float input,Channel& state) const noexcept {
  state.inputLow+=inputPole*(input-state.inputLow);
  state.up.push(input-state.inputLow);
  state.down.push(drive(2.f*state.up.filtered()));
  const float audio=state.down.filtered();
  state.up.push(0.f);
  state.down.push(drive(2.f*state.up.filtered()));
  state.dc+=dcPole*(audio-state.dc);
  state.tone+=current[2]*(audio-state.dc-state.tone);
  return current[3]*state.tone;
 }

 double rate=48000.;
 std::array<Channel,2> channels{};
 std::array<float,4> settings{24.f,.70f,4200.f,-5.f};
 std::array<float,4> target{},current{};
 float smoothing=0.f,inputPole=0.f,dcPole=0.f;
 bool started=false;
};
}
