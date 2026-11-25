#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace vc {
// Complementary split with two cascaded high-pass stages. The low leg is
// the residual, so the two paths sum to the original signal at unity.
class BassParallelDrive {
public:
 void prepare(double sampleRate) noexcept {
  rate=std::isfinite(sampleRate)?std::clamp(sampleRate,8000.,192000.):48000.;
  smoothing=static_cast<float>(-std::expm1(-1./(rate*.005)));
  filters={};
  started=false;
  updateTargets();
  current=target;
 }
 void configure(float crossover,float driveDb,float blend,float bassDb,float outputDb) noexcept {
  const std::array<float,5> settings{crossover,driveDb,blend,bassDb,outputDb};
  if(settings==parameters)return;
  parameters=settings;
  updateTargets();
  if(!started)current=target;
 }
 std::array<float,2> process(float left,float right) noexcept {
  started=true;
  for(std::size_t i=0;i<current.size();++i){
   const float delta=target[i]-current[i];
   current[i]=std::abs(delta)<1.e-6f?target[i]:current[i]+smoothing*delta;
  }
  const auto [coefficient,drive,blend,bass,output]=current;
  std::array<float,2> result{left,right};
  for(std::size_t ch=0;ch<result.size();++ch){
   const float input=std::isfinite(result[ch])?result[ch]:0.f;
   auto& filter=filters[ch];
   filter[0]+=coefficient*(input-filter[0]);
   const float highFirst=input-filter[0];
   filter[1]+=coefficient*(highFirst-filter[1]);
   const float high=highFirst-filter[1];
   const float low=input-high;
   // Odd soft clipping with unity small-signal gain at 0 dB Drive.
   const float clipped=high*(drive/(1.f+std::abs(high)*(drive-1.f)));
   result[ch]=output*(input+(bass-1.f)*low+blend*(clipped-high));
  }
  return result;
 }

private:
 void updateTargets() noexcept {
  constexpr double twoPi=6.283185307179586;
  const auto [crossover,driveDb,blend,bassDb,outputDb]=parameters;
  const auto gain=[](float db){return std::pow(10.f,db*.05f);};
  target={static_cast<float>(-std::expm1(-twoPi*crossover/rate)),
          gain(driveDb),blend,gain(bassDb),gain(outputDb)};
 }
 double rate=48000.;
 float smoothing=0.f;
 bool started=false;
 std::array<float,5> parameters{220.f,12.f,.5f,0.f,0.f};
 std::array<float,5> current{},target{};
 std::array<std::array<float,2>,2> filters{};
};
}
