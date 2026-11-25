#pragma once
#include "OriginalEffects.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace vc {
class StereoLinkedCompressor {
public:
 void prepare(double sampleRate) noexcept {
  rate=std::isfinite(sampleRate)?static_cast<float>(std::clamp(sampleRate,8000.,192000.)):48000.f;
  controlSmoothing=static_cast<float>(-std::expm1(-1./(rate*.005)));
  detector={};
  low={};
  started=false;
  updateTargets();
  current=target;
 }

 // Values are validated against the grid control definition before configure.
 void configure(float thresholdDb,float ratio,float attackMs,float releaseMs,float makeupDb,
                float mix,float sidechainHz) noexcept {
  const std::array<float,7> next{thresholdDb,ratio,attackMs,releaseMs,makeupDb,mix,sidechainHz};
  if(next==parameters)return;
  parameters=next;
  updateTargets();
  if(!started)current=target;
 }

 std::array<float,2> process(float left,float right) noexcept {
  started=true;
  for(std::size_t i=0;i<current.size();++i){
   const float delta=target[i]-current[i];
   current[i]=std::abs(delta)<1.e-6f?target[i]:current[i]+controlSmoothing*delta;
  }
  const auto [makeup,mix,filterMix,filterCoefficient]=current;
  const std::array<float,2> input{left,right};
  float peak=0.f;
  for(std::size_t channel=0;channel<input.size();++channel){
   low[channel]+=filterCoefficient*(input[channel]-low[channel]);
   peak=std::max(peak,std::abs(input[channel]-filterMix*low[channel]));
  }
  const float wet=detector.gainForPeak(peak,detectorValues[0],detectorValues[1],
      detectorValues[2],detectorValues[3],0.f,1.f,rate)*makeup;
  const float gain=1.f+mix*(wet-1.f);
  return {left*gain,right*gain};
 }

private:
 void updateTargets() noexcept {
  const auto [thresholdDb,ratio,attackMs,releaseMs,makeupDb,mix,sidechainHz]=parameters;
  detectorValues={(thresholdDb+48.f)/48.f,(ratio-1.f)/19.f,(attackMs-.1f)/99.9f,(releaseMs-10.f)/990.f};
  // Keep the detector filter warm when off so it can fade in without startup history.
  constexpr double twoPi=6.283185307179586;
  const float cutoff=sidechainHz>0.f?sidechainHz:60.f;
  target={std::pow(10.f,makeupDb*.05f),mix,sidechainHz>0.f?1.f:0.f,
          static_cast<float>(-std::expm1(-twoPi*cutoff/rate))};
 }
 PeakCompressor detector;
 std::array<float,7> parameters{-18.f,4.f,12.f,120.f,0.f,1.f,0.f};
 std::array<float,4> detectorValues{},current{},target{};
 std::array<float,2> low{};
 float rate=48000.f,controlSmoothing=0.f;
 bool started=false;
};
}
