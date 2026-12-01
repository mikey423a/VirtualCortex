#pragma once
#include "TimeEffectPrimitives.h"

namespace vc {
// The clock selects which resonator receives input. All four keep ringing.
class GlassArp {
 struct Voice {
  double cosine=0., sine=0.;
  std::array<double,2> real{}, imag{};
 };
public:
 void prepare(double sampleRate) noexcept {
  rate=timefx::sampleRate(sampleRate);
  voices={};
  phase=0.;
  stepIndex=0;
  updatePoles();
  updateClock();
 }

 void configure(float note,float voicing,float seconds,float wet,float milliseconds) noexcept {
  const int nextRoot=static_cast<int>(std::lround(note));
  const int nextShape=std::clamp(static_cast<int>(std::lround(voicing)),0,3);
  if(root!=nextRoot||shape!=nextShape||decay!=seconds){
   root=nextRoot;
   shape=nextShape;
   decay=seconds;
   updatePoles();
  }
  if(stepMs!=milliseconds){
   stepMs=milliseconds;
   updateClock();
  }
  mix=wet;
 }

 std::array<float,2> process(float left,float right) noexcept {
  const std::array<float,2> dry{left,right};
  std::array<double,2> sum{};
  for(size_t i=0;i<voices.size();++i){
   auto& v=voices[i];
   for(size_t ch=0;ch<2;++ch){
    const double oldReal=v.real[ch];
    v.real[ch]=v.cosine*oldReal-v.sine*v.imag[ch];
    v.imag[ch]=v.sine*oldReal+v.cosine*v.imag[ch];
    if(i==stepIndex)v.real[ch]+=coupling*dry[ch];
    sum[ch]+=v.real[ch];
   }
  }
  phase+=increment;
  if(phase>=1.){
   phase-=1.;
   stepIndex=(stepIndex+1)%voices.size();
  }
  return {left+mix*(static_cast<float>(sum[0])-left),
          right+mix*(static_cast<float>(sum[1])-right)};
 }

private:
 void updateClock() noexcept { increment=1000./(rate*stepMs); }
 void updatePoles() noexcept {
  constexpr int intervals[4][4]={{0,3,7,10},{0,4,7,11},{0,2,7,12},{0,7,12,19}};
  const double loss=-std::expm1(-std::log(1000.)/(rate*decay));
  coupling=2.*loss;
  for(size_t i=0;i<voices.size();++i){
   const double hz=440.*std::exp2((root+intervals[shape][i]-69)/12.);
   const double angle=2.*timefx::pi*std::min(hz,.45*rate)/rate;
   voices[i].cosine=(1.-loss)*std::cos(angle);
   voices[i].sine=(1.-loss)*std::sin(angle);
  }
 }
 std::array<Voice,4> voices{};
 double rate=48000., phase=0., increment=0., coupling=0.;
 size_t stepIndex=0;
 int root=55,shape=0;
 float decay=1.4f, mix=.5f, stepMs=160.f;
};
}
