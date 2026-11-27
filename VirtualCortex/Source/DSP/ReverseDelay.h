#pragma once
#include "TimeEffectPrimitives.h"
#include <array>

namespace vc {
class ReverseDelay {
 struct Grains {
  std::size_t length=2,offset=0;

  void advance() noexcept {
   if(++offset==length)offset=0;
  }

  float read(const timefx::Delay& delay,float swell) const noexcept {
   const auto half=length/2;
   const auto other=offset<half?offset+half:offset-half;
   const float ramp=static_cast<float>(offset<half?offset:length-offset)/static_cast<float>(half);
   const float smooth=ramp*ramp*(3.f-2.f*ramp);
   const float curved=smooth*smooth*smooth;
   const float opposite=1.f-smooth;
   const float a=smooth+swell*(curved-smooth);
   const float b=opposite+swell*(opposite*opposite*opposite-opposite);
   return (a*delay.read(length+2*offset)+b*delay.read(length+2*other))/(a+b);
  }
 };

public:
 static constexpr float maxTimeMs=2000.f;

 void prepare(double sampleRate) {
  rate=timefx::sampleRate(sampleRate);
  duck.prepare(rate);
  smoothing=timefx::step(rate,.02);
  transitionFrames=timefx::frames(rate,.03);
  // A reverse grain starts one window back. Reading backwards increases
  // its distance from the write head by two frames per output frame.
  const auto maximum=3*(2*timefx::frames(rate,maxTimeMs*.0005));
  for(auto& line:lines)line.prepare(maximum);
  low={};
  started=false;
  update();
  current=target;
  active={targetLength,0};
  next=active;
  transition=transitionFrames;
 }

 void configure(float milliseconds,float feedback,float swell,float cutoff,float width,float mix) noexcept {
  const std::array<float,6> values{milliseconds,feedback,swell,cutoff,width,mix};
  if(values==parameters)return;
  parameters=values;
  update();
  if(!started){
   current=target;
   active={targetLength,0};
   next=active;
  }
 }

 void setDucking(float amount,float releaseMs) noexcept {duck.configure(amount,releaseMs);}

 std::array<float,2> process(float left,float right) noexcept {
  if(rate==0.)return {left,right};
  started=true;
  if(transition==transitionFrames&&active.length!=targetLength){
   next={targetLength,active.offset*targetLength/active.length};
   transition=0;
  }
  for(std::size_t i=0;i<current.size();++i)
   current[i]=timefx::approach(current[i],target[i],smoothing);

  const std::array<float,2> dry{left,right};
  const bool changing=transition<transitionFrames;
  const float fraction=static_cast<float>(transition)/static_cast<float>(transitionFrames);
  const float blend=fraction*fraction*(3.f-2.f*fraction);
  for(std::size_t ch=0;ch<lines.size();++ch){
   auto& line=lines[ch];
   float wet=active.read(line,current[1]);
   if(changing)wet+=blend*(next.read(line,current[1])-wet);
   low[ch]+=current[2]*(wet-low[ch]);
   line.push(timefx::clean(dry[ch]+current[0]*low[ch]));
  }
  active.advance();
  if(changing){
   next.advance();
   if(++transition==transitionFrames)active=next;
  }
  const float mid=.5f*(low[0]+low[1]);
  const float side=.5f*(low[0]-low[1])*current[3];
  const float gain=duck.gain(left,right);
  return {left+current[4]*((mid+side)*gain-left),right+current[4]*((mid-side)*gain-right)};
 }

private:
 timefx::WetDucker duck;
 void update() noexcept {
  if(rate==0.)return;
  targetLength=2*timefx::frames(rate,.0005*std::clamp(parameters[0],25.f,maxTimeMs));
  target={parameters[1],parameters[2],timefx::pole(rate,parameters[3]),parameters[4],parameters[5]};
 }

 double rate=0.;
 bool started=false;
 float smoothing=0.f;
 std::size_t targetLength=2,transitionFrames=1,transition=1;
 Grains active,next;
 std::array<timefx::Delay,2> lines;
 std::array<float,2> low{};
 std::array<float,6> parameters{360.f,.28f,.65f,6500.f,1.f,.3f};
 std::array<float,5> current{},target{};
};
}
