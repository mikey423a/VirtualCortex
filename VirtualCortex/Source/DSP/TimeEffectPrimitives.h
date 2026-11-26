#pragma once
#include <algorithm>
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
