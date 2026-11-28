#pragma once
#include "TimeEffectPrimitives.h"
#include <array>

namespace vc {
// Artificial double tracking. Each input has one short, drifting wet tap
// with its own history. The dry signal has no added delay.
class StereoADT {
 enum Control { Delay, Offset, Drift, Rate, Tone, Mix, Count };

public:
 void prepare(double sampleRate) {
  rate=timefx::sampleRate(sampleRate);
  const auto capacity=timefx::frames(rate,.055);
  for(auto& line:lines)line.prepare(capacity);
  tone={};
  phase=0.;
  smoothing=timefx::step(rate,.040);
  started=false;
  updateTargets();
  current=target;
 }

 void configure(float delayMs,float offsetMs,float driftMs,float driftHz,float cutoff,float mix) noexcept {
  const std::array<float,Count> values{delayMs,offsetMs,driftMs,driftHz,cutoff,mix};
  if(values==settings)return;
  settings=values;
  updateTargets();
  if(!started)current=target;
 }

 std::array<float,2> process(float left,float right) noexcept {
  if(rate==0.)return {left,right};
  started=true;
  for(std::size_t i=0;i<current.size();++i)
   current[i]=timefx::approach(current[i],target[i],smoothing);
  const auto [delay,offset,drift,driftHz,filter,mix]=current;
  const std::array<float,2> dry{timefx::clean(left),timefx::clean(right)};
  const std::array<float,2> distances{
   delay+drift*static_cast<float>(std::sin(phase)),
   delay+offset+drift*static_cast<float>(std::sin(phase+1.7))
  };
  std::array<float,2> output{};
  for(std::size_t ch=0;ch<lines.size();++ch){
   auto& line=lines[ch];
   const float wet=line.interpolate(distances[ch]);
   tone[ch]=timefx::approach(tone[ch],wet,filter);
   line.push(dry[ch]);
   output[ch]=dry[ch]+mix*(tone[ch]-dry[ch]);
  }
  phase+=2.*timefx::pi*driftHz/rate;
  if(phase>=2.*timefx::pi)phase-=2.*timefx::pi;
  return output;
 }

private:
 void updateTargets() noexcept {
  target=settings;
  for(const auto control:{Delay,Offset,Drift})
   target[control]*=static_cast<float>(rate*.001);
  target[Tone]=timefx::pole(rate,settings[Tone]);
 }

 double rate=0.,phase=0.;
 float smoothing=0.f;
 bool started=false;
 std::array<timefx::Delay,2> lines;
 std::array<float,2> tone{};
 std::array<float,Count> settings{16.f,9.f,.45f,.55f,6500.f,.25f};
 std::array<float,Count> target{},current{};
};
}
