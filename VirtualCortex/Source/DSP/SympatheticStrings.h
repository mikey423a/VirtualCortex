#pragma once
#include "TimeEffectPrimitives.h"
#include <complex>

namespace vc {
// Six tuned resonances are excited independently by each stereo input.
class SympatheticStrings {
public:
 void prepare(double sampleRate) noexcept {
  rate=timefx::sampleRate(sampleRate);
  states={};
  updateTuning();
 }

 void configure(float root,float minor,float decay,float damping,float amount) noexcept {
  mix=std::clamp(amount,0.f,1.f);
  const std::array<float,4> next{std::round(root),minor>=.5f?1.f:0.f,decay,damping};
  if(next!=settings){settings=next;updateTuning();}
 }

 std::array<float,2> process(float left,float right) noexcept {
  std::array<float,2> frame{timefx::clean(left),timefx::clean(right)};
  for(size_t ch=0;ch<frame.size();++ch){
   double wet=0.;
   for(size_t i=0;i<poles.size();++i){
    auto& state=states[ch][i];
    state=poles[i]*state+gains[i]*frame[ch];
    if(frame[ch]==0.f && std::abs(state.real())+std::abs(state.imag())<1.e-22)state={};
    wet+=state.real();
   }
   frame[ch]+=mix*(static_cast<float>(wet)-frame[ch]);
  }
  return frame;
 }
private:
 void updateTuning() noexcept {
  const int third=settings[1]>.5f?3:4;
  const std::array<int,6> intervals{0,third,7,12,12+third,19};
  for(size_t i=0;i<poles.size();++i){
   const double hz=440.*std::exp2((settings[0]+intervals[i]-69.)/12.);
   const double decay=settings[2]/(1.+settings[3]*intervals[i]/12.);
   const double loss=-std::expm1(-std::log(1000.)/(rate*decay));
   poles[i]=std::polar(1.-loss,2.*timefx::pi*hz/rate);
   gains[i]=2.*loss;
  }
 }
 double rate=48000.;
 float mix=.3f;
 std::array<float,4> settings{45.f,1.f,1.5f,.35f};
 std::array<std::complex<double>,6> poles{};
 std::array<double,6> gains{};
 std::array<std::array<std::complex<double>,6>,2> states{};
};
}
