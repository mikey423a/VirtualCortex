#pragma once
#include "DSP/PortableAudioEngine.h"

namespace vc {
struct ShredLeadRig {
 static constexpr std::array<BlockType,5> blocks{
  BlockType::AmpTightHighGain, BlockType::Cabinet, BlockType::LowHighCut,
  BlockType::GridStereoDelay, BlockType::StereoPlateReverb
 };
 static constexpr std::array<bool,SignalGrid::rows> lanes{true,false,false,false};
 static constexpr auto mode=ParallelGrid::Mode::Series;

 SignalGrid grid;
 std::array<SlotParameters,SignalGrid::columns> slots{};
 std::array<AdvancedValues,blocks.size()> advanced{};

 ShredLeadRig() noexcept {
  for(std::size_t col=0;col<blocks.size();++col){
   grid.set(0,col,{blocks[col],true});
   advanced[col]=advancedDefaults(static_cast<int>(blocks[col]));
  }
  // Gain, bass, mid, treble, presence, sag, output, tight.
  advanced[0]={28.f,-2.f,3.f,-.5f,1.f,.18f,-7.f,.65f};

  slots[2].drive=(72.f-20.f)/980.f;
  slots[2].time=(6600.f-1000.f)/19000.f;
  slots[2].mix=1.f;

  auto& delay=advanced[3];
  delay[0]=310.f; // Left time, ms
  delay[1]=410.f; // Right time, ms
  delay[2]=.28f;  // Feedback
  delay[3]=.42f;  // Cross feedback
  delay[4]=170.f; // High pass, Hz
  delay[5]=5200.f; // Low pass, Hz
  delay[6]=.21f;  // Mix
  delay[9]=.52f;  // Ducking
  delay[10]=190.f; // Duck release, ms
  delay[11]=1.1f;  // Width

  // Decay, pre-delay, damping, diffusion, width, mix, pre-delay crossfade.
  advanced[4]={1.55f,16.f,5600.f,.7f,1.05f,.10f,0.f};
 }
};
}
