#pragma once
#include "TimeEffectPrimitives.h"
#include <array>
#include <complex>

namespace vc {
class PolyphonicPitchShift {
 using Complex=std::complex<float>;

 struct Bin {
  float magnitude=0.f,phase=0.f,previousPhase=0.f,synthesisPhase=0.f;
  float frequency=0.f;
  bool tracked=false;
 };

 struct Channel {
  std::vector<float> input,overlap,shortOverlap;
  std::vector<Complex> spectrum,shifted;
  std::vector<Bin> bins;
  std::vector<std::size_t> peaks;
  bool hadSignal=false;
 };

public:
 explicit PolyphonicPitchShift(bool enableShortWindow=false) noexcept
     : hasShortWindow(enableShortWindow) {}

 void prepare(double sampleRate) {
  rate=timefx::sampleRate(sampleRate);
  size=1024;
  while(size<rate*.0625)size*=2;
  hop=size/4;
  position=elapsed=0;
  sharedChannelState=true;
  window.resize(size);
  synthesisWindow.resize(size/2);
  roots.resize(size/2);
  reversed.resize(size);
  for(std::size_t i=0,j=0;i<size;++i){
   reversed[i]=j;
   for(std::size_t bit=size/2;bit>0;bit/=2){
    j^=bit;
    if(j&bit)break;
   }
   const float hann=static_cast<float>(.5-.5*std::cos(2*timefx::pi*i/size));
   window[i]=std::sqrt(hann);
  }
  // Two half-window synthesis overlaps sum to unity. Read the latter
  // half of the inverse FFT to retain the longer analysis resolution
  // while keeping the nominal delay to half the analysis window.
  for(std::size_t i=0;i<synthesisWindow.size();++i){
   const double angle=2*timefx::pi*i/synthesisWindow.size();
   synthesisWindow[i]=static_cast<float>(.5-.5*std::cos(angle))/window[size/2+i];
  }
  if(hasShortWindow){
   shortWindow.resize(5*size/16);
   const std::size_t overlap=shortWindow.size()-hop;
   const std::size_t offset=size-shortWindow.size();
   for(std::size_t i=0;i<shortWindow.size();++i){
    const auto distance=i<hop?i:shortWindow.size()-i;
    const double phase=std::min(1.,static_cast<double>(distance)/overlap);
    // The two edges are complementary. The plateau emits continuously
    // between them while the FFT keeps its original observation window.
    shortWindow[i]=static_cast<float>(.5-.5*std::cos(timefx::pi*phase))/window[offset+i];
   }
  }
  for(std::size_t i=0;i<roots.size();++i){
   const double angle=-2*timefx::pi*i/size;
   roots[i]={static_cast<float>(std::cos(angle)),static_cast<float>(std::sin(angle))};
  }
  for(auto& channel:channels){
   channel.input.assign(size,0.f);
   channel.overlap.assign(size,0.f);
   if(hasShortWindow)channel.shortOverlap.assign(size,0.f);
   channel.spectrum.assign(size,{});
   channel.shifted.assign(size,{});
   channel.bins.assign(size/2+1,{});
   channel.peaks.resize(size/2);
   channel.hadSignal=false;
  }
  pitchSmoothing=timefx::step(rate,.045);
  mixSmoothing=timefx::step(rate,.015);
  semitones=targetSemitones;
  mix=targetMix;
  shiftedMix=targetSemitones==0.f?0.f:1.f;
  delayFadeLength=timefx::frames(rate,.020);
  delayFadePosition=shortDelaySelected?delayFadeLength:0;
  started=false;
 }

 void configure(float semitoneOffset,float blend,bool shortDelay=false) noexcept {
  targetSemitones=semitoneOffset;
  targetMix=blend;
  shortDelaySelected=hasShortWindow&&shortDelay;
  if(!started){
   semitones=targetSemitones;
   mix=targetMix;
   shiftedMix=targetSemitones==0.f?0.f:1.f;
   delayFadePosition=shortDelaySelected?delayFadeLength:0;
  }
 }

 std::size_t wetLatencySamples(bool shortDelay=false) const noexcept {
  return shortDelay&&hasShortWindow?shortWindow.size():synthesisWindow.size();
 }

