#pragma once
#include "PolyphonicPitchShift.h"
#include "TimeEffectPrimitives.h"
#include <array>
#include <memory>

namespace vc {
class PlateReverb {
 struct Parameters {
  float decay=2.4f,preDelay=18.f,damping=5800.f,diffusion=.75f,width=1.f,mix=.25f;
  float interval=12.f,shimmer=0.f,shimmerDamping=5200.f;
  bool operator==(const Parameters& rhs) const noexcept {
   return decay==rhs.decay&&preDelay==rhs.preDelay&&damping==rhs.damping&&
          diffusion==rhs.diffusion&&width==rhs.width&&mix==rhs.mix&&
          interval==rhs.interval&&shimmer==rhs.shimmer&&shimmerDamping==rhs.shimmerDamping;
  }
 };
 struct Shimmer {
  PolyphonicPitchShift pitch;
  std::array<float,2> low{};

  void prepare(double rate) {
   pitch.prepare(rate);
   low={};
  }

  std::array<float,2> process(const std::array<float,2>& sample,float filter) noexcept {
   const auto pitched=pitch.process(sample[0],sample[1]);
   for(std::size_t ch=0;ch<low.size();++ch)
    low[ch]+=filter*(pitched[ch]-low[ch]);
   return low;
  }
 };

 struct Input {
  timefx::Delay preDelay;
  std::array<timefx::Delay,4> diffusers;
  std::array<std::size_t,4> times{};
  float low=0.f;
 };
 struct Line {
  timefx::Delay delay;
  std::size_t frames=0;
  float low=0.f;
 };

public:
 explicit PlateReverb(bool pitched=false) {
  if(pitched)shimmer=std::make_unique<Shimmer>();
 }

 void prepare(double sampleRate) {
  rate=timefx::sampleRate(sampleRate);
  smoothing=timefx::step(rate,.025);
  preFadeLength=timefx::frames(rate,.030);
  preFadeRemaining=0;
  inputPole=timefx::pole(rate,100.);
  constexpr std::array<double,4> diffuserTimes{.00231,.00337,.00511,.00713};
  for(std::size_t ch=0;ch<inputs.size();++ch){
   auto& input=inputs[ch];
   input.preDelay.prepare(timefx::frames(rate,.25));
   input.low=0.f;
   for(std::size_t i=0;i<input.times.size();++i){
    input.times[i]=timefx::frames(rate,diffuserTimes[i]+ch*.00041);
    input.diffusers[i].prepare(input.times[i]);
   }
  }
  for(std::size_t i=0;i<tank.size();++i){
   tank[i].frames=timefx::frames(rate,tankTimes[i]);
   tank[i].delay.prepare(tank[i].frames);
   tank[i].low=0.f;
  }
  if(shimmer)shimmer->prepare(rate);
  started=false;
  update();
  current=target;
 }

 void configure(float decay,float preDelay,float damping,float diffusion,float width,float mix,
                float interval=12.f,float amount=0.f,float shimmerDamping=5200.f) noexcept {
  const Parameters next{decay,preDelay,damping,diffusion,width,mix,interval,amount,shimmerDamping};
  if(next==parameters)return;
  parameters=next;
  update();
  if(!started)current=target;
 }

 void setPreDelayCrossfade(bool enabled) noexcept {preCrossfade=enabled;}

