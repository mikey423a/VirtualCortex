#pragma once
#include "TimeEffectPrimitives.h"

namespace vc {
// Two band-pass formants sculpt the guitar itself. Stereo-linked picking
// dynamics move the mouth shape while each channel retains its own filter state.
class VowelCurrent {
 struct Band {
  float s1=0.f, s2=0.f;
  float process(float x, float g, float damping) noexcept {
   const float band=(s1+g*(x-s2))/(1.f+g*(g+damping));
   const float low=s2+g*band;
   s1=2.f*band-s1;
   s2=2.f*low-s2;
   return damping*band;
  }
 };
public:
 void prepare(double sampleRate) noexcept {
  rate=timefx::sampleRate(sampleRate);
  bands={};
  envelope=0.f;
  attack=timefx::step(rate,.008);
  configure(mouth, sensitivity, releaseMs, resonance, drive, blend);
 }
 void configure(float position,float touch,float release,float q,float grit,float mix) noexcept {
  mouth=position;
  sensitivity=touch;
  releaseMs=release;
  resonance=q;
  drive=grit;
  blend=mix;
  fall=timefx::step(rate,release*.001);
 }
 std::array<float,2> process(float left,float right) noexcept {
  const float level=std::max(std::abs(left),std::abs(right));
  envelope=timefx::approach(envelope,level,level>envelope?attack:fall);
  // Piecewise interpolation moves through oo, ah and ee.
  const float shape=2.f*std::clamp(mouth+sensitivity*envelope,0.f,1.f);
  const bool upper=shape>=1.f;
  const float t=upper?shape-1.f:shape;
  const float f1=upper?720.f-430.f*t:320.f+400.f*t;
  const float f2=upper?1250.f+1100.f*t:800.f+450.f*t;
  const float g1=static_cast<float>(std::tan(timefx::pi*f1/rate));
  const float g2=static_cast<float>(std::tan(timefx::pi*f2/rate));
  const std::array<float,2> dry{left,right};
  std::array<float,2> output{};
  for (size_t c=0;c<bands.size();++c) {
   const float x=dry[c]*(1.f+drive);
   const float excitation=x/(1.f+drive*std::abs(dry[c]));
   const float wet=bands[c][0].process(excitation,g1,1.f/resonance)
                  +.8f*bands[c][1].process(excitation,g2,1.f/resonance);
   output[c]=dry[c]+blend*(wet-dry[c]);
  }
  return output;
 }
private:
 std::array<std::array<Band,2>,2> bands{};
 double rate=48000.;
 float mouth=.12f,sensitivity=2.f,releaseMs=220.f,resonance=5.f,drive=2.f,blend=.8f;
 float envelope=0.f,attack=0.f,fall=0.f;
};
}