 std::array<float,2> process(float left,float right,bool stereo=true) noexcept {
  if(size==0)return {left,right};
  started=true;
  semitones=timefx::approach(semitones,targetSemitones,pitchSmoothing);
  mix=timefx::approach(mix,targetMix,mixSmoothing);
  shiftedMix=timefx::approach(shiftedMix,targetSemitones==0.f?0.f:1.f,mixSmoothing);
  if(shortDelaySelected&&delayFadePosition<delayFadeLength)++delayFadePosition;
  else if(!shortDelaySelected&&delayFadePosition>0)--delayFadePosition;
  const float t=static_cast<float>(delayFadePosition)/static_cast<float>(delayFadeLength);
  const float delayBlend=t*t*(3.f-2.f*t);
  const float cleanLeft=timefx::clean(left),cleanRight=timefx::clean(right);
  if(sharedChannelState&&cleanLeft!=cleanRight){
   // Identical input histories only need one FFT. At their first split,
   // copy the pending wet frames and tracked phases before using both.
   auto& source=channels[0];
   auto& destination=channels[1];
   std::copy(source.overlap.begin(),source.overlap.end(),destination.overlap.begin());
   std::copy(source.shortOverlap.begin(),source.shortOverlap.end(),destination.shortOverlap.begin());
   std::copy(source.bins.begin(),source.bins.end(),destination.bins.begin());
   destination.hadSignal=source.hadSignal;
   sharedChannelState=false;
  }
  channels[0].input[position]=cleanLeft;
  channels[1].input[position]=cleanRight;
  const auto readWet=[&](Channel& channel){
   float wet=channel.overlap[position];
   channel.overlap[position]=0.f;
   if(hasShortWindow){
    const float shortWet=channel.shortOverlap[position];
    channel.shortOverlap[position]=0.f;
    if(delayBlend==1.f)wet=shortWet;
    else if(delayBlend>0.f)wet+=delayBlend*(shortWet-wet);
   }
   return wet;
  };
  const float leftWet=readWet(channels[0]);
  const float rightWet=sharedChannelState?leftWet:readWet(channels[1]);
  const float blend=mix*shiftedMix;
  std::array<float,2> result{left+blend*(leftWet-left),right+blend*(rightWet-right)};
  position=(position+1)&(size-1);
  if(++elapsed==hop){
   elapsed=0;
   const float ratio=std::exp2(semitones/12.f);
   render(channels[0],ratio);
   // After a split, keep independent phases through mono routing so that
   // switching back to stereo resumes the right channel without a hole.
   if(!sharedChannelState)render(channels[1],ratio);
  }
  if(!stereo)result[1]=result[0];
  return result;
 }

private:
 void transform(std::vector<Complex>& data,bool inverse) noexcept {
  for(std::size_t i=0;i<size;++i){
   if(i<reversed[i])std::swap(data[i],data[reversed[i]]);
  }
  for(std::size_t span=2;span<=size;span*=2){
   const auto half=span/2;
   const auto stride=size/span;
   for(std::size_t start=0;start<size;start+=span){
    for(std::size_t i=0;i<half;++i){
     const Complex root=roots[i*stride];
     const Complex odd=data[start+i+half]*(inverse?std::conj(root):root);
     const Complex even=data[start+i];
     data[start+i]=even+odd;
     data[start+i+half]=even-odd;
    }
   }
  }
 }

