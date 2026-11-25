#pragma once
#include "GridExecutor.h"
#include "RowRouting.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace vc {
// Four independent parallel lanes. Each enabled lane receives the same input.
// Caller owns per-lane/per-channel DSP state and provides a noexcept callback.
// Compile/configure on the control thread; publish at an audio-safe boundary.
class ParallelGrid {
public:
 bool configure(const SignalGrid& grid, const std::array<bool, SignalGrid::rows>& enabled) noexcept {
  std::array<GridExecutor, SignalGrid::rows> next{};
  for (std::size_t row=0; row<SignalGrid::rows; ++row) {
   // A row that was just disabled still needs its plan for the Custom fade.
   GridPlan plan;
   if (!compileRow(grid,row,plan) || !next[row].configure(plan)) return false;
  }
  lanes_=next;
  enabled_=enabled;
  return true;
 }
 template<class DSP>
 float processSample(float input, DSP&& dsp) const noexcept {
  const float dry=std::isfinite(input)?input:0.f;
  float sum=0.f;
  std::size_t active=0;
  for (std::size_t row=0; row<SignalGrid::rows; ++row) {
   if (!enabled_[row]) continue;
   ++active;
   float x=dry;
   const auto& plan=lanes_[row].plan();
   for (std::size_t i=0; i<plan.count; ++i) {
    x=dsp(row,plan.blocks[i],x);
    if (!std::isfinite(x)) { x=0.f; break; }
   }
   sum+=x;
  }
  if (active==0) return dry;
  const float result=sum/static_cast<float>(active);
  return std::isfinite(result)?result:0.f;
 }
 // Callback receives the physical grid column, allowing truly independent
 // DSP state for repeated effect types in the same row.
 template<class DSP>
 float processSampleIndexed(float input, DSP&& dsp) const noexcept {
  const float dry=std::isfinite(input)?input:0.f;
  float sum=0.f;
  std::size_t active=0;
  for (std::size_t row=0;row<SignalGrid::rows;++row) {
   if (!enabled_[row]) continue;
   ++active;
   float x=dry;
   const auto& plan=lanes_[row].plan();
   for (std::size_t i=0;i<plan.count;++i) {
    x=dsp(row,static_cast<std::size_t>(plan.columns[i]),plan.blocks[i],x);
    if (!std::isfinite(x)) {x=0.f;break;}
   }
   sum+=x;
  }
  return active==0?dry:(std::isfinite(sum)?sum/static_cast<float>(active):0.f);
 }
 enum class Mode { Parallel, Series, DualMono, Custom };
 bool setRowRouting(const RowRouting& c)noexcept {
  if(!RowRouting::valid(c))return false;custom_=c;
  for(int r=0;r<4;++r){const auto& p=c.rows[r];const float gain=std::pow(10.f,p.gainDb/20.f)*(p.invert?-1.f:1.f);
   targets_[r]={gain*(p.balance>0?1-p.balance:1),gain*(p.balance<0?1+p.balance:1)};
  }return true;
 }
 void setSmoothSourceTaps(bool enabled) noexcept {
  if (enabled != smoothTaps_) tapStates_ = {};
  smoothTaps_ = enabled;
 }
 void setSmoothRowEntries(bool enabled) noexcept {
  if (enabled != smoothEntries_) entryStates_ = {};
  smoothEntries_ = enabled;
 }
 void setSmoothRowOutputs(bool enabled) noexcept {
  if (enabled != smoothOutputs_) outputStates_ = {};
  smoothOutputs_ = enabled;
 }
 void setSmoothSources(bool enabled) noexcept {
  if (enabled != smoothSources_) sourceStates_ = {};
  smoothSources_ = enabled;
 }
 void setSmoothRowSwitches(bool enabled) noexcept {
  if(enabled!=smoothRowSwitches_) rowSwitchStates_={};
  smoothRowSwitches_=enabled;
 }
 void prepareMixer(double rate)noexcept {rowSwitchStates_={};tapStates_={};entryStates_={};outputStates_={};sourceStates_={};tapFrames_=static_cast<unsigned>(std::lround((std::isfinite(rate)?std::clamp(rate,8000.,192000.):48000.)*.005));mixerCoefficient_=std::exp(-1./((std::isfinite(rate)?std::clamp(rate,8000.,192000.):48000.)*.01));gains_=targets_;}
 template<class DSP>
 std::array<float,2> processCustom(std::array<float,2> input,DSP&& dsp)noexcept {
  for(auto& x:input)if(!std::isfinite(x))x=0;
  std::array<std::array<std::array<float,2>,9>,4> taps{};std::array<std::array<float,2>,4> bus{};std::array<double,2> sum{};double outputs=0;
  std::array<double,SignalGrid::rows> rowWeights{};
  for(unsigned r=0;r<4;++r){
   for(int ch=0;ch<2;++ch){const float t=targets_[r][ch];gains_[r][ch]=(float)(t+mixerCoefficient_*(gains_[r][ch]-t));if(std::abs(gains_[r][ch]-t)<1.e-7f)gains_[r][ch]=t;}
   const double rowWeight=smoothRowSwitches_
       ? static_cast<double>(rowSwitchStates_[r].step(enabled_[r],tapFrames_))/tapFrames_
       : (enabled_[r]?1.:0.);
   rowWeights[r]=rowWeight;
   if(rowWeight==0.){
    if(smoothTaps_)tapStates_[r]={};
    if(smoothEntries_)entryStates_[r]={};
    if(smoothOutputs_)outputStates_[r]={};
    if(smoothSources_)sourceStates_[r]={};
    continue;
   }
   const auto& route=custom_.rows[r];
   const double inputWeight=sourceWeight(sourceStates_[r][0],(route.sources&1u)!=0);
   std::array<double,2> incoming{};
   if(inputWeight>0.)incoming={inputWeight*input[0],inputWeight*input[1]};
   double count=inputWeight;
   for(unsigned from=0;from<r;++from){
    auto& transition=tapStates_[r][from];
    auto& source=sourceStates_[r][from+1];
    if(rowWeights[from]==0.){
     if(smoothTaps_)transition={};
     if(smoothSources_)source={};
     continue;
    }
    const bool connected=(route.sources&(2u<<from))!=0;
    // Include the source row's fade in both its signal and averaging weight.
    const double weight=rowWeights[from]*sourceWeight(source,connected);
    if(weight==0.){
     if(smoothTaps_)transition={};
     continue;
    }
    // Keep reading the last connected tap throughout the disconnect fade.
    if(connected)source.tap=route.sourceTaps[from];
    const auto signal=smoothTaps_ ? transition.read(taps[from],source.tap,tapFrames_) : taps[from][source.tap];
    for(int ch=0;ch<2;++ch)incoming[ch]+=weight*signal[ch];
    count+=weight;
   }
   const double inputDivisor=custom_.average?std::max(1.,count):1.;
   std::array<float,2> frame{};for(int ch=0;ch<2;++ch)frame[ch]=(float)(incoming[ch]/inputDivisor);
   if(route.channel){const float mono=route.channel==1?frame[0]:route.channel==2?frame[1]:(frame[0]+frame[1])*.5f;frame={mono,mono};}
   const auto& plan=lanes_[r].plan();std::size_t index=0;
   auto storeTap=[&](unsigned boundary){for(int ch=0;ch<2;++ch){const float value=frame[ch]*gains_[r][ch];taps[r][boundary][ch]=std::isfinite(value)?value:0.f;}};
   storeTap(0);
   for(unsigned column=0;column<8;++column){
    if(index<plan.count&&(unsigned)plan.columns[index]==column){
     const bool included = column >= static_cast<unsigned>(route.entryColumn);
     const unsigned wetFrames = smoothEntries_
         ? entryStates_[r][column].step(included, tapFrames_)
         : (included ? tapFrames_ : 0);
     if (wetFrames != 0) {
      auto wet = dsp(r, column, plan.blocks[index], frame);
      for (auto& sample : wet) if (!std::isfinite(sample)) sample = 0;
      if (wetFrames == tapFrames_) frame = wet;
      else {
       const float mix = static_cast<float>(wetFrames) / static_cast<float>(tapFrames_);
       for (unsigned ch=0; ch<2; ++ch) frame[ch] = (1.f-mix)*frame[ch] + mix*wet[ch];
      }
     }
     ++index;
    } else if (smoothEntries_) entryStates_[r][column] = {};
    storeTap(column+1);
   }
   for(int ch=0;ch<2;++ch){bus[r][ch]=frame[ch]*gains_[r][ch];if(!std::isfinite(bus[r][ch]))bus[r][ch]=0;}
   const double outputWeight = smoothOutputs_
       ? static_cast<double>(outputStates_[r].step(route.output,tapFrames_))/tapFrames_
       : (route.output ? 1. : 0.);
   const double weight=rowWeight*outputWeight;
   outputs+=weight;
   if(weight>0.)for(int ch=0;ch<2;++ch)sum[ch]+=weight*bus[r][ch];
  }
  // Keep a fading sole output audible proportionately by flooring the divisor.
  const double divisor=custom_.average?std::max(1.,outputs):1.;
  std::array<float,2> out{};for(int ch=0;ch<2;++ch){out[ch]=(float)(sum[ch]/divisor);if(!std::isfinite(out[ch]))out[ch]=0;}return out;
 }
 // DualMono: input/output L uses rows 1->2; R uses rows 3->4.
 // Callback carries channel and physical slot; no signal crosses chains.
 template<class DSP>
 std::array<float,2> processFrame(std::array<float,2> input,Mode mode,DSP&& dsp) noexcept {
  if(mode==Mode::Custom)return processCustom(input,[&](std::size_t r,std::size_t c,BlockType b,std::array<float,2>x){return std::array<float,2>{dsp(0,r,c,b,x[0]),dsp(1,r,c,b,x[1])};});
  for(auto& x:input)if(!std::isfinite(x))x=0.f;
  std::array<float,2> output{};
  for(std::size_t channel=0;channel<2;++channel){
   if(mode==Mode::Parallel){
    output[channel]=processSampleIndexed(input[channel],[&](std::size_t r,std::size_t c,BlockType b,float x) noexcept {return dsp(channel,r,c,b,x);});
    continue;
   }
   float x=input[channel];
   const std::size_t first=mode==Mode::DualMono?channel*2:0;
   const std::size_t end=mode==Mode::DualMono?first+2:4;
   for(std::size_t row=first;row<end;++row){
    if(!enabled_[row])continue;
    const auto& plan=lanes_[row].plan();
    for(std::size_t i=0;i<plan.count;++i){
     x=dsp(channel,row,plan.columns[i],plan.blocks[i],x);
     if(!std::isfinite(x)){x=0.f;break;}
    }
   }
   output[channel]=x;
  }
  return output;
 }
 // Stereo devices are invoked once per frame, not once per channel.
 // DualMono deliberately remains on processFrame until each device has an
 // explicit mono policy; calling this method in that mode is dry passthrough.
 template<class DSP>
 std::array<float,2> processStereoFrame(std::array<float,2> input,Mode mode,DSP&& dsp) noexcept {
  if(mode==Mode::Custom)return processCustom(input,dsp);
  for(auto& x:input)if(!std::isfinite(x))x=0.f;
  if(mode==Mode::DualMono)return input;
  auto output=input;std::array<double,2> sum{};std::size_t active=0;
  for(std::size_t row=0;row<SignalGrid::rows;++row){
   if(!enabled_[row])continue;
   ++active;auto frame=mode==Mode::Series?output:input;
   const auto& plan=lanes_[row].plan();
   for(std::size_t i=0;i<plan.count;++i){
    frame=dsp(row,static_cast<std::size_t>(plan.columns[i]),plan.blocks[i],frame);
    for(auto& x:frame)if(!std::isfinite(x))x=0.f;
   }
   if(mode==Mode::Series)output=frame;
   else for(std::size_t c=0;c<2;++c)sum[c]+=frame[c];
  }
  if(mode==Mode::Parallel&&active)for(std::size_t c=0;c<2;++c)output[c]=static_cast<float>(sum[c]/active);
  for(auto& x:output)if(!std::isfinite(x))x=0.f;
  return output;
 }
 template<class DSP>
 void processBuffer(float* data,std::size_t count,DSP&& dsp) const noexcept {
  if (!data) return;
  for (std::size_t i=0;i<count;++i) data[i]=processSample(data[i],dsp);
 }
 bool laneEnabled(std::size_t row) const noexcept { return row<SignalGrid::rows && enabled_[row]; }
private:
 struct TapTransition {
  int target=-1;
  unsigned elapsed=0;
  std::array<float,9> startWeights{};
  std::array<float,2> read(const std::array<std::array<float,2>,9>& taps,int requested,unsigned length) noexcept {
   if(target<0){target=requested;elapsed=length;}
   if(target!=requested){
    // Carry forward the current mix of live taps. A rapid edit starts from
    // those weights rather than jumping or waiting for an obsolete target.
    if(elapsed==length){
     startWeights.fill(0.f);
     startWeights[target]=1.f;
    }else{
     const float progress=static_cast<float>(elapsed)/length;
     for(auto& weight:startWeights)weight*=1.f-progress;
     startWeights[target]+=progress;
    }
    target=requested;
    elapsed=0;
   }
   if(elapsed==length||++elapsed==length)return taps[target];
   const float progress=static_cast<float>(elapsed)/length;
   std::array<float,2> start{};
   for(std::size_t tap=0;tap<startWeights.size();++tap)
    if(startWeights[tap]!=0.f)
     for(unsigned ch=0;ch<2;++ch)start[ch]+=startWeights[tap]*taps[tap][ch];
   for(unsigned ch=0;ch<2;++ch)start[ch]=start[ch]*(1.f-progress)+taps[target][ch]*progress;
   return start;
  }
 };
 // Advance a switch by one frame, including when it reverses mid-fade.
 struct SwitchRamp {
  bool initialized=false;
  unsigned wetFrames=0;
  unsigned step(bool included, unsigned duration) noexcept {
   const unsigned target = included ? duration : 0;
   if (!initialized) {
    initialized = true;
    wetFrames = target;
   } else if (wetFrames < target) ++wetFrames;
   else if (wetFrames > target) --wetFrames;
   return wetFrames;
  }
 };
 struct SourceState {
  SwitchRamp ramp{};
  int tap=0;
 };
 double sourceWeight(SourceState& state,bool connected) const noexcept {
  return smoothSources_ ? static_cast<double>(state.ramp.step(connected,tapFrames_))/tapFrames_
                        : (connected ? 1. : 0.);
 }
 bool smoothRowSwitches_=false;
 std::array<SwitchRamp,SignalGrid::rows> rowSwitchStates_{};
 bool smoothSources_=false;
 std::array<std::array<SourceState,4>,4> sourceStates_{};
 bool smoothEntries_=false;
 std::array<std::array<SwitchRamp,8>,4> entryStates_{};
 bool smoothOutputs_=false;
 std::array<SwitchRamp,4> outputStates_{};
 bool smoothTaps_=false;
 unsigned tapFrames_=240;
 std::array<std::array<TapTransition,4>,4> tapStates_{};
 RowRouting custom_{};
 std::array<std::array<float,2>,4> targets_{{{1,1},{1,1},{1,1},{1,1}}},gains_=targets_;
 double mixerCoefficient_=0;
 std::array<GridExecutor, SignalGrid::rows> lanes_{};
 std::array<bool, SignalGrid::rows> enabled_{};
};
}