 std::array<float,2> process(float left,float right) noexcept {
  if(rate==0.)return {left,right};
  started=true;
  for(std::size_t i=1;i<current.size();++i)
   current[i]=timefx::approach(current[i],target[i],smoothing);

  // The two delays stay fixed for each fade. If controls change during
  // it, the next fade takes the latest target after this one reaches its
  // endpoint. Turning the mode off also finishes the current fade.
  auto& preDelay=current[preDelayIndex];
  const float requested=target[preDelayIndex];
  if(preFadeRemaining==0){
   if(!preCrossfade)preDelay=timefx::approach(preDelay,requested,smoothing);
   else if(requested!=preDelay){
    nextPreDelay=requested;
    preFadeRemaining=preFadeLength;
   }
  }
  const bool preFading=preFadeRemaining!=0;
  const float fade=preFading?static_cast<float>(preFadeLength-preFadeRemaining+1)/preFadeLength:0.f;
  const float preBlend=fade*fade*(3.f-2.f*fade);

  const std::array<float,2> dry{left,right};
  std::array<float,2> excitation{},wet{};
  for(std::size_t ch=0;ch<inputs.size();++ch){
   auto& input=inputs[ch];
   const float clean=timefx::clean(dry[ch]);
   input.low+=inputPole*(clean-input.low);
   input.preDelay.push(clean-input.low);
   float sample=input.preDelay.interpolate(1.f+preDelay);
   if(preFading){
    const float next=input.preDelay.interpolate(1.f+nextPreDelay);
    sample=preBlend==1.f?next:sample+preBlend*(next-sample);
   }
   for(std::size_t i=0;i<input.times.size();++i)
    sample=input.diffusers[i].allpass(sample,input.times[i],current[diffusionIndex]*(i%2?-1.f:1.f));
   excitation[ch]=sample;
  }

  if(preFading&&--preFadeRemaining==0)preDelay=nextPreDelay;

  // The eight-line Householder reflection is orthogonal. Loss is set from
  // each line's actual delay, with additional frequency-dependent damping.
  float meanTwice=0.f;
  for(auto& line:tank){
   const float tap=line.delay.read(line.frames);
   line.low+=current[dampingIndex]*(tap-line.low);
   meanTwice+=.25f*line.low;
  }
  std::array<float,2> shifted{};
  if(shimmer){
   std::array<float,2> projection{};
   for(std::size_t ch=0;ch<projection.size();++ch){
    for(std::size_t i=0;i<tank.size();++i)
     projection[ch]+=signs[ch][i]*(tank[i].low-meanTwice);
    projection[ch]*=.125f;
   }
   const auto pitched=shimmer->process(projection,current[shiftDampingIndex]);
   for(std::size_t ch=0;ch<shifted.size();++ch){
    // Replace part of two feedback modes and bound the pitched contribution.
    const float limited=pitched[ch]/(1.f+2.f*std::abs(pitched[ch]));
    shifted[ch]=current[shimmerIndex]*(limited-projection[ch]);
   }
  }
  for(std::size_t i=0;i<tank.size();++i){
   const float injection=.23f*(signs[0][i]*excitation[0]+signs[1][i]*excitation[1]);
   const float feedback=tank[i].low-meanTwice+signs[0][i]*shifted[0]+signs[1][i]*shifted[1];
   tank[i].delay.push(injection+current[feedbackIndex+i]*feedback);
   wet[0]+=.38f*outputs[0][i]*tank[i].low;
   wet[1]+=.38f*outputs[1][i]*tank[i].low;
  }
  const float mid=.5f*(wet[0]+wet[1]);
  const float side=.5f*(wet[0]-wet[1])*current[widthIndex];
  const float mix=current[mixIndex];
  return {left+mix*(mid+side-left),right+mix*(mid-side-right)};
 }

private:
 void update() noexcept {
  if(rate==0.)return;
  target[preDelayIndex]=static_cast<float>(rate*.001*parameters.preDelay);
  target[dampingIndex]=timefx::pole(rate,parameters.damping);
  target[diffusionIndex]=.75f*parameters.diffusion;
  target[widthIndex]=parameters.width;
  target[mixIndex]=parameters.mix;
  target[shimmerIndex]=.7f*parameters.shimmer;
  target[shiftDampingIndex]=timefx::pole(rate,parameters.shimmerDamping);
  if(shimmer)shimmer->pitch.configure(parameters.interval,1.f);
  for(std::size_t i=0;i<tank.size();++i)
   target[feedbackIndex+i]=static_cast<float>(std::pow(.001,tank[i].frames/(rate*parameters.decay)));
 }

 static constexpr std::size_t preDelayIndex=0,dampingIndex=1,diffusionIndex=2,widthIndex=3,
                              mixIndex=4,shimmerIndex=5,shiftDampingIndex=6,feedbackIndex=7;
 static constexpr std::array<double,8> tankTimes{.02371,.02819,.03197,.03721,.04193,.04787,.05431,.06161};
 static constexpr std::array<std::array<float,8>,2> signs{{{1,-1,1,-1,1,-1,1,-1},{1,1,-1,-1,1,1,-1,-1}}};
 static constexpr std::array<std::array<float,8>,2> outputs{{{1,-1,1,-1,-1,1,-1,1},{1,1,-1,-1,-1,-1,1,1}}};
 double rate=0.;
 float smoothing=0.f,inputPole=0.f;
 bool started=false,preCrossfade=false;
 float nextPreDelay=0.f;
 std::size_t preFadeLength=1,preFadeRemaining=0;
 Parameters parameters;
 std::array<float,15> current{},target{};
 std::array<Input,2> inputs;
 std::array<Line,8> tank;
 std::unique_ptr<Shimmer> shimmer;
};
}
