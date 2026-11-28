#pragma once
#include "AdvancedGridParameters.h"
#include "TimeEffectPrimitives.h"
#include <complex>

namespace vc {
class ChordalResonator {
 struct Mode {
  std::complex<double> pole{},target{},increment{};
  double drive=0.,strike=0.,nextDrive=0.,nextStrike=0.,driveStep=0.,strikeStep=0.;
  std::array<std::complex<double>,2> state{};
 };
public:
 void prepare(double sampleRate) noexcept {
  rate=timefx::sampleRate(sampleRate);
  envelope={};
  release=std::exp(-1./(.06*rate));
  modes={};
  setModes(false);
  mix=settings[5];
  played=false;
 }

 void configure(const AdvancedValues& next) noexcept {
  if(next==settings)return;
  const bool retune=next[0]!=settings[0]||next[1]!=settings[1]||next[2]!=settings[2]||
   next[3]!=settings[3]||next[12]!=settings[12]||!std::equal(next.begin()+6,next.begin()+12,settings.begin()+6);
  settings=next;
  if(retune)setModes(played);
  if(!played)mix=settings[5];
 }

 std::array<float,2> process(float left,float right) noexcept {
  played=true;
  const std::array<float,2> dry{timefx::clean(left),timefx::clean(right)};
  std::array<double,2> attack{},wet{};
  for(size_t ch=0;ch<2;++ch){
   const double old=envelope[ch];
   envelope[ch]=std::max(std::abs(double(dry[ch])),old*release);
   attack[ch]=std::copysign(std::max(0.,envelope[ch]-old),dry[ch])*settings[4];
  }
  for(auto& mode:modes){
   if(ramp>0){
    mode.pole+=mode.increment;
    mode.strike+=mode.strikeStep;
    mode.drive+=mode.driveStep;
    if(ramp==1){mode.pole=mode.target;mode.drive=mode.nextDrive;mode.strike=mode.nextStrike;}
   }
   for(size_t ch=0;ch<2;++ch){
    auto& z=mode.state[ch];
    z=z*mode.pole+mode.drive*dry[ch]+mode.strike*attack[ch];
    if(dry[ch]==0.f && std::abs(z.real())+std::abs(z.imag())<1.e-20)z={};
    wet[ch]+=z.imag();
   }
  }
  if(ramp>0)--ramp;
  mix=timefx::approach(mix,settings[5],mixStep);
  if(mix==0.f)return dry;
  for(size_t ch=0;ch<2;++ch)wet[ch]=dry[ch]+mix*(std::tanh(wet[ch])-dry[ch]);
  return {float(wet[0]),float(wet[1])};
 }
private:
 AdvancedValues settings=advancedDefaults(static_cast<int>(BlockType::ChordalResonator));
 std::array<Mode,24> modes{};
 std::array<double,2> envelope{};
 double rate=48000.,release=0.;
 float mix=.35f,mixStep=1.f;
 int ramp=0;
 bool played=false;

 void setModes(bool smooth) noexcept {
  constexpr double ratios[3][4]={{1.,2.,3.,4.},{1.,3.,5.,7.},{1.,2.756,5.404,8.933}};
  const int material=std::clamp(int(std::lround(settings[0])),0,2);
  ramp=smooth?std::max(1,int(.006*rate)):0;
  mixStep=timefx::step(rate,.006);
  for(int voice=0;voice<6;++voice){
   const double note=std::clamp(std::round(settings[6+voice])+std::round(settings[12]),0.f,127.f);
   const double fundamental=440.*std::exp2((note-69.)/12.);
   for(int partial=0;partial<4;++partial){
    auto& mode=modes[4*voice+partial];
    const double ratio=ratios[material][partial];
    const double hz=fundamental*ratio;
    const double life=settings[1]/(1.+settings[2]*(ratio-1.));
    const double loss=-std::expm1(-std::log(1000.)/(life*rate));
    // Taper the highest modes before Nyquist at every supported sample rate.
    const double fade=std::clamp((.47-hz/rate)/.07,0.,1.);
    const double shape=std::sin(timefx::pi*(partial+1)*settings[3]);
    const double weight=fade*shape/std::sqrt(ratio);
    mode.target=std::polar(1.-loss,2.*timefx::pi*std::min(hz/rate,.47));
    mode.nextDrive=1.5*loss*weight;
    mode.nextStrike=.16*weight;
    if(ramp==0){mode.pole=mode.target;mode.drive=mode.nextDrive;mode.strike=mode.nextStrike;}
    else{
     mode.increment=(mode.target-mode.pole)/double(ramp);
     mode.driveStep=(mode.nextDrive-mode.drive)/ramp;
     mode.strikeStep=(mode.nextStrike-mode.strike)/ramp;
    }
   }
  }
 }
};
}