 void render(Channel& channel,float ratio) noexcept {
  const auto mask=size-1;
  const auto nyquist=size/2;
  constexpr float twoPi=static_cast<float>(2*timefx::pi);
  const float radiansPerBin=twoPi*static_cast<float>(hop)/static_cast<float>(size);
  float peakInput=0.f;
  for(std::size_t i=0;i<size;++i){
   const float sample=channel.input[(position+i)&mask]*window[i];
   channel.spectrum[i]={sample,0.f};
   peakInput=std::max(peakInput,std::abs(sample));
  }
  if(peakInput<1.e-12f){
   if(channel.hadSignal){
    for(auto& bin:channel.bins)bin.tracked=false;
    channel.hadSignal=false;
   }
   return;
  }
  channel.hadSignal=true;
  transform(channel.spectrum,false);
  std::fill(channel.shifted.begin(),channel.shifted.end(),Complex{});

  // Use the phase advance to derive each bin's instantaneous frequency.
  // Keeping each peak's neighbouring bins locked to its synthesis phase
  // preserves the main lobe of each note during independent pitch shifts.
  for(std::size_t i=0;i<=nyquist;++i){
   auto& bin=channel.bins[i];
   const auto sample=channel.spectrum[i];
   bin.magnitude=std::abs(sample);
   bin.phase=std::atan2(sample.imag(),sample.real());
   const float centre=radiansPerBin*static_cast<float>(i);
   if(bin.tracked){
    const float error=std::remainder(bin.phase-bin.previousPhase-centre,twoPi);
    bin.frequency=(centre+error)/radiansPerBin;
    bin.synthesisPhase=std::remainder(bin.synthesisPhase+(centre+error)*ratio,twoPi);
   }else{
    bin.frequency=static_cast<float>(i);
    bin.synthesisPhase=bin.phase;
   }
   bin.tracked=bin.magnitude>1.e-5f;
   bin.previousPhase=bin.phase;
  }
  std::size_t peakCount=0;
  for(std::size_t i=1;i<nyquist;++i){
   const auto& bin=channel.bins[i];
   if(bin.tracked&&bin.magnitude>=channel.bins[i-1].magnitude&&bin.magnitude>channel.bins[i+1].magnitude)
    channel.peaks[peakCount++]=i;
  }
  if(peakCount){
   std::size_t peakIndex=0;
   std::size_t peak=channel.peaks[0];
   int offset=destinationOffset(channel.bins[peak],peak,ratio);
   for(std::size_t i=1;i<nyquist;++i){
    if(peakIndex+1<peakCount&&2*i>peak+channel.peaks[peakIndex+1]){
     peak=channel.peaks[++peakIndex];
     offset=destinationOffset(channel.bins[peak],peak,ratio);
    }
    const int destination=static_cast<int>(i)+offset;
    if(destination<=0||destination>=static_cast<int>(nyquist))continue;
    const auto& anchor=channel.bins[peak];
    // Fade peaks in the final 3% of the input or transposed Nyquist band.
    const float peakAtOutput=anchor.frequency*ratio;
    const float edge=std::clamp((static_cast<float>(nyquist)-std::max(anchor.frequency,peakAtOutput))/
                                (.03f*static_cast<float>(nyquist)),0.f,1.f);
    const auto& bin=channel.bins[i];
    channel.shifted[static_cast<std::size_t>(destination)]+=std::polar(edge*bin.magnitude,
        anchor.synthesisPhase+bin.phase-anchor.phase);
   }
  }
  for(std::size_t i=1;i<nyquist;++i)channel.shifted[size-i]=std::conj(channel.shifted[i]);
  transform(channel.shifted,true);
  const float scale=1.f/static_cast<float>(size);
  const auto accumulate=[&](const std::vector<float>& coefficients,std::vector<float>& output){
   const auto offset=size-coefficients.size();
   for(std::size_t i=0;i<coefficients.size();++i)
    output[(position+i)&mask]+=scale*coefficients[i]*channel.shifted[offset+i].real();
  };
  accumulate(synthesisWindow,channel.overlap);
  if(hasShortWindow)accumulate(shortWindow,channel.shortOverlap);
 }

 static int destinationOffset(const Bin& bin,std::size_t index,float ratio) noexcept {
  return static_cast<int>(std::lround(bin.frequency*ratio))-static_cast<int>(index);
 }

 const bool hasShortWindow;
 double rate=0.;
 std::size_t size=0,hop=0,position=0,elapsed=0;
 bool started=false,sharedChannelState=true;
 float pitchSmoothing=0.f,mixSmoothing=0.f,semitones=0.f,mix=1.f,shiftedMix=0.f;
 float targetSemitones=0.f,targetMix=1.f;
 bool shortDelaySelected=false;
 std::size_t delayFadePosition=0,delayFadeLength=1;
 std::vector<float> window,synthesisWindow,shortWindow;
 std::vector<Complex> roots;
 std::vector<std::size_t> reversed;
 std::array<Channel,2> channels;
};
}
