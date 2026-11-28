#pragma once
#include "TimeEffectPrimitives.h"
#include <array>

namespace vc {
// Stereo-linked attack shaping. A held note or chord sustains at unity
// until the detector stays below the rearm level for the requested time.
class AutoSwell {
public:
 void prepare(double sampleRate) noexcept {
  rate=timefx::sampleRate(sampleRate);
  smoothing=timefx::step(rate,.015);
  detectorRelease=timefx::step(rate,.012);
  resetStep=1.f/static_cast<float>(rate*.006);
  peak=phase=0.f;
  quietFrames=0;
  sounding=started=false;
  updateTargets();
  current=target;
 }

 void configure(float thresholdDb,float riseMs,float rearmMs,float mix) noexcept {
  const std::array<float,4> next{thresholdDb,riseMs,rearmMs,mix};
  if(settings==next)return;
  settings=next;
  updateTargets();
  if(!started)current=target;
 }

 std::array<float,2> process(float left,float right) noexcept {
  started=true;
  for(std::size_t i=0;i<current.size();++i)
   current[i]=timefx::approach(current[i],target[i],smoothing);

  left=timefx::clean(left);
  right=timefx::clean(right);
  const float level=std::max(std::abs(left),std::abs(right));
  peak=std::max(level,timefx::approach(peak,0.f,detectorRelease));
  if(sounding){
   if(peak>=current[0]*.5f)quietFrames=0;
   else if(++quietFrames>=rearmFrames)sounding=false;
  }else if(peak>=current[0]){
   sounding=true;
   quietFrames=0;
  }

  phase=sounding?std::min(1.f,phase+current[1]):std::max(0.f,phase-resetStep);
  const float swell=phase*phase*(3.f-2.f*phase);
  const float gain=1.f+current[2]*(swell-1.f);
  return {left*gain,right*gain};
 }

private:
 void updateTargets() noexcept {
  target={std::pow(10.f,settings[0]/20.f),1000.f/static_cast<float>(rate*settings[1]),settings[3]};
  rearmFrames=timefx::frames(rate,settings[2]*.001);
 }

 double rate=48000.;
 std::array<float,4> settings{-38.f,280.f,40.f,1.f};
 std::array<float,3> target{},current{};
 float detectorRelease=0.f,smoothing=0.f,resetStep=0.f,peak=0.f,phase=0.f;
 std::size_t quietFrames=0,rearmFrames=1;
 bool sounding=false,started=false;
};
}
