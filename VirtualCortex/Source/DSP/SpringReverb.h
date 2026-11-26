#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace vc {
class SpringReverb {
 struct Delay {
  void prepare(double rate,double seconds){
   samples.assign(std::max<std::size_t>(1,static_cast<std::size_t>(std::lround(rate*seconds))),0.f);
   next=0;
  }
  float read() const noexcept {return samples[next];}
  void write(float value) noexcept {
   samples[next]=std::abs(value)<1.e-20f?0.f:value;
   if(++next==samples.size())next=0;
  }
  float allpass(float input,float coefficient) noexcept {
   const float output=read()-coefficient*input;
   write(input+coefficient*output);
   return output;
  }
  std::vector<float> samples;
  std::size_t next=0;
 };

 struct Channel {
  Delay onset;
  std::array<Delay,6> dispersion;
  std::array<Delay,2> tank;
  std::array<float,2> damped{};
  float inputLow=0.f,dripLow=0.f;
 };

public:
 void prepare(double sampleRate){
  rate=std::isfinite(sampleRate)?std::clamp(sampleRate,8000.,192000.):48000.;
  smoothing=static_cast<float>(-std::expm1(-1./(rate*.015)));
  inputPole=lowPass(115.);
  dripPole=lowPass(1250.);
  constexpr std::array<double,6> dispersalTimes{.00059,.00107,.00149,.00223,.00267,.00347};
  for(std::size_t ch=0;ch<channels.size();++ch){
   auto& lane=channels[ch];
   lane.inputLow=lane.dripLow=0.f;
   lane.damped={};
   lane.onset.prepare(rate,ch==0?.0133:.0167);
   for(std::size_t stage=0;stage<lane.dispersion.size();++stage)
    lane.dispersion[stage].prepare(rate,dispersalTimes[stage]+.00011*ch);
   for(std::size_t line=0;line<lane.tank.size();++line)
    lane.tank[line].prepare(rate,tankTimes[ch][line]);
  }
  started=false;
  updateTargets();
  current=target;
 }

 // The advanced grid validates the six controls before publishing them.
 void configure(float dwell,float tone,float tension,float drip,float width,float mix) noexcept {
  const std::array<float,6> values{dwell,tone,tension,drip,width,mix};
  if(values==parameters)return;
  parameters=values;
  updateTargets();
  if(!started)current=target;
 }

 std::array<float,2> process(float left,float right) noexcept {
  if(channels[0].onset.samples.empty())return {left,right};
  started=true;
  for(std::size_t i=0;i<current.size();++i){
   const float delta=target[i]-current[i];
   current[i]=std::abs(delta)<1.e-6f?target[i]:current[i]+smoothing*delta;
  }
  const std::array<float,2> input{left,right};
  std::array<float,2> wet{};
  for(std::size_t ch=0;ch<channels.size();++ch){
   auto& lane=channels[ch];
   const float excitation=std::clamp(input[ch],-8.f,8.f);
   lane.inputLow+=inputPole*(excitation-lane.inputLow);
   float dispersed=excitation-lane.inputLow;
   for(auto& stage:lane.dispersion)dispersed=stage.allpass(dispersed,current[tensionIndex]);

   const float onset=lane.onset.read();
   lane.onset.write(dispersed);
   lane.dripLow+=dripPole*(onset-lane.dripLow);
   const float brightOnset=onset-lane.dripLow;

   const float springA=lane.tank[0].read(),springB=lane.tank[1].read();
   lane.damped[0]+=current[toneIndex]*(springA-lane.damped[0]);
   lane.damped[1]+=current[toneIndex]*(springB-lane.damped[1]);
   // The rotation preserves energy. Per-line decay and low-pass damping
   // contract the loop, even when Dwell is at its maximum.
   const float feedbackA=.8f*lane.damped[0]+.6f*lane.damped[1];
   const float feedbackB=.6f*lane.damped[0]-.8f*lane.damped[1];
   lane.tank[0].write(.5f*onset+current[feedbackIndex+2*ch]*feedbackA);
   lane.tank[1].write(.5f*onset+current[feedbackIndex+2*ch+1]*feedbackB);
   wet[ch]=.72f*springA+.52f*springB+.82f*current[dripIndex]*brightOnset;
  }
  const float mid=.5f*(wet[0]+wet[1]);
  const float side=.5f*(wet[0]-wet[1])*current[widthIndex];
  const float mix=current[mixIndex];
  return {left+mix*(mid+side-left),right+mix*(mid-side-right)};
 }

private:
 float lowPass(double cutoff) const noexcept {
  return static_cast<float>(-std::expm1(-6.283185307179586*std::min(cutoff,.45*rate)/rate));
 }
 void updateTargets() noexcept {
  const auto [dwell,tone,tension,drip,width,mix]=parameters;
  target[toneIndex]=lowPass(tone);
  target[tensionIndex]=.26f+.46f*tension;
  target[dripIndex]=drip;
  target[widthIndex]=width;
  target[mixIndex]=mix;
  for(std::size_t ch=0;ch<channels.size();++ch)
   for(std::size_t line=0;line<channels[ch].tank.size();++line)
    target[feedbackIndex+2*ch+line]=static_cast<float>(std::pow(.001,tankTimes[ch][line]/dwell));
 }
 static constexpr std::size_t toneIndex=0,tensionIndex=1,dripIndex=2,widthIndex=3,mixIndex=4,feedbackIndex=5;
 static constexpr std::array<std::array<double,2>,2> tankTimes{{{.0297,.0413},{.0321,.0469}}};
 double rate=48000.;
 float smoothing=0.f,inputPole=0.f,dripPole=0.f;
 bool started=false;
 std::array<Channel,2> channels;
 std::array<float,6> parameters{1.6f,4200.f,.5f,.65f,1.f,.28f};
 std::array<float,9> current{},target{};
};
}
