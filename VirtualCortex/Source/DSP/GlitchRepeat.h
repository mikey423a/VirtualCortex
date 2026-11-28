#pragma once
#include "TimeEffectPrimitives.h"
#include <array>
#include <cstdint>

namespace vc {
// Plays a fragment from the previous step in short, windowed bursts.
// The rolling history is continuously updated and stores no session audio.
class GlitchRepeat {
 struct Step {
  std::size_t frames=1,bursts=1;
  float gate=1.f;
  bool alternateReverse=false;
 };

public:
 void prepare(double sampleRate) {
  rate=timefx::sampleRate(sampleRate);
  // The longest synced step is half a beat at 20 BPM, or 1.5 seconds.
  for(auto& line:history)line.prepare(2*timefx::frames(rate,1.5));
  edgeFrames=timefx::frames(rate,.002);
  mixStep=timefx::step(rate,.004);
  position=captureFrames=0;
  mix=0.f;
  started=false;
  configure(stepMs,bursts,gate,reverse,targetMix);
 }

 void configure(float milliseconds,float count,float duty,bool alternateReverse,float wetMix) noexcept {
  stepMs=milliseconds;
  bursts=count;
  gate=duty;
  reverse=alternateReverse;
  targetMix=wetMix;
  const auto frames=timefx::frames(rate,static_cast<double>(stepMs)*.001);
  pending={frames,static_cast<std::size_t>(std::lround(bursts)),gate,reverse};
  if(!started)active=pending;
 }

 std::array<float,2> process(float left,float right) noexcept {
  const std::array<float,2> dry{timefx::clean(left),timefx::clean(right)};
  if(rate==0.)return dry;
  started=true;
  auto output=dry;
  mix=timefx::approach(mix,captureFrames>0?targetMix:0.f,mixStep);
  if(captureFrames>0&&mix>0.f){
   const auto burstFrames=active.frames/active.bursts;
   const auto burst=std::min(position/burstFrames,active.bursts-1);
   const auto within=position-burst*burstFrames;
   const auto length=burst+1==active.bursts?active.frames-burst*burstFrames:burstFrames;
   const auto open=std::max<std::size_t>(1,static_cast<std::size_t>(std::lround(active.gate*length)));
   float window=0.f;
   std::size_t distance=0;
   if(within<open){
    const auto edge=std::max<std::size_t>(1,std::min(edgeFrames,open/4));
    const float x=std::min(1.f,static_cast<float>(std::min(within,open-1-within))/edge);
    window=x*x*(3.f-2.f*x);
    const auto index=active.alternateReverse&&burst%2!=0?length-1-within:within;
    const auto capturedIndex=static_cast<std::size_t>(std::uint64_t(index)*captureFrames/active.frames);
    distance=position+captureFrames-capturedIndex;
   }
   for(std::size_t ch=0;ch<output.size();++ch){
    const float wet=window>0.f?window*history[ch].read(distance):0.f;
    output[ch]=dry[ch]+mix*(wet-dry[ch]);
   }
  }
  for(std::size_t ch=0;ch<dry.size();++ch)history[ch].push(dry[ch]);
  if(++position==active.frames){
   captureFrames=active.frames;
   active=pending;
   position=0;
  }
  return output;
 }

private:
 double rate=0.;
 float stepMs=125.f,bursts=4.f,gate=.75f,targetMix=.65f,mix=0.f,mixStep=0.f;
 std::size_t position=0,captureFrames=0,edgeFrames=1;
 bool reverse=false,started=false;
 Step active,pending;
 std::array<timefx::Delay,2> history;
};
}
