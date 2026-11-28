#pragma once
#include "GlitchRepeat.h"

namespace vc {
// Replace only the selected band with its sliced history. Subtracting the
// same live band preserves the immediate dry signal during capture and bypass.
class SpectralGlitch {
public:
 void prepare(double sampleRate) {
  rate=timefx::sampleRate(sampleRate);
  repeat.prepare(rate);
  filters={};
  smoothing=timefx::step(rate,.008);
  updateBand();
  highPass=targetHighPass;
  lowPass=targetLowPass;
 }

 void configure(float centreHz,float widthOctaves,float stepMs,float bursts,float gate,bool reverse,float mix) noexcept {
  if(centreHz!=centre || widthOctaves!=width){
   centre=centreHz;
   width=widthOctaves;
   updateBand();
  }
  repeat.configure(stepMs,bursts,gate,reverse,mix);
 }

 std::array<float,2> process(float left,float right) noexcept {
  const std::array<float,2> dry{timefx::clean(left),timefx::clean(right)};
  highPass=timefx::approach(highPass,targetHighPass,smoothing);
  lowPass=timefx::approach(lowPass,targetLowPass,smoothing);
  std::array<float,2> band{};
  for(std::size_t ch=0;ch<band.size();++ch){
   auto& state=filters[ch];
   float x=dry[ch];
   for(auto& memory:state.high){
    memory+=highPass*(x-memory);
    x-=memory;
   }
   for(auto& memory:state.low){
    memory+=lowPass*(x-memory);
    x=memory;
   }
   band[ch]=x;
  }
  const auto sliced=repeat.process(band[0],band[1]);
  return {dry[0]+(sliced[0]-band[0]),dry[1]+(sliced[1]-band[1])};
 }
private:
 void updateBand() noexcept {
  const double ratio=std::exp2(width*.5);
  targetHighPass=timefx::pole(rate,centre/ratio);
  targetLowPass=timefx::pole(rate,centre*ratio);
 }
 struct Channel {std::array<float,2> high{},low{};};
 std::array<Channel,2> filters{};
 GlitchRepeat repeat;
 double rate=48000.;
 float centre=2200.f,width=2.f,smoothing=1.f;
 float highPass=0.f,lowPass=0.f,targetHighPass=0.f,targetLowPass=0.f;
};
}
