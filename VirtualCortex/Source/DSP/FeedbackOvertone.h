#pragma once
#include "TimeEffectPrimitives.h"
#include "TrackingEffects.h"

namespace vc {
// Track a single note from the stronger input channel and fade in a
// bounded harmonic of it. The dry path stays immediate.
class FeedbackOvertone {
public:
 void prepare(double sampleRate) noexcept {
  rate=timefx::sampleRate(sampleRate);
  tracker.prepare(rate);
  followerStep=timefx::step(rate,.017);
  pitchStep=timefx::step(rate,.035);
  envelope={};
  balance={};
  level=0.f;
  frequency=0.f;
  phase=0.;
  listening=false;
  trackedChannel=0;
  updateTargets();
 }

 void configure(float sensitivityDb,float harmonic,float riseMs,float releaseMs,float amount) noexcept {
  const std::array<float,5> next{sensitivityDb,harmonic,riseMs,releaseMs,amount};
  if(next==settings)return;
  settings=next;
  updateTargets();
 }

 std::array<float,2> process(float left,float right) noexcept {
  const std::array<float,2> dry{timefx::clean(left),timefx::clean(right)};
  if(rate==0.)return dry;
  for(std::size_t ch=0;ch<dry.size();++ch)
   envelope[ch]=timefx::approach(envelope[ch],std::abs(dry[ch]),followerStep);
  const auto other=1-trackedChannel;
  if(envelope[other]>1.5f*envelope[trackedChannel])trackedChannel=other;
  const float peak=std::max(envelope[0],envelope[1]);
  if(peak>gate*.5f&&settings[4]>0.f){
   listening=true;
   tracker.process(dry[trackedChannel],gate);
   for(std::size_t ch=0;ch<dry.size();++ch)
    balance[ch]=timefx::approach(balance[ch],envelope[ch]/peak,followerStep);
  }else if(listening){
   tracker.stop();
   listening=false;
  }

  const float fundamental=tracker.hz();
  const float target=peak>gate&&fundamental>0.f
    ?.38f*settings[4]*std::sqrt(std::min(1.f,peak*4.f)):0.f;
  level=timefx::approach(level,target,target>level?rise:release);
  if(fundamental>0.f){
   const float wanted=std::min(harmonicNumber*fundamental,.4f*static_cast<float>(rate));
   frequency=level<=1.e-7f||frequency==0.f?wanted:timefx::approach(frequency,wanted,pitchStep);
  }
  const float wet=level*static_cast<float>(std::sin(phase));
  phase+=2.*timefx::pi*frequency/rate;
  if(phase>=2.*timefx::pi)phase-=2.*timefx::pi;
  return {dry[0]+balance[0]*wet,dry[1]+balance[1]*wet};
 }

private:
 void updateTargets() noexcept {
  gate=std::pow(10.f,settings[0]/20.f);
  harmonicNumber=std::round(settings[1]);
  rise=timefx::step(rate,settings[2]*.001);
  release=timefx::step(rate,settings[3]*.001);
 }

 MonoTracker tracker;
 std::array<float,5> settings{-42.f,2.f,320.f,210.f,.5f};
 std::array<float,2> envelope{},balance{};
 double rate=0.,phase=0.;
 float level=0.f,frequency=0.f,gate=0.f,rise=0.f,release=0.f;
 float harmonicNumber=2.f,followerStep=0.f,pitchStep=0.f;
 std::size_t trackedChannel=0;
 bool listening=false;
};
}
