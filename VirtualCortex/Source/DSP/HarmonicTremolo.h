#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace vc {
class HarmonicTremolo {
public:
 void prepare(double sampleRate) noexcept {
  rate=std::isfinite(sampleRate)?std::clamp(sampleRate,8000.,192000.):48000.;
  smoothing=static_cast<float>(-std::expm1(-1./(rate*.01)));
  phase=0.;
  low={};
  started=false;
  updateTargets();
  current=target;
 }

 // The grid editor validates the preset parameters before publishing them.
 void configure(float rateHz,float depth,float crossoverHz,float phaseDegrees,float mix) noexcept {
  const std::array<float,5> next{rateHz,depth,crossoverHz,phaseDegrees,mix};
  if(next==parameters)return;
  parameters=next;
  updateTargets();
  if(!started)current=target;
 }

 std::array<float,2> process(float left,float right,bool stereo) noexcept {
  started=true;
  for(std::size_t i=0;i<current.size();++i){
   const float delta=target[i]-current[i];
   current[i]=std::abs(delta)<1.e-6f?target[i]:current[i]+smoothing*delta;
  }
  const auto [rateHz,depth,crossover,offset,mix]=current;
  const float amount=.5f*depth*mix;
  const float leftWave=static_cast<float>(std::sin(twoPi*phase));
  const float outLeft=modulate(left,low[0],crossover,amount,leftWave);
  const float outRight=stereo?modulate(right,low[1],crossover,amount,
      offset==0.f?leftWave:static_cast<float>(std::sin(twoPi*(phase+offset)))):outLeft;
  phase+=static_cast<double>(rateHz)/rate;
  if(phase>=1.)phase-=1.;
  return {outLeft,outRight};
 }

private:
 static float modulate(float input,float& lowState,float coefficient,float amount,float wave) noexcept {
  lowState+=coefficient*(input-lowState);
  const float high=input-lowState;
  // The two bands trade gain as the LFO moves. Their split sums to the dry signal.
  return input+amount*(wave*(lowState-high)-input);
 }
 void updateTargets() noexcept {
  const auto [rateHz,depth,crossoverHz,phaseDegrees,mix]=parameters;
  target={rateHz,depth,static_cast<float>(-std::expm1(-twoPi*crossoverHz/rate)),phaseDegrees/360.f,mix};
 }
 static constexpr double twoPi=6.283185307179586;
 double rate=48000.,phase=0.;
 float smoothing=0.f;
 bool started=false;
 std::array<float,2> low{};
 std::array<float,5> parameters{3.5f,.65f,700.f,90.f,1.f};
 std::array<float,5> current{},target{};
};
}
