#pragma once
#include "TimeEffectPrimitives.h"
#include <array>

namespace vc {
class TapeEcho {
 struct Track {
  timefx::Delay tape;
  float tone=0.f,bass=0.f;
 };

public:
 static constexpr float maxTimeMs=2000.f;

 void prepare(double sampleRate) {
  rate=timefx::sampleRate(sampleRate);
  smoothing=timefx::step(rate,.025);
  // Bound the movement of the read head during large automation jumps.
  timeSmoothing=timefx::step(rate,.16);
  bassPole=timefx::pole(rate,65.);
  for(auto& track:tracks){
   track.tape.prepare(timefx::frames(rate,2.24));
   track.tone=track.bass=0.f;
  }
  wowPhase=flutterPhase=0.;
  started=false;
  update();
  current=target;
 }

 void configure(float milliseconds,float feedback,float drive,float cutoff,float wow,
                float flutter,float spread,float mix) noexcept {
  const std::array<float,8> values{milliseconds,feedback,drive,cutoff,wow,flutter,spread,mix};
  if(values==parameters)return;
  parameters=values;
  update();
  if(!started)current=target;
 }

 std::array<float,2> process(float left,float right) noexcept {
  if(rate==0.)return {left,right};
  started=true;
  const float desiredMove=timeSmoothing*(target[0]-current[0]);
  current[0]+=std::clamp(desiredMove,-.45f,.45f);
  for(std::size_t i=1;i<current.size();++i)
   current[i]=timefx::approach(current[i],target[i],smoothing);
  wowPhase+=.57/rate;
  flutterPhase+=5.8/rate;
  if(wowPhase>=1.)wowPhase-=1.;
  if(flutterPhase>=1.)flutterPhase-=1.;

  const std::array<float,2> dry{left,right};
  std::array<float,2> wet{};
  for(std::size_t ch=0;ch<tracks.size();++ch){
   auto& track=tracks[ch];
   const double offset=static_cast<double>(ch)*.12*current[6];
   const float wow=static_cast<float>(std::sin(2*timefx::pi*(wowPhase+offset)))*current[4];
   const float flutter=static_cast<float>(std::sin(2*timefx::pi*(flutterPhase-offset)))*current[5];
   const float distance=current[0]*(1.f+(ch==0?-.105f:.105f)*current[6])+wow+flutter;
   const float read=track.tape.interpolate(distance);
   track.tone+=current[3]*(read-track.tone);
   track.bass+=bassPole*(track.tone-track.bass);
   wet[ch]=track.tone-track.bass;
   const float record=timefx::clean(dry[ch]+current[1]*wet[ch]);
   track.tape.push(record/(1.f+current[2]*std::abs(record)));
  }
  return {left+current[7]*(wet[0]-left),right+current[7]*(wet[1]-right)};
 }

private:
 void update() noexcept {
  if(rate==0.)return;
  const float time=std::clamp(parameters[0],25.f,maxTimeMs);
  const float drive=.4f*(std::pow(10.f,parameters[2]/20.f)-1.f);
  target={static_cast<float>(rate*.001*time),parameters[1],drive,timefx::pole(rate,parameters[3]),
          static_cast<float>(rate*.0035*parameters[4]),static_cast<float>(rate*.00065*parameters[5]),
          parameters[6],parameters[7]};
 }

 double rate=0.,wowPhase=0.,flutterPhase=0.;
 float smoothing=0.f,timeSmoothing=0.f,bassPole=0.f;
 bool started=false;
 std::array<Track,2> tracks;
 std::array<float,8> parameters{345.f,.38f,7.f,4500.f,.32f,.21f,.35f,.3f};
 std::array<float,8> current{},target{};
};
}
