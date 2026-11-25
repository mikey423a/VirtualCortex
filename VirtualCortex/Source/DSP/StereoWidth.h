#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace vc {
class StereoWidth {
public:
 void prepare(double sampleRate) noexcept {
  rate=std::isfinite(sampleRate)?std::clamp(sampleRate,8000.,192000.):48000.;
  smoothing=static_cast<float>(-std::expm1(-1./(rate*.005)));
  lowSide=0.f;
  started=false;
  updateTargets();
  current=target;
 }

 // The grid editor validates controls before publishing a snapshot.
 void configure(float width,float monoBass,float crossover,float outputDb) noexcept {
  const std::array<float,4> controls{width,monoBass,crossover,outputDb};
  if(controls==parameters)return;
  parameters=controls;
  updateTargets();
  if(!started)current=target;
 }

 std::array<float,2> process(float left,float right) noexcept {
  started=true;
  for(std::size_t i=0;i<current.size();++i){
   const float delta=target[i]-current[i];
   current[i]=std::abs(delta)<1.e-6f?target[i]:current[i]+smoothing*delta;
  }
  const auto [width,monoBass,coefficient,gain]=current;
  const float side=.5f*left-.5f*right;
  lowSide+=coefficient*(side-lowSide);
  // Equal and opposite corrections preserve the mid signal and stereo sum.
  const float correction=(width-1.f)*side-width*monoBass*lowSide;
  return {gain*(left+correction),gain*(right-correction)};
 }

private:
 void updateTargets() noexcept {
  constexpr double twoPi=6.283185307179586;
  const auto [width,monoBass,crossover,outputDb]=parameters;
  target={width,monoBass,static_cast<float>(-std::expm1(-twoPi*crossover/rate)),std::pow(10.f,outputDb*.05f)};
 }
 double rate=48000.;
 float smoothing=0.f,lowSide=0.f;
 bool started=false;
 std::array<float,4> parameters{1.f,0.f,160.f,0.f};
 std::array<float,4> current{},target{};
};
}
