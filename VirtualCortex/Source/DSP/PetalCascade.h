#pragma once
#include "TimeEffectPrimitives.h"

namespace vc {
// Two overlapping grains read a continuous stereo delay. Each trip through
// the feedback loop transposes again, so a single note forms a staircase.
class PetalCascade {
public:
 void prepare(double sampleRate) {
  rate = timefx::sampleRate(sampleRate);
  for (auto& line : lines) line.prepare(static_cast<size_t>(rate * 1.6));
  phase = 0.;
  tone = {};
  smoothing = timefx::step(rate, .025);
  configure(delayMs, interval, regeneration, cutoff, cross, blend);
  distance = delayMs * .001 * rate;
  increment = targetIncrement;
 }
 void configure(float milliseconds, float semitones, float feedback, float hz,
                float crossfeed, float mix) noexcept {
  delayMs = milliseconds;
  interval = semitones;
  regeneration = feedback;
  cutoff = hz;
  cross = crossfeed;
  blend = mix;
  targetIncrement = (1. - std::exp2(double(interval) / 12.)) / (.08 * rate);
  coefficient = timefx::pole(rate, cutoff);
 }
 std::array<float,2> process(float left, float right) noexcept {
  distance += smoothing * (rate * .001 * delayMs - distance);
  increment += smoothing * (targetIncrement - increment);
  const double other = phase < .5 ? phase + .5 : phase - .5;
  // Complementary raised cosine windows hide the head wraps.
  const float w = static_cast<float>(.5 - .5 * std::cos(2. * timefx::pi * phase));
  const float first = static_cast<float>(distance + .08 * rate * phase);
  const float second = static_cast<float>(distance + .08 * rate * other);
  const std::array<float,2> dry{left,right};
  std::array<float,2> output{};
  for (size_t c = 0; c < lines.size(); ++c) {
   const float wet = w * lines[c].interpolate(first) + (1.f-w) * lines[c].interpolate(second);
   tone[c] += coefficient * (wet - tone[c]);
   output[c] = dry[c] + blend * (tone[c] - dry[c]);
  }
  for (size_t c = 0; c < lines.size(); ++c)
   lines[c].push(timefx::clean(dry[c] + regeneration * ((1.f-cross)*tone[c] + cross*tone[1-c])));
  phase += increment;
  phase -= std::floor(phase);
  return output;
 }
private:
 std::array<timefx::Delay,2> lines;
 std::array<float,2> tone{};
 double rate=48000., phase=0., distance=0., increment=0., targetIncrement=0.;
 float delayMs=280.f, interval=7.f, regeneration=.45f, cutoff=4800.f, cross=.35f, blend=.4f;
 float smoothing=0.f, coefficient=0.f;
};
}
