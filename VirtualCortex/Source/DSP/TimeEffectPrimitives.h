#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace vc::timefx {
inline constexpr double pi=3.14159265358979323846;

inline double sampleRate(double rate) noexcept {
 return std::isfinite(rate)?std::clamp(rate,8000.,192000.):48000.;
}

inline float pole(double rate,double hz) noexcept {
 return static_cast<float>(-std::expm1(-2*pi*std::min(hz,.45*rate)/rate));
}

inline float step(double rate,double seconds) noexcept {
 return static_cast<float>(-std::expm1(-1./(rate*seconds)));
}

inline float approach(float value,float target,float coefficient) noexcept {
 const float difference=target-value;
 return std::abs(difference)<=1.e-7f?target:value+coefficient*difference;
}

inline float clean(float sample) noexcept {
 return std::isfinite(sample)?std::clamp(sample,-8.f,8.f):0.f;
}

// Symmetric half-band used on each side of 2x nonlinear processing.
struct HalfBand2x {
 void push(float sample) noexcept {
  if(++position==samples.size())position=0;
  samples[position]=sample;
 }

 float filtered() const noexcept {
  return .5f*at(8)
      -.00357721924f*(at(1)+at(15))
      +.0208017836f*(at(3)+at(13))
      -.0728529197f*(at(5)+at(11))
      +.305628355f*(at(7)+at(9));
 }

private:
 float at(std::size_t distance) const noexcept {
  return samples[position>=distance?position-distance:position+samples.size()-distance];
 }
 std::array<float,17> samples{};
 std::size_t position=0;
};

// One envelope for the stereo wet output. Keep this gain outside the
// repeat feedback loop so the input can duck repeats without cutting tails.
class WetDucker {
public:
 void prepare(double sampleRate) noexcept {
  rate=sampleRate;
  attack=step(rate,.005);
  release=step(rate,releaseMs*.001);
  smoothing=step(rate,.020);
  envelope=0.f;
  amount=target;
  started=false;
 }

 void configure(float depth,float milliseconds) noexcept {
  target=depth;
  if(!started)amount=target;
  if(milliseconds!=releaseMs){
   releaseMs=milliseconds;
   release=step(rate,releaseMs*.001);
  }
 }

 float gain(float left,float right) noexcept {
  started=true;
  amount=approach(amount,target,smoothing);
  const float peak=std::max(std::abs(clean(left)),std::abs(clean(right)));
  envelope=approach(envelope,peak,peak>envelope?attack:release);
  return 1.f/(1.f+8.f*amount*envelope);
 }

private:
 double rate=48000.;
 float attack=0.f,release=0.f,smoothing=0.f,releaseMs=250.f;
 float envelope=0.f,amount=0.f,target=0.f;
 bool started=false;
};

class Delay {
public:
 void prepare(std::size_t frames) {
  samples.assign(frames+4,0.f);
  next=0;
 }

 float read(std::size_t frames) const noexcept {
  const auto position=next>=frames?next-frames:samples.size()+next-frames;
  return samples[position];
 }

 float interpolate(float frames) const noexcept {
  const auto whole=static_cast<std::size_t>(frames);
  const float a=read(whole),b=read(whole+1);
  return a+(b-a)*(frames-static_cast<float>(whole));
 }

 void push(float value) noexcept {
  samples[next]=std::abs(value)<1.e-20f?0.f:value;
  if(++next==samples.size())next=0;
 }

 float allpass(float input,std::size_t frames,float coefficient) noexcept {
  const float delayed=read(frames);
  const float output=delayed-coefficient*input;
  push(input+coefficient*output);
  return output;
 }

private:
 std::vector<float> samples;
 std::size_t next=0;
};

inline std::size_t frames(double rate,double seconds) noexcept {
 return std::max<std::size_t>(1,static_cast<std::size_t>(std::lround(rate*seconds)));
}
}
