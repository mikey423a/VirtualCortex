#pragma once
#include "ParallelGrid.h"
#include "AdvancedGridEffect.h"
#include "LiveAmp.h"
#include "StereoDelay.h"
#include "StereoReverb.h"
#include "OriginalEffects.h"
#include "ModulationEffects.h"
#include "UtilitySpatialEffects.h"
#include "RepeatFeedback.h"
#include "NeuralAmp.h"
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>
#include <memory>
#include <algorithm>

namespace vc {
// Independently stateful portable audio renderer for the four-row grid.
// Configure and prepare OFF the audio thread. process() allocates nothing.
// This is an original, basic DSP engine; it does not implement NAM or QC models.
// Per-position controls are normalized to [0,1]. Configure from the control
// thread; never mutate them concurrently with process().
struct SlotParameters {
 float drive=0.5f, mix=0.2f, time=0.5f, feedback=0.35f, rate=0.5f, depth=0.5f;
 bool repeatFx=false;
 bool detailedModulation=false;
 bool adjustableGate=false;
 // The grid editor exposes these four stored slot values in physical units.
 static constexpr float gateThresholdDb(float v) noexcept {return -80.f+75.f*v;}
 static constexpr float gateAttackMs(float v) noexcept {return .2f+49.8f*v*v;}
 static constexpr float gateHoldMs(float v) noexcept {return 500.f*v*v;}
 static constexpr float gateReleaseMs(float v) noexcept {return 2.f+998.f*v*v;}
 static bool valid(const SlotParameters& p) noexcept {
  const float values[]={p.drive,p.mix,p.time,p.feedback,p.rate,p.depth};
  for (float v:values) if (!std::isfinite(v) || v<0.f || v>1.f) return false;
  return true;
 }
};
class PortableAudioEngine {
public:
 PortableAudioEngine() : irs_(std::make_unique<IRStorage>()), state_(std::make_unique<StateStorage>()), neural_(std::make_unique<NeuralStorage>()) {}
 // Caller excludes process() while moving complete slot state.
 bool swapSlots(std::size_t ar,std::size_t ac,std::size_t br,std::size_t bc) noexcept {
  if(!SignalGrid::valid(ar,ac)||!SignalGrid::valid(br,bc))return false;
  if(ar==br&&ac==bc)return true;
  std::swap((*irs_)[ar][ac],(*irs_)[br][bc]);
  std::swap((*state_)[ar][ac],(*state_)[br][bc]);
  std::swap((*neural_)[ar][ac],(*neural_)[br][bc]);
  std::swap(liveAmps_[ar][ac],liveAmps_[br][bc]);
  std::swap(advancedSlots_[ar][ac],advancedSlots_[br][bc]);
  std::swap(reverbSlots_[ar][ac],reverbSlots_[br][bc]);
  std::swap(stereoSlots_[ar][ac],stereoSlots_[br][bc]);
  std::swap(parameters_[ar][ac],parameters_[br][bc]);return true;
 }
 // Control thread only, with audio excluded by the processor's move guard.
 void prepareStereoSlot(std::size_t row,std::size_t col){
  if(!stereoSlots_[row][col]){auto effect=std::make_unique<StereoDelay>();effect->prepare(rate_);stereoSlots_[row][col]=std::move(effect);}
 }
 void prepareReverbSlot(std::size_t row,std::size_t col){
  if(!reverbSlots_[row][col]){auto effect=std::make_unique<StereoReverb>();effect->prepare(rate_);reverbSlots_[row][col]=std::move(effect);}
 }
 void prepareAdvancedSlot(std::size_t row,std::size_t col,int type){
  if(!SignalGrid::valid(row,col))return;
  auto& slot=advancedSlots_[row][col];if(slot&&slot->kind()==type)return;
  std::unique_ptr<AdvancedGridEffect> next;
  if(isAdvanced(type)){next=std::make_unique<AdvancedGridEffect>(type);next->prepare(rate_);next->configure(advancedDefaults(type));}
  slot=std::move(next);
 }
 void configureResonatorMidi(std::size_t row,std::size_t col,const AdvancedValues& values) noexcept {
  if(!SignalGrid::valid(row,col))return;
  if(auto* effect=advancedSlots_[row][col].get())
   if(effect->kind()==int(BlockType::ChordalResonator))effect->configure(values);
 }
 void configureAdvancedSlot(std::size_t row,std::size_t col,const AdvancedValues& v,float tempo,unsigned commands=0)noexcept{
  if(!SignalGrid::valid(row,col))return;
  if(auto* effect=advancedSlots_[row][col].get())if(validAdvanced(effect->kind(),v)){effect->configure(v,tempo);effect->command(commands);}
 }
 unsigned advancedStatus(std::size_t row,std::size_t col)const noexcept {const auto* e=advancedSlots_[row][col].get();return e?e->status():0;}
 using MidiSink=void(*)(void*,std::size_t,std::size_t,int,float,std::size_t);
 // Control thread only, with audio excluded. Old model is destroyed here.
 void setLiveAmp(std::size_t row,std::size_t col,std::unique_ptr<LiveAmp> model){if(SignalGrid::valid(row,col))liveAmps_[row][col]=std::move(model);}
 LiveAmpStatus liveAmpStatus(std::size_t row,std::size_t col)const noexcept {if(!SignalGrid::valid(row,col))return LiveAmpStatus::None;const auto* p=liveAmps_[row][col].get();return p?p->status():LiveAmpStatus::None;}
 static constexpr std::size_t maxIrTaps = 4096;
 // May be called at a block boundary by the audio callback. Coefficients are
 // copied into fixed-size storage; both old and new FIRs run for 128 samples.
 // Never call concurrently with process(); use the pending update queue.
 // Finish an active fade before starting the latest queued target; no allocation.
 static constexpr std::size_t irFadeSamples = 128;
 static constexpr std::size_t neuralFadeSamples = 128;
 bool setCabinetIR(std::size_t row,std::size_t col,const float* taps,std::size_t count) noexcept {
  if (!SignalGrid::valid(row,col) || count>maxIrTaps || (count && !taps)) return false;
  for(std::size_t i=0;i<count;++i) if(!std::isfinite(taps[i])) return false;
  auto& ir=(*irs_)[row][col];
  // Returning to the active target cancels any queued replacement.
  if (ir.current.count == count &&
      (count == 0 || std::equal(taps, taps + count, ir.current.taps.begin()))) {
   ir.hasPending=false;return true;
  }
  if(ir.transition){
   ir.pending.count=count;
   for(std::size_t i=0;i<count;++i)ir.pending.taps[i]=taps[i];
   ir.hasPending=true;return true;
  }
  ir.previous=ir.current;
  ir.current.count=count;
  for(std::size_t i=0;i<count;++i) ir.current.taps[i]=taps[i];
  ir.fade=0;
  // Fade both when adding the first IR and when replacing/removing one.
  ir.transition=(ir.previous.count!=0 || ir.current.count!=0);
  return true;
 }
 std::size_t cabinetIRLength(std::size_t row,std::size_t col) const noexcept {
  if(!SignalGrid::valid(row,col))return 0;
  const auto& ir=(*irs_)[row][col];return ir.hasPending?ir.pending.count:ir.current.count;
 }

public:
 // Call only while processing is stopped. A loaded model replaces the basic
 // tanh amplifier for the specified Amp slot; nullptr restores the basic amp.
 bool setNeuralAmp(std::size_t row,std::size_t col,const NeuralAmpModel* model) noexcept {
  if(!SignalGrid::valid(row,col) || (model && !model->valid())) return false;
  auto& slot=(*neural_)[row][col];
  // Re-publishing the selected model (or an already selected clear) must not
  // erase temporal history or restart an in-flight transition. Compare values,
  // not addresses: queued/file-loaded models are separate copies.
  if ((!model && !slot.enabled) ||
      (model && slot.enabled && model->weights==slot.model.weights &&
       model->bias==slot.model.bias && model->outputWeights==slot.model.outputWeights &&
       model->outputBias==slot.model.outputBias)) return true;
  slot.previousModel=slot.model;
  slot.previousEnabled=slot.enabled;
  if(model) slot.model=*model;
  slot.enabled=(model!=nullptr);
  slot.transition=hasProcessed_;
  slot.fade=0;
  for(auto& channel:(*state_)[row][col]) {
   channel.previousNeuralHistory=channel.neuralHistory;
   channel.previousNeuralIndex=channel.neuralIndex;
   channel.neuralHistory.fill(0.f);channel.neuralIndex=0;
  }
  return true;
 }
 bool neuralAmpEnabled(std::size_t row,std::size_t col) const noexcept {
  return SignalGrid::valid(row,col) && (*neural_)[row][col].enabled;
 }
 bool configure(const SignalGrid& grid, const std::array<bool,4>& enabled) noexcept {
  return routing_.configure(grid,enabled);
 }
 bool setSlotParameters(std::size_t row,std::size_t col,const SlotParameters& p) noexcept {
  if (!SignalGrid::valid(row,col) || !SlotParameters::valid(p)) return false;
  const auto& previous=parameters_[row][col];
  if(p.adjustableGate && (!previous.adjustableGate || previous.drive!=p.drive || previous.mix!=p.mix ||
                         previous.time!=p.time || previous.feedback!=p.feedback))
   configureGate(row,col,p);
  parameters_[row][col]=p;
  if(liveAmps_[row][col])liveAmps_[row][col]->setGains(-24+48*p.drive,-24+48*p.mix);
  if(reverbSlots_[row][col]){StereoReverbParameters d;d.enabled=true;d.decay=.2f+19.8f*p.time;d.mix=p.mix;d.size=.5f+1.5f*p.drive;d.preDelay=500*p.rate;d.diffusion=p.depth;d.width=1.5f*p.feedback;d.preGlide=false;reverbSlots_[row][col]->configure(d);}
  if(stereoSlots_[row][col]){StereoDelayParameters d;d.enabled=true;d.timeL=1+3999*p.time;d.timeR=1+3999*p.rate;d.feedback=.95f*p.feedback;d.mix=p.mix;d.cross=p.depth;d.diffusion=p.drive;d.filterMix=0;stereoSlots_[row][col]->configure(d);}
  return true;
 }
 const SlotParameters* getSlotParameters(std::size_t row,std::size_t col) const noexcept {
  return SignalGrid::valid(row,col) ? &parameters_[row][col] : nullptr;
 }
 void enableRoutingModeSmoothing(bool active) noexcept {
  const bool enabled = active && smoothRoutingModesRequested_;
  if (enabled != smoothRoutingModes_) modeTransition_ = {};
  smoothRoutingModes_ = enabled;
 }
 void enableRowEntryBlending(bool active) noexcept {
  routing_.setSmoothRowEntries(active && smoothRowEntriesRequested_);
 }
 void enableRowOutputBlending(bool active) noexcept {
  routing_.setSmoothRowOutputs(active && smoothRowOutputsRequested_);
 }
 void enableRowSwitchBlending(bool active) noexcept {
  routing_.setSmoothRowSwitches(active && smoothRowSwitchesRequested_);
 }
 void enableSourceConnectionBlending(bool active) noexcept {
  routing_.setSmoothSources(active && smoothSourcesRequested_);
 }
 void enableSourceTapBlending(bool active) noexcept {routing_.setSmoothSourceTaps(active && smoothSourceTapsRequested_);}
 bool setRowRouting(const RowRouting& c)noexcept{if (!routing_.setRowRouting(c)) return false;
  smoothSourceTapsRequested_=c.smoothSourceTaps;
  smoothRowEntriesRequested_=c.smoothRowEntries;
  smoothRoutingModesRequested_=c.smoothRoutingModes;
  smoothRowOutputsRequested_=c.smoothRowOutputs;
  smoothSourcesRequested_=c.smoothSources;
  smoothRowSwitchesRequested_=c.smoothRowSwitches;
  return true;}
 void prepare(double sampleRate, std::size_t maxDelaySamples = 0) {
  modeTransition_ = {};
  hasProcessed_=false;
  routing_.prepareMixer(sampleRate);
  modeFadeFrames_ = static_cast<unsigned>(std::lround((std::isfinite(sampleRate) ? std::clamp(sampleRate,8000.,192000.) : 48000.)*.005));
  // A device restart or sample-rate change must not resume an unfinished
  // transition from the previous stream. Retain the selected model/IR but
  // discard obsolete crossfade state and previous FIR coefficients.
  for (auto& lane:*irs_) for (auto& ir:lane) {
   if(ir.hasPending)ir.current=ir.pending;
   ir.hasPending=false;
   ir.transition=false;
   ir.fade=0;
   ir.previous.count=0;
  }
  for (auto& lane:*neural_) for (auto& slot:lane) {
   slot.transition=false;
   slot.fade=0;
   slot.previousEnabled=false;
  }
  rate_ = std::isfinite(sampleRate) ? std::clamp(sampleRate,8000.0,192000.0) : 48000.0;
  for(auto& row:liveAmps_)for(auto& model:row)if(model)model->prepare(sampleRate);
  for(auto& row:advancedSlots_)for(auto& effect:row)if(effect)effect->prepare(rate_);
  for(auto& row:reverbSlots_)for(auto& effect:row)if(effect)effect->prepare(rate_);
  for(auto& row:stereoSlots_)for(auto& effect:row)if(effect)effect->prepare(rate_);
  const auto n = maxDelaySamples ? maxDelaySamples : static_cast<std::size_t>(rate_ * 0.6);
  for (auto& lane: *state_) for (auto& slot: lane) for (auto& ch: slot) {
   ch = Channel{};
   ch.delay.assign(std::max<std::size_t>(n,2),0.f);
   ch.room.prepare((float)rate_);
  }
  for(std::size_t r=0;r<4;++r)for(std::size_t c=0;c<8;++c)
   if(parameters_[r][c].adjustableGate)configureGate(r,c,parameters_[r][c]);
 }
 // Interleaved audio. Channels 1 or 2, prepared before calling process.
 bool process(float* samples, std::size_t frames, std::size_t channels, ParallelGrid::Mode mode=ParallelGrid::Mode::Parallel, MidiSink midi=nullptr,void* midiContext=nullptr) noexcept {
  if (!samples || (channels != 1 && channels != 2) || !ready()) return false;
  for (std::size_t i=0;i<frames;++i) {
   const std::array<float,2> input{samples[i*channels],channels==2?samples[i*channels+1]:0.f};
   auto advanced=[&](std::size_t row,std::size_t col,float l,float r,bool stereo){
    auto& effect=*advancedSlots_[row][col];
    const auto frame=effect.process(l,r,stereo);
    // A disabled row can still be fading in Custom mode. Its MIDI is off immediately.
    if(midi&&effect.kind()==35&&routing_.laneEnabled(row))
     midi(midiContext,row,col,effect.midiNote(),effect.midiVelocity(),i);
    return frame;
   };
   auto mono=[&](std::size_t c,std::size_t row,std::size_t col,BlockType block,float x) noexcept {
    if(block==BlockType::Amp&&liveAmps_[row][col])return liveAmps_[row][col]->process(c,x);
    if(isAdvanced((int)block)&&advancedSlots_[row][col]){auto frame=advanced(row,col,x,x,false);return (frame[0]+frame[1])*.5f;}
    if(block==BlockType::GridStereoReverb&&reverbSlots_[row][col]){auto frame=reverbSlots_[row][col]->process(x,x);return (frame[0]+frame[1])*.5f;}
    if(block==BlockType::GridStereoDelay&&stereoSlots_[row][col]){auto frame=stereoSlots_[row][col]->process(x,x);return (frame[0]+frame[1])*.5f;}
    return apply((*state_)[row][col][c],parameters_[row][col],(*irs_)[row][col],(*neural_)[row][col],block,x);
   };
   const auto result=mode==ParallelGrid::Mode::DualMono?routing_.processFrame(input,mode,mono):
    routing_.processStereoFrame(input,mode,[&](std::size_t row,std::size_t col,BlockType block,std::array<float,2> frame) noexcept {
     if(isAdvanced((int)block)&&advancedSlots_[row][col]){
      if(channels==1&&block>=BlockType::StereoWidth){
       frame[0]=mono(0,row,col,block,frame[0]);
       return frame;
      }
      return advanced(row,col,frame[0],frame[1],true);
     }
     if(block==BlockType::GridStereoReverb&&reverbSlots_[row][col])return reverbSlots_[row][col]->process(frame[0],frame[1]);
     if(block==BlockType::GridStereoDelay&&stereoSlots_[row][col])return stereoSlots_[row][col]->process(frame[0],frame[1]);
     for(std::size_t c=0;c<channels;++c)frame[c]=mono(c,row,col,block,frame[c]);return frame;
    });
   auto output = result;
   for (auto& sample : output)
    sample = std::isfinite(sample) ? std::clamp(sample,-1.f,1.f) : 0.f;
   if (smoothRoutingModes_)
    output = modeTransition_.process(mode, output, modeFadeFrames_);
   for(std::size_t c=0;c<channels;++c) samples[i*channels+c]=output[c];
   for (auto& lane:*neural_) for (auto& slot:lane) if(slot.transition) {
    if(++slot.fade>=neuralFadeSamples) slot.transition=false;
   }
   for (auto& lane:*irs_) for (auto& ir:lane) if (ir.transition) {
    if (++ir.fade >= irFadeSamples) {
     ir.transition=false;ir.previous.count=0;
     if(ir.hasPending){
      ir.previous=ir.current;ir.current=ir.pending;ir.hasPending=false;ir.fade=0;
      ir.transition=(ir.previous.count!=0||ir.current.count!=0);
     }
    }
   }
  }
  if(frames) hasProcessed_=true;
  return true;
 }
private:
 std::array<std::array<std::unique_ptr<LiveAmp>,8>,4> liveAmps_{};
 std::array<std::array<std::unique_ptr<AdvancedGridEffect>,8>,4> advancedSlots_{};
 std::array<std::array<std::unique_ptr<StereoReverb>,8>,4> reverbSlots_{};
 std::array<std::array<std::unique_ptr<StereoDelay>,8>,4> stereoSlots_{};
 struct FIR { std::array<float,maxIrTaps> taps{}; std::size_t count=0; };
 struct CabinetIR { FIR current{}, previous{}, pending{}; std::size_t fade=0; bool transition=false,hasPending=false; };
 struct Channel {
  float gateThreshold=0.f, gateRise=0.f, gateFall=0.f, gateGain=.05f;
  int gateHold=0, gateRemaining=0;
  RepeatFeedback repeatLoop;
  GainUtility utility;
  CutFilters cuts;
  ToneEQ toneEQ;
  RoomReverb room;
  SixStagePhaser phaser;
  EnvelopeWah wah;
  BitCrusher crusher;
  PeakCompressor compressor;
  ClippingDrive clippingDrive;
  std::array<float,maxIrTaps> irHistory{};
  std::array<float,NeuralAmpModel::inputs> neuralHistory{}, previousNeuralHistory{};
  std::size_t previousNeuralIndex=0;
  std::size_t neuralIndex=0;
  std::size_t irPosition=0;
  float gate=0.f, cab=0.f, eq=0.f, reverb=0.f, phase=0.f, ringRate=-1.f, ringStep=0.f;
  // A prepared or newly visited slot starts at its saved setting.
  int detailReadFrames=-1;
  float detailReadMix(bool enabled, int duration) noexcept {
   const int target=enabled?duration:0;
   if(detailReadFrames<0) detailReadFrames=target;
   else if(detailReadFrames<target) ++detailReadFrames;
   else if(detailReadFrames>target) --detailReadFrames;
   if(detailReadFrames==0) return 0.f;
   if(detailReadFrames==duration) return 1.f;
   return static_cast<float>(detailReadFrames)/static_cast<float>(duration);
  }
  std::vector<float> delay;
  std::size_t index=0;
 };
 struct NeuralSlot { NeuralAmpModel model{}, previousModel{}; bool enabled=false,previousEnabled=false,transition=false; std::size_t fade=0; };
 bool ready() const noexcept { return !(*state_)[0][0][0].delay.empty(); }
 void configureGate(std::size_t row,std::size_t col,const SlotParameters& p) noexcept {
  const float framesPerMs=static_cast<float>(rate_)*.001f;
  const float threshold=std::pow(10.f,SlotParameters::gateThresholdDb(p.drive)/20.f);
  const float rise=.95f/std::max(1.f,framesPerMs*SlotParameters::gateAttackMs(p.mix));
  const float fall=.95f/std::max(1.f,framesPerMs*SlotParameters::gateReleaseMs(p.feedback));
  const int hold=static_cast<int>(std::lround(framesPerMs*SlotParameters::gateHoldMs(p.time)));
  for(auto& channel:(*state_)[row][col]){
   channel.gateThreshold=threshold;
   channel.gateRise=rise;
   channel.gateFall=fall;
   channel.gateHold=hold;
   channel.gateRemaining=std::min(channel.gateRemaining,hold);
  }
 }
 float apply(Channel& s,const SlotParameters& p,const CabinetIR& ir,const NeuralSlot& neural,BlockType b,float x) noexcept {
  const float pi=3.14159265358979323846f;
  const float fs=static_cast<float>(rate_);
  switch(b) {
   case BlockType::Gate: {
    s.gate=0.995f*s.gate+0.005f*std::abs(x);
    const float legacyGain=s.gate<0.006f?.05f:1.f;
    if(!p.adjustableGate){
     s.gateGain=legacyGain;
     s.gateRemaining=0;
     return x*legacyGain;
    }
    const bool above=std::abs(x)>=s.gateThreshold;
    const bool open=above || s.gateRemaining>0;
    if(above)s.gateRemaining=s.gateHold;
    else if(s.gateRemaining>0)--s.gateRemaining;
    s.gateGain=open?std::min(1.f,s.gateGain+s.gateRise):std::max(.05f,s.gateGain-s.gateFall);
    return x*s.gateGain;
   }
   case BlockType::Amp: {
    // Only evaluate the fallback amp if it contributes to this sample.
    // Previously basic() was evaluated unconditionally, even when the neural
    // model completely replaced it. That incurred unnecessary tanh calls.
    const auto basic=[&]() noexcept {
     const float drive=1.f+15.f*p.drive;
     return std::tanh(drive*x)/std::tanh(drive);
    };
    float newer=0.f;
    if(neural.enabled) {
     s.neuralHistory[s.neuralIndex]=x;
     newer=neural.model.infer(s.neuralHistory,s.neuralIndex);
     s.neuralIndex=(s.neuralIndex+1)%NeuralAmpModel::inputs;
    } else {
     newer=basic();
    }
    if(!neural.transition) return newer;
    float older=0.f;
    if(neural.previousEnabled) {
     s.previousNeuralHistory[s.previousNeuralIndex]=x;
     older=neural.previousModel.infer(s.previousNeuralHistory,s.previousNeuralIndex);
     s.previousNeuralIndex=(s.previousNeuralIndex+1)%NeuralAmpModel::inputs;
    } else {
     older=basic();
    }
    const float t=static_cast<float>(neural.fade+1)/static_cast<float>(neuralFadeSamples);
    return older*(1.f-t)+newer*t;
   }
   case BlockType::Cabinet: {
    // Shared input history means both FIRs receive exactly the same samples.
    s.irHistory[s.irPosition]=x;
    const auto convolve=[&](const FIR& fir) noexcept {
     if (!fir.count) {
      // The fallback cab is a one-pole filter, whose state is advanced below.
      return s.cab;
     }
     float y=0.f;
     std::size_t read=s.irPosition;
     for(std::size_t i=0;i<fir.count;++i) {
      y+=fir.taps[i]*s.irHistory[read];
      read=read ? read-1 : maxIrTaps-1;
     }
     return std::isfinite(y) ? y : 0.f;
    };
    const float a=std::exp(-2.f*pi*4200.f/fs);
    s.cab=(1.f-a)*x+a*s.cab;
    const float newer=convolve(ir.current);
    const float older=ir.transition ? convolve(ir.previous) : newer;
    s.irPosition=(s.irPosition+1)%maxIrTaps;
    if (!ir.transition) return newer;
    const float t=static_cast<float>(ir.fade+1)/static_cast<float>(irFadeSamples);
    return older*(1.f-t)+newer*t;
   }
   case BlockType::EQ: {
    const float a=std::exp(-2.f*pi*700.f/fs);
    s.eq=(1.f-a)*x+a*s.eq;
    return 0.8f*x+0.2f*s.eq;
   }
   case BlockType::Delay: {
    if(p.repeatFx)return s.repeatLoop.process(x,s.delay,s.index,p.time,p.feedback,p.drive,p.depth,p.rate,p.mix,fs);
    const std::size_t n=s.delay.size();
    const std::size_t distance=std::min(n-1,std::max<std::size_t>(1,static_cast<std::size_t>(fs*(0.02f+0.48f*p.time))));
    const std::size_t read=(s.index+n-distance)%n;
    const float delayed=s.delay[read];
    s.delay[s.index]=std::clamp(x+delayed*(0.9f*p.feedback),-2.f,2.f);
    s.index=(s.index+1)%n;
    return (1.f-p.mix)*x+p.mix*delayed;
   }
   case BlockType::Reverb: {
    const float prior=s.reverb;
    s.reverb=0.86f*s.reverb+0.14f*x;
    return (1.f-p.mix)*x+p.mix*prior;
   }
   case BlockType::Tremolo: {
    const float depth=p.depth;
    const float gain=1.f-depth*0.5f+depth*0.5f*std::sin(s.phase);
    s.phase+=2.f*pi*(0.1f+9.9f*p.rate)/fs;
    if(s.phase>=2.f*pi)s.phase-=2.f*pi;
    return x*gain;
   }
   case BlockType::Compressor:return s.compressor.process(x,p.drive,p.feedback,p.rate,p.depth,p.time,p.mix,fs);
   case BlockType::Overdrive:case BlockType::Distortion:return s.clippingDrive.process(x,p.drive,p.rate,p.depth,p.mix,fs,b==BlockType::Distortion);
   case BlockType::Chorus:case BlockType::Flanger:return modulatedDelay(x,s.delay,s.index,s.phase,p.mix,p.time,p.feedback,p.rate,p.depth,fs,b==BlockType::Flanger,s.detailReadMix(p.detailedModulation,static_cast<int>(modeFadeFrames_)));
   case BlockType::Phaser:return s.phaser.process(x,p.mix,p.time,p.feedback,p.rate,p.depth,fs);
   case BlockType::Wah:return s.wah.process(x,p.drive,p.mix,p.time,p.feedback,p.rate,p.depth,fs);
   case BlockType::BitCrusher:return s.crusher.process(x,p.drive,p.mix,p.time,p.depth);
   case BlockType::Vibrato:return modulatedDelay(x,s.delay,s.index,s.phase,p.mix,p.time,0.f,p.rate,p.depth,fs,false,s.detailReadMix(p.detailedModulation,static_cast<int>(modeFadeFrames_)));
   case BlockType::RingModulator:{if(p.rate!=s.ringRate){s.ringRate=p.rate;s.ringStep=2.f*pi*(10.f*std::pow(200.f,p.rate))/fs;}const float wet=x*(1.f-p.depth+p.depth*std::sin(s.phase));s.phase+=s.ringStep;if(s.phase>=2.f*pi)s.phase-=2.f*pi;return (1.f-p.mix)*x+p.mix*wet;}
   case BlockType::Gain:return s.utility.process(x,p.drive,p.feedback,fs);
   case BlockType::LowHighCut:return s.cuts.process(x,p.drive,p.time,p.mix,fs);
   case BlockType::ToneEQ:return s.toneEQ.process(x,p.drive,p.time,p.feedback,p.rate,p.depth,p.mix,fs);
   case BlockType::RoomReverb:{
    const auto n=s.delay.size();const float distance=std::clamp(fs*.1f*p.rate,0.f,(float)(n-1));const auto whole=(std::size_t)distance;const float fraction=distance-(float)whole;
    const auto read=(s.index+n-whole)%n,older=(read+n-1)%n;
    const float delayed=whole==0?x*(1.f-fraction)+s.delay[older]*fraction:s.delay[read]*(1.f-fraction)+s.delay[older]*fraction;
    s.delay[s.index]=x;s.index=(s.index+1)%n;
    return (1.f-p.mix)*x+p.mix*s.room.process(delayed,p.time,p.feedback,p.depth);
   }
   default: return x;
  }
 }
 bool smoothSourceTapsRequested_=false;
 // At a mode edit, match the last emitted grid sample and ramp the
 // correction to zero. The new graph processes each effect only once.
 struct ModeTransition {
  bool valid=false;
  unsigned remaining=0;
  ParallelGrid::Mode previousMode=ParallelGrid::Mode::Parallel;
  std::array<float,2> previousOutput{}, correction{};
  std::array<float,2> process(ParallelGrid::Mode mode, std::array<float,2> output,
                              unsigned length) noexcept {
   if (mode == ParallelGrid::Mode::DualMono) {
    *this = {};
    return output;
   }
   if (valid && mode != previousMode) {
    for (unsigned ch=0; ch<2; ++ch) correction[ch] = previousOutput[ch]-output[ch];
    remaining = length;
    output = previousOutput;
    --remaining;
   } else if (remaining != 0) {
    const float weight = static_cast<float>(remaining--)/static_cast<float>(length);
    for (unsigned ch=0; ch<2; ++ch)
     output[ch] = std::clamp(output[ch]+weight*correction[ch],-1.f,1.f);
   }
   previousOutput = output;
   previousMode = mode;
   valid = true;
   return output;
  }
 };
 ModeTransition modeTransition_{};
 unsigned modeFadeFrames_=240;
 bool smoothRoutingModes_=false;
 bool smoothRoutingModesRequested_=false;
 bool smoothRowEntriesRequested_=false;
 bool smoothRowOutputsRequested_=false;
 bool smoothSourcesRequested_=false;
 bool smoothRowSwitchesRequested_=false;
 ParallelGrid routing_;
 bool hasProcessed_=false;
 double rate_=48000.0;
 std::array<std::array<SlotParameters,SignalGrid::columns>,SignalGrid::rows> parameters_{};
 using IRStorage = std::array<std::array<CabinetIR,SignalGrid::columns>,SignalGrid::rows>;
 std::unique_ptr<IRStorage> irs_;
 using NeuralStorage = std::array<std::array<NeuralSlot,SignalGrid::columns>,SignalGrid::rows>;
 std::unique_ptr<NeuralStorage> neural_;
 using StateStorage = std::array<std::array<std::array<Channel,2>,SignalGrid::columns>,SignalGrid::rows>;
 std::unique_ptr<StateStorage> state_;
};
}
