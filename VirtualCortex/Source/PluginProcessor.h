#pragma once
#ifndef VC_HAS_NAM
#define VC_HAS_NAM 0
#endif
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <cstdint>
#include "DSP/GridPlan.h"
#include "DSP/ResonatorVoicing.h"
#include <vector>
#include <mutex>
#include <optional>
#include "DSP/CoreDSP.h"
#include "DSP/PortableAudioEngine.h"
#include "DSP/StereoDelay.h"
#include "DSP/MultiHeadEcho.h"
#include "DSP/CreativeEffects.h"
#include "DSP/TrackingEffects.h"
#include "DSP/SequenceTempo.h"
#include "DSP/StereoReverb.h"
#include "DSP/PendingIRQueue.h"
#include "DSP/PendingNeuralQueue.h"
class VirtualCortexProcessor final : public juce::AudioProcessor {
public:
 VirtualCortexProcessor();
 void prepareToPlay(double,int) override;
 void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override;
 bool hasEditor() const override {return true;}
 const juce::String getName() const override {return "Virtual Cortex";}
 bool acceptsMidi() const override {return true;}
 bool producesMidi() const override {return true;}
 bool isMidiEffect() const override {return false;}
 double getTailLengthSeconds() const override;
 int getNumPrograms() override {return 1;}
 int getCurrentProgram() override {return 0;}
 void setCurrentProgram(int) override {}
 const juce::String getProgramName(int) override {return {};}
 void changeProgramName(int,const juce::String&) override {}
 void getStateInformation(juce::MemoryBlock&) override;
 void setStateInformation(const void*,int) override;
 // Same restore path as host state, with an explicit acceptance result for file loading.
 bool restoreStateInformation(const void*,int);
 bool loadShredLeadPreset();
 // UI-only recall identity; not serialized and never changed by parameter automation.
 std::uint64_t stateRecallRevision() const noexcept {return stateRecallCounter.load(std::memory_order_acquire);}
 juce::AudioProcessorValueTreeState parameters;
 vc::AdvancedValues getAdvancedValues(int row,int col) const noexcept;
 void applyResonatorShape(int row,int col,int shape);
 bool setAdvancedValue(int row,int col,int index,float value) noexcept;
 void gridLoopCommand(int row,int col,unsigned command) noexcept;
 unsigned gridLoopStatus(int row,int col)const noexcept;
 bool swapGridSlots(int ar,int ac,int br,int bc);
 vc::SignalGrid getEditableGrid() const noexcept;
 bool setGridBlock(std::size_t row,std::size_t col,vc::BlockSlot slot) noexcept;
 // A new parallel path uses an empty, disabled row and puts the device in slot A.
 unsigned availableParallelRows(int source,int column,int mode) const;
 bool addParallelEffect(int source,int column,int destination,vc::BlockType type,
                        int expectedMode,unsigned expectedRouting,std::uint64_t expectedRecall,
                        std::optional<vc::BlockSlot> expectedSource=std::nullopt);
 bool setGridLaneEnabled(std::size_t row,bool enabled) noexcept;
 bool isGridLaneEnabled(std::size_t row) const noexcept;
 bool setGridSlotParameters(std::size_t row,std::size_t col,const vc::SlotParameters& params) noexcept;
 vc::SlotParameters getGridSlotParameters(std::size_t row,std::size_t col) const noexcept;
 bool loadCabinetIR(const juce::File& wavFile);
 // Loads and stages a WAV IR for the selected grid slot; audio thread commits it.
 bool loadGridCabinetIR(const juce::File& wavFile, std::size_t row, std::size_t col);
 bool loadGridNeuralModel(const juce::File& modelFile,std::size_t row,std::size_t col,bool restoring=false);
 bool clearGridNeuralModel(std::size_t row,std::size_t col);
 bool isGridNAM(std::size_t row,std::size_t col)const;
 juce::String getLastModelError()const;
 juce::String getGridNeuralModelName(std::size_t row,std::size_t col) const;
 juce::String getGridCabinetIRName(std::size_t row, std::size_t col) const;
 juce::String getCabinetIRName() const;
 void loopCommand(unsigned command)noexcept{loopCommands.fetch_or(command);}
 void setRoutingMode(int mode) noexcept {routingMode.store(juce::jlimit(0,3,mode));}
 vc::RowRouting getRowRouting()const {std::lock_guard<std::mutex> lock(rowRoutingMutex);return rowRouting;}
 bool setRowRouting(const vc::RowRouting& route){if(!vc::RowRouting::valid(route))return false;std::lock_guard<std::mutex> lock(rowRoutingMutex);rowRouting=route;rowRoutingVersion.fetch_add(1,std::memory_order_release);return true;}
 unsigned routingRevision() const noexcept {return rowRoutingVersion.load(std::memory_order_acquire);}
 // Control-thread edit, guarded against a stale popup and concurrent state recall.
 bool disconnectRowSource(int source,int destination,unsigned expectedRouting,std::uint64_t expectedRecall){
  if(source<0||destination<=source||destination>=4)return false;
  std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
  std::lock_guard<std::mutex> lock(rowRoutingMutex);
  if(routingMode.load()!=3||rowRoutingVersion.load()!=expectedRouting||stateRecallRevision()!=expectedRecall)return false;
  const unsigned bit=2u<<source;
  auto& row=rowRouting.rows[(std::size_t)destination];
  if(!(row.sources&bit))return false;
  row.sources&=~bit;rowRoutingVersion.fetch_add(1,std::memory_order_release);return true;
 }
 // Change only one existing connection's source tap; destination entry is untouched.
 bool setRowSourceTap(int source,int destination,int tap,unsigned expectedRouting,std::uint64_t expectedRecall){
  if(source<0||destination<=source||destination>=4||tap<0||tap>8)return false;
  std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
  std::lock_guard<std::mutex> lock(rowRoutingMutex);
  if(routingMode.load()!=3||rowRoutingVersion.load()!=expectedRouting||stateRecallRevision()!=expectedRecall)return false;
  auto& row=rowRouting.rows[(std::size_t)destination];
  if(!(row.sources&(2u<<source)))return false;
  if(row.sourceTaps[(std::size_t)source]!=tap){
   row.sourceTaps[(std::size_t)source]=tap;
   rowRoutingVersion.fetch_add(1,std::memory_order_release);
  }
  return true;
 }
 // Entry is shared by every source feeding the destination row.
 bool setRowDestinationEntry(int source,int destination,int entry,unsigned expectedRouting,std::uint64_t expectedRecall){
  if(source<0||destination<=source||destination>=4||entry<0||entry>7)return false;
  std::lock_guard<std::recursive_mutex> move(gridMoveMutex);
  std::lock_guard<std::mutex> lock(rowRoutingMutex);
  if(routingMode.load()!=3||rowRoutingVersion.load()!=expectedRouting||stateRecallRevision()!=expectedRecall)return false;
  auto& row=rowRouting.rows[(std::size_t)destination];
  if(!(row.sources&(2u<<source)))return false;
  if(row.entryColumn!=entry){
   row.entryColumn=entry;
   rowRoutingVersion.fetch_add(1,std::memory_order_release);
  }
  return true;
 }
 int getRoutingMode() const noexcept {return routingMode.load();}
 unsigned loopStatus()const noexcept{return loopState.load();}
 // Message/control-thread operations; never call from processBlock.
 bool storeScene(int index);
 bool recallScene(int index);
 bool hasScene(int index) const;
 int selectedScene() const noexcept {return activeScene.load();}
private:
 unsigned availableParallelRowsLocked(int source,int column,int mode) const;
 std::atomic<std::uint64_t> stateRecallCounter{0};
 struct AdvancedControls {
  std::atomic<int> type{0};std::array<std::atomic<float>,vc::advancedCapacity> values{};
  std::atomic<unsigned> commands{0},status{0};
  vc::AdvancedValues load()const noexcept {vc::AdvancedValues v{};for(int i=0;i<vc::advancedCapacity;++i)v[i]=values[i].load();return v;}
  void store(const vc::AdvancedValues& v)noexcept{for(int i=0;i<vc::advancedCapacity;++i)values[i].store(v[i]);}
 };
 std::array<std::array<AdvancedControls,8>,4> advancedControls{};
 std::array<int,32> gridNotes{};
 std::array<std::array<unsigned,128>,15> gridNoteOwners{};
 void emitGridNote(juce::MidiBuffer&,int slot,int note,float velocity,int sample);
 void saveAdvanced(juce::ValueTree&,int row,int col,const juce::String& prefix)const;
 void loadAdvanced(const juce::ValueTree&,int row,int col,const juce::String& prefix);
 std::array<std::array<std::atomic<int>,8>,4> namStatus{};
 juce::String lastModelError;
 void updateNamStatus()noexcept;
 mutable std::recursive_mutex gridMoveMutex;
 vc::RowRouting rowRouting;
 mutable std::mutex rowRoutingMutex;
 std::atomic<unsigned> rowRoutingVersion{1};unsigned appliedRowRoutingVersion=0;
 std::atomic<int> routingMode{0};
 mutable std::mutex sceneMutex;
 std::array<juce::ValueTree,8> scenes{};
 std::atomic<int> activeScene{-1};
 void processTracking(juce::AudioBuffer<float>&,juce::MidiBuffer&,bool bypass);
 std::array<std::atomic<float>*,6> sequenceTempo{};
 float sequencerStep(float manual,std::size_t offset) const;
 vc::TrackingSynth trackingSynth;vc::SequenceCrusher sequenceCrusher;
 std::array<std::atomic<float>*,25> trackingParameters{};
 std::array<std::atomic<float>*,4> trackingFlags{};
 vc::ResonatorKeys resonatorKeys;
 juce::MidiBuffer incomingMidi;
 int emittedNote=-1;bool midiPanic=true;
 vc::IntervalEcho intervalEcho;vc::LayerLoom layerLoom;
 std::array<std::atomic<float>*,10> creativeParameters{};std::array<std::atomic<float>*,3> creativeFlags{};
 std::atomic<unsigned> loopCommands{0},loopState{0};
 static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
 void processStereoDelay(juce::AudioBuffer<float>&);
 std::array<std::atomic<float>*,19> stereoParameters{};
 std::array<std::atomic<float>*,4> stereoFlags{};
 vc::StereoDelay stereoDelay;
 vc::MultiHeadEcho multiHead;
 std::array<std::atomic<float>*,17> mhParameters{};
 std::atomic<float>* mhEnabled=nullptr;float mhMix=0;std::size_t mhDrain=0;
 vc::StereoReverb stereoReverb;
 std::array<std::atomic<float>*,18> reverbParameters{};
 std::atomic<float>* reverbEnabled=nullptr;
 std::atomic<float>* reverbPreGlide=nullptr;
 std::atomic<float>* reverbDetailRead=nullptr;
 std::atomic<double> stereoTempo{120.0};
 // Stable APVTS parameter objects: avoid string/table lookups on the audio thread.
 struct CachedParameters {
  std::atomic<float>* gate=nullptr;
  std::atomic<float>* drive=nullptr;
  std::atomic<float>* ampBias=nullptr;
  std::atomic<float>* inputHP=nullptr;
  std::atomic<float>* tone=nullptr;
  std::atomic<float>* level=nullptr;
  std::atomic<float>* cab=nullptr;
  std::atomic<float>* cabCut=nullptr;
  std::atomic<float>* delayTime=nullptr;
  std::atomic<float>* delayFeedback=nullptr;
  std::atomic<float>* delayMix=nullptr;
  std::atomic<float>* reverbMix=nullptr;
  std::atomic<float>* tremRate=nullptr;
  std::atomic<float>* tremDepth=nullptr;
  std::atomic<float>* outputTrim=nullptr;
  std::atomic<float>* eqLow=nullptr;
  std::atomic<float>* eqMid=nullptr;
  std::atomic<float>* eqHigh=nullptr;
  std::atomic<float>* gateOn=nullptr;
  std::atomic<float>* ampOn=nullptr;
  std::atomic<float>* cabOn=nullptr;
  std::atomic<float>* delayOn=nullptr;
  std::atomic<float>* reverbOn=nullptr;
  std::atomic<float>* tremOn=nullptr;
  std::atomic<float>* eqOn=nullptr;
  std::atomic<float>* bypass=nullptr;
  std::atomic<float>* irOn=nullptr;
  std::atomic<float>* gridMode=nullptr;
 } cached;
 struct ChannelState {
  float gateEnvelope=0, cabLP=0, cabHP=0, toneLP=0, tremPhase=0;
  vc::HighPassOnePole inputFilter;
  vc::SmoothedGain outputSmoother;
  float delayLP=0, reverbA=0, reverbB=0;
  float lastInputCutoff=-1.f, lastEqLow=0.f, lastEqMid=0.f, lastEqHigh=0.f;
  juce::dsp::IIR::Filter<float> lowEQ,midEQ,highEQ;
  std::vector<float> delay, combA, combB;
  size_t delayIndex=0, indexA=0, indexB=0;
 };
 std::array<std::atomic<std::uint64_t>,4> gridRows{};
 std::atomic<std::uint8_t> gridLanes{3};
 std::array<std::uint64_t,4> appliedGridRows{};
 std::uint8_t appliedGridLanes=255;
 void updateGridRouting() noexcept;
 // Atomics are written on the UI thread and read only at audio block boundaries.
 // Per-field updates are eventually consistent, never a data race.
 struct AtomicSlotParameters {
  std::atomic<float> drive{0.5f}, mix{0.2f}, time{0.5f}, feedback{0.35f}, rate{0.5f}, depth{0.5f};
  std::atomic<bool> repeatFx{false},detailedModulation{false},adjustableGate{false};
  vc::SlotParameters load() const noexcept { return {drive.load(),mix.load(),time.load(),feedback.load(),rate.load(),depth.load(),repeatFx.load(),detailedModulation.load(),adjustableGate.load()}; }
  void store(const vc::SlotParameters& p) noexcept {drive.store(p.drive);mix.store(p.mix);time.store(p.time);feedback.store(p.feedback);rate.store(p.rate);depth.store(p.depth);repeatFx.store(p.repeatFx);detailedModulation.store(p.detailedModulation);adjustableGate.store(p.adjustableGate);}
 };
 std::array<std::array<AtomicSlotParameters,8>,4> slotControls{};
 vc::PendingIRQueue<vc::PortableAudioEngine::maxIrTaps> pendingGridIRs;
 vc::PendingNeuralQueue pendingNeuralModels;
 std::array<std::array<juce::String,8>,4> gridNeuralPaths{};
 std::array<std::array<juce::String,8>,4> gridIRPaths{};
 void commitPendingGridIR() noexcept;
 void commitPendingNeuralModels() noexcept;
 vc::PortableAudioEngine gridAudio;
 bool gridAudioReady = false;
 std::vector<ChannelState> channels;
 double fs=48000;
 std::atomic<double> assetSampleRate{48000.0};
 mutable std::mutex assetMutex;
 std::atomic<bool> cabinetIRLoaded{false};
 juce::dsp::Convolution cabinetConvolution;
 juce::String cabinetIRName = "No IR loaded";
 juce::String cabinetIRPath;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VirtualCortexProcessor)
};
