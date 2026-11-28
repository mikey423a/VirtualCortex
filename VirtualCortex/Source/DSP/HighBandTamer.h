#pragma once
#include "TimeEffectPrimitives.h"
#include <array>

namespace vc {
// A linked high-band detector controls how much of a complementary
// high band is subtracted from the input. Below threshold the path is dry.
class HighBandTamer {
 enum Control { Frequency, Threshold, MaxCut, Attack, Release, Mix, Count };

public:
 void prepare(double sampleRate) noexcept {
  rate=timefx::sampleRate(sampleRate);
  smoothing=timefx::step(rate,.015);
  low={};
  envelope=0.f;
  started=false;
  updateTargets();
  current=target;
 }

 void configure(float frequency,float thresholdDb,float maxCutDb,float attackMs,float releaseMs,float mix) noexcept {
  const std::array<float,Count> next{frequency,thresholdDb,maxCutDb,attackMs,releaseMs,mix};
  if(next==settings)return;
  settings=next;
  updateTargets();
  if(!started)current=target;
 }

 std::array<float,2> process(float left,float right) noexcept {
  started=true;
  for(std::size_t i=0;i<current.size();++i)
   current[i]=timefx::approach(current[i],target[i],smoothing);
  const auto [pole,threshold,cut,attack,release,mix]=current;
  const std::array<float,2> dry{timefx::clean(left),timefx::clean(right)};
  std::array<float,2> high{};
  for(std::size_t ch=0;ch<high.size();++ch){
   low[ch]=timefx::approach(low[ch],dry[ch],pole);
   high[ch]=dry[ch]-low[ch];
  }
  const float peak=std::max(std::abs(high[0]),std::abs(high[1]));
  envelope=timefx::approach(envelope,peak,peak>envelope?attack:release);
  const float amount=envelope>threshold?mix*cut*(1.f-threshold/envelope):0.f;
  return {dry[0]-amount*high[0],dry[1]-amount*high[1]};
 }

private:
 void updateTargets() noexcept {
  target={
   timefx::pole(rate,settings[Frequency]),
   std::pow(10.f,settings[Threshold]/20.f),
   1.f-std::pow(10.f,-settings[MaxCut]/20.f),
   timefx::step(rate,.001*settings[Attack]),
   timefx::step(rate,.001*settings[Release]),
   settings[Mix]
  };
 }

 double rate=48000.;
 float smoothing=0.f,envelope=0.f;
 bool started=false;
 std::array<float,2> low{};
 std::array<float,Count> settings{3200.f,-26.f,9.f,3.f,80.f,1.f};
 std::array<float,Count> target{},current{};
};
}
