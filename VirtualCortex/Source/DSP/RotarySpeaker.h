#pragma once
#include "TimeEffectPrimitives.h"
#include <array>

namespace vc {
class RotarySpeaker {
 struct Speaker {
  timefx::Delay horn,drum;
  float low=0.f;
 };

public:
 void prepare(double sampleRate) {
  rate=timefx::sampleRate(sampleRate);
  smoothing=timefx::step(rate,.02);
  for(auto& channel:channels){
   channel.horn.prepare(timefx::frames(rate,.005));
   channel.drum.prepare(timefx::frames(rate,.006));
   channel.low=0.f;
  }
  hornPhase=0.;
  drumPhase=.37;
  started=false;
  update();
  current=target;
  hornSpeed=target[0];
  drumSpeed=target[1];
 }

 void configure(float slow,float fast,float ramp,float crossover,float depth,
                float balance,float width,float mix,float fastOn) noexcept {
  const std::array<float,9> values{slow,fast,ramp,crossover,depth,balance,width,mix,fastOn};
  if(values==parameters)return;
  parameters=values;
  update();
  if(!started){
   current=target;
   hornSpeed=target[0];
   drumSpeed=target[1];
  }
 }

 std::array<float,2> process(float left,float right,bool stereo) noexcept {
  if(rate==0.)return {left,right};
  started=true;
  for(std::size_t i=2;i<current.size();++i)
   current[i]=timefx::approach(current[i],target[i],smoothing);
  hornSpeed=timefx::approach(hornSpeed,target[0],current[2]);
  drumSpeed=timefx::approach(drumSpeed,target[1],current[3]);
  hornPhase+=hornSpeed/rate;
  drumPhase+=drumSpeed/rate;
  if(hornPhase>=1.)hornPhase-=1.;
  if(drumPhase>=1.)drumPhase-=1.;
  const std::array<float,2> dry{left,right};
  std::array<float,2> wet{};
  for(std::size_t ch=0;ch<channels.size();++ch){
   auto& channel=channels[ch];
   const float clean=timefx::clean(dry[ch]);
   channel.low+=current[4]*(clean-channel.low);
   const double spread=stereo?.2*current[7]*(ch==0?-1.:1.):0.;
   const double hornAngle=2*timefx::pi*(hornPhase+spread);
   const double drumAngle=2*timefx::pi*(drumPhase-spread);
   const float hornDelay=static_cast<float>(rate*(.0023+.0016*current[5]*std::sin(hornAngle)));
   const float drumDelay=static_cast<float>(rate*(.0035+.0012*current[5]*std::sin(drumAngle)));
   const float hornGain=1.f+.48f*current[5]*static_cast<float>(std::cos(hornAngle));
   const float drumGain=1.f+.33f*current[5]*static_cast<float>(std::cos(drumAngle));
   const float horn=channel.horn.interpolate(hornDelay)*hornGain;
   const float drum=channel.drum.interpolate(drumDelay)*drumGain;
   channel.horn.push(clean-channel.low);
   channel.drum.push(channel.low);
   wet[ch]=2.f*(current[6]*horn+(1.f-current[6])*drum);
  }
  const float mix=current[8];
  return {left+mix*(wet[0]-left),right+mix*(wet[1]-right)};
 }

private:
 void update() noexcept {
  if(rate==0.)return;
  const float speed=parameters[8]>.5f?parameters[1]:parameters[0];
  target={speed,speed*(parameters[8]>.5f?.72f:.81f),
          timefx::step(rate,parameters[2]*.45),timefx::step(rate,parameters[2]),
          timefx::pole(rate,parameters[3]),parameters[4],parameters[5],parameters[6],parameters[7]};
 }

 double rate=0.,hornPhase=0.,drumPhase=0.;
 float smoothing=0.f,hornSpeed=0.f,drumSpeed=0.f;
 bool started=false;
 std::array<Speaker,2> channels;
 std::array<float,9> parameters{.8f,6.2f,1.2f,850.f,.8f,.55f,.8f,1.f,0.f};
 std::array<float,9> current{},target{};
};
}
