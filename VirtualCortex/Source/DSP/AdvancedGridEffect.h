#pragma once
#include "AdvancedGridParameters.h"
#include "StereoDelay.h"
#include "StereoReverb.h"
#include "MultiHeadEcho.h"
#include "CreativeEffects.h"
#include "TrackingEffects.h"
#include "SequenceTempo.h"
#include "BassParallelDrive.h"
#include "StereoWidth.h"
#include "StereoLinkedCompressor.h"
#include "HarmonicTremolo.h"
#include "SpringReverb.h"
#include "PlateReverb.h"
#include "RotarySpeaker.h"
#include "ReverseDelay.h"
#include "TapeEcho.h"
#include "PolyphonicPitchShift.h"
#include "OriginalAmpVoice.h"
#include "AutoSwell.h"
#include "OctaveFuzz.h"
#include "StereoADT.h"
#include "HighBandTamer.h"
#include "GlitchRepeat.h"
#include "FeedbackOvertone.h"
#include "SympatheticStrings.h"
#include "SpectralGlitch.h"
#include "ChordalResonator.h"
#include "PetalCascade.h"
#include "VowelCurrent.h"
#include "GlassArp.h"
#include <memory>
namespace vc {
// One independently owned effect per slot. Construction/prepare/destruction are
// control-thread operations with audio excluded. configure/process allocate nothing.
class AdvancedGridEffect {
public:
 explicit AdvancedGridEffect(int kind):type(kind){
  switch(type){case 30:delay=std::make_unique<StereoDelay>();break;case 31:reverb=std::make_unique<StereoReverb>();break;
   case 32:echo=std::make_unique<MultiHeadEcho>();break;case 33:pitch=std::make_unique<IntervalEcho>();break;
   case 34:loop=std::make_unique<LayerLoom>();break;case 35:synth=std::make_unique<TrackingSynth>();break;case 36:crusher=std::make_unique<SequenceCrusher>();break;
   case 37:bassDrive=std::make_unique<BassParallelDrive>();break;
   case 38:width=std::make_unique<StereoWidth>();break;
   case 39:linkedCompressor=std::make_unique<StereoLinkedCompressor>();break;
   case 40:harmonicTremolo=std::make_unique<HarmonicTremolo>();break;
   case 41:springReverb=std::make_unique<SpringReverb>();break;
   case 42:plateReverb=std::make_unique<PlateReverb>();break;
   case 43:plateReverb=std::make_unique<PlateReverb>(true);break;
   case 44:rotary=std::make_unique<RotarySpeaker>();break;
   case 45:reverseDelay=std::make_unique<ReverseDelay>();break;
   case 46:tapeEcho=std::make_unique<TapeEcho>();break;
   case 47:polyphonicPitch=std::make_unique<PolyphonicPitchShift>(true);break;
   case 48:amp=std::make_unique<OriginalAmpVoice>(OriginalAmpVoice::Voice::AmericanClean);break;
   case 49:amp=std::make_unique<OriginalAmpVoice>(OriginalAmpVoice::Voice::TightHighGain);break;
   case 50:autoSwell=std::make_unique<AutoSwell>();break;
   case 51:octaveFuzz=std::make_unique<OctaveFuzz>();break;
   case 52:stereoADT=std::make_unique<StereoADT>();break;
   case 53:highBandTamer=std::make_unique<HighBandTamer>();break;
   case 54:glitchRepeat=std::make_unique<GlitchRepeat>();break;
   case 55:feedbackOvertone=std::make_unique<FeedbackOvertone>();break;
   case 56:sympatheticStrings=std::make_unique<SympatheticStrings>();break;
   case 57:spectralGlitch=std::make_unique<SpectralGlitch>();break;
   case 59:petal=std::make_unique<PetalCascade>();break;
   case 60:vowel=std::make_unique<VowelCurrent>();break;
   case 61:glass=std::make_unique<GlassArp>();break;
   case 58:chordalResonator=std::make_unique<ChordalResonator>();break;
  }
 }
 int kind()const noexcept{return type;}
 void prepare(double rate){fs=rate;mix=0;note=-1;velocity=0;if(delay)delay->prepare(rate);if(reverb)reverb->prepare(rate);if(echo)echo->prepare(rate);if(pitch)pitch->prepare(rate);if(loop)loop->prepare(rate);if(synth)synth->prepare(rate);if(crusher)crusher->prepare(rate);if(bassDrive)bassDrive->prepare(rate);if(width)width->prepare(rate);if(linkedCompressor)linkedCompressor->prepare(rate);if(harmonicTremolo)harmonicTremolo->prepare(rate);if(springReverb)springReverb->prepare(rate);
  if(plateReverb)plateReverb->prepare(rate);
  if(rotary)rotary->prepare(rate);
  if(reverseDelay)reverseDelay->prepare(rate);
  if(tapeEcho)tapeEcho->prepare(rate);
  if(polyphonicPitch)polyphonicPitch->prepare(rate);
  if(amp)amp->prepare(rate);
  if(autoSwell)autoSwell->prepare(rate);
  if(octaveFuzz)octaveFuzz->prepare(rate);
  if(stereoADT)stereoADT->prepare(rate);
  if(highBandTamer)highBandTamer->prepare(rate);
  if(glitchRepeat)glitchRepeat->prepare(rate);
  if(feedbackOvertone)feedbackOvertone->prepare(rate);
  if(sympatheticStrings)sympatheticStrings->prepare(rate);
  if(spectralGlitch)spectralGlitch->prepare(rate);
  if(petal)petal->prepare(rate);
  if(vowel)vowel->prepare(rate);
  if(glass)glass->prepare(rate);
  if(chordalResonator)chordalResonator->prepare(rate);
 }
 void configure(const AdvancedValues& v,float hostTempo=0) noexcept {
  values=v;auto tempo=[&](int i){return hostTempo>0?hostTempo:v[i];};
  switch(type){
   case 30:{StereoDelayParameters p;p.enabled=true;p.timeL=v[0];p.timeR=v[1];p.feedback=v[2];p.cross=v[3];p.lowCut=v[4];p.highCut=v[5];p.mix=v[6];p.modRate=v[7];p.modDepth=v[8];p.ducking=v[9];p.duckRelease=v[10];p.width=v[11];p.wetLevel=v[12];p.glide=v[13];p.filterMix=v[17];p.diffusion=v[18];p.pingPong=v[19]>.5f;p.tape=v[20]>.5f;
    if(v[21]>.5f){p.timeL=sequenceStepMilliseconds(v[0],tempo(14),v[15],true);p.timeR=sequenceStepMilliseconds(v[1],tempo(14),v[16],true);}delay->configure(p);break;}
   case 31:{StereoReverbParameters p;p.enabled=true;p.decay=v[0];p.size=v[1];p.preDelay=v[2];p.diffusion=v[3];p.early=v[4];p.mix=v[5];p.lowDecay=v[6];p.highDecay=v[7];p.lowFreq=v[8];p.highFreq=v[9];p.modRate=v[10];p.modDepth=v[11];p.width=v[12];p.ducking=v[13];p.release=v[14];p.wetLevel=v[15];p.inputHP=v[16];p.inputLP=v[17];p.preGlide=v[18]>.5f;p.detailRead=v[19]>.5f;reverb->configure(p);break;}
   case 32:{std::array<MultiHeadEcho::Head,4> heads;for(int i=0;i<4;++i)heads[i]={v[4*i],v[4*i+1],v[4*i+2],v[4*i+3]};echo->configure(heads);break;}
   case 33:{IntervalEcho::Parameters p;p.enabled=true;p.time=v[0];p.feedback=v[1];p.a=v[2];p.b=v[3];p.step=sequenceStepMilliseconds(v[4],tempo(7),v[8],v[9]>.5f);p.cutoff=v[5];p.mix=v[6];pitch->configure(p);break;}
   case 34:loop->configure(v[0],v[1],v[2],v[3]>.5f,true);break;
   case 35:{TrackingSynth::Parameters p;p.enabled=true;p.mix=v[0];p.transpose=v[1];p.detune=v[2];p.cutoff=v[3];p.resonance=v[4];p.attack=v[5];p.release=v[6];p.glide=v[7];p.wave=v[8];p.gate=v[9];synth->configure(p);break;}
   case 36:{SequenceCrusher::Parameters p;p.enabled=true;p.bits=v[0];p.rate=v[1];p.cutoff=v[2];p.stepMs=sequenceStepMilliseconds(v[3],tempo(15),v[16],v[17]>.5f);p.depth=v[4];p.mix=v[5];p.mode=v[6];p.stutterMs=v[7];p.stutter=v[8];for(int i=0;i<6;++i)p.steps[i]=v[9+i];p.pitch=v[18]>.5f;crusher->configure(p);break;}
   case 37:bassDrive->configure(v[0],v[1],v[2],v[3],v[4]);break;
   case 38:width->configure(v[0],v[1],v[2],v[3]);break;
   case 39:linkedCompressor->configure(v[0],v[1],v[2],v[3],v[4],v[5],v[6]);break;
   case 40:{
    const float rateHz=v[5]>.5f?1000.f/sequenceStepMilliseconds(0.f,tempo(6),v[7],true):v[0];
    harmonicTremolo->configure(rateHz,v[1],v[2],v[3],v[4]);break;
   }
   case 41:springReverb->configure(v[0],v[1],v[2],v[3],v[4],v[5]);break;
   case 42:
    plateReverb->configure(v[0],v[1],v[2],v[3],v[4],v[5]);
    plateReverb->setPreDelayCrossfade(v[6]>.5f);
    break;
   case 43:
    plateReverb->configure(v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8]);
    plateReverb->setPreDelayCrossfade(v[9]>.5f);
    break;
   case 44:rotary->configure(v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8]);break;
   case 45:
    reverseDelay->configure(sequenceStepMilliseconds(v[0],tempo(7),v[8],v[6]>.5f),v[1],v[2],v[3],v[4],v[5]);
    reverseDelay->setDucking(v[9],v[10]);
    break;
   case 46:
    tapeEcho->configure(sequenceStepMilliseconds(v[0],tempo(9),v[10],v[8]>.5f),v[1],v[2],v[3],v[4],v[5],v[6],v[7]);
    tapeEcho->setSmoothDrive(v[11]>.5f);
    tapeEcho->setDucking(v[12],v[13]);
    break;
   case 47:polyphonicPitch->configure(v[0],v[1],v[2]>.5f);break;
   case 48:case 49:amp->configure(v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7]);break;
   case 50:autoSwell->configure(v[0],v[1],v[2],v[3]);break;
   case 51:octaveFuzz->configure(v[0],v[1],v[2],v[3]);break;
   case 52:stereoADT->configure(v[0],v[1],v[2],v[3],v[4],v[5]);break;
   case 53:highBandTamer->configure(v[0],v[1],v[2],v[3],v[4],v[5]);break;
   case 54:glitchRepeat->configure(sequenceStepMilliseconds(v[0],tempo(1),v[2],v[3]>.5f),
                                   v[4],v[5],v[6]>.5f,v[7]);break;
   case 55:feedbackOvertone->configure(v[0],v[1],v[2],v[3],v[4]);break;
   case 56:sympatheticStrings->configure(v[0],v[1],v[2],v[3],v[4]);break;
   case 57:spectralGlitch->configure(v[0],v[1],sequenceStepMilliseconds(v[2],tempo(3),v[4],v[5]>.5f),v[6],v[7],v[8]>.5f,v[9]);break;
   case 59:petal->configure(v[0],v[1],v[2],v[3],v[4],v[5]);break;
   case 60:vowel->configure(v[0],v[1],v[2],v[3],v[4],v[5]);break;
   case 61:glass->configure(v[0],v[1],v[2],v[3],sequenceStepMilliseconds(v[4],tempo(5),v[6],v[7]>.5f));break;
   case 58:chordalResonator->configure(v);break;
  }
 }
 std::array<float,2> process(float l,float r,bool stereo=true) noexcept {
  if(delay)return delay->process(l,r);if(reverb)return reverb->process(l,r);
  if(echo){const auto wet=echo->process((l+r)*.5f);mix+=float(1.-std::exp(-1./(fs*.01)))*(values[16]-mix);return {l*(1-mix)+wet[0]*mix,r*(1-mix)+wet[1]*mix};}
  if(pitch)return pitch->process(l,r);if(loop)return loop->process(l,r);
  if(synth){const auto frame=synth->process(l,r);note=values[10]>.5f?frame.note:-1;velocity=frame.velocity;return frame.audio;}
  if(crusher)return crusher->process(l,r);
  if(bassDrive)return bassDrive->process(l,r);
  if(width)return width->process(l,r);
  if(linkedCompressor)return linkedCompressor->process(l,r);
  if(harmonicTremolo)return harmonicTremolo->process(l,r,stereo);
  if(springReverb)return springReverb->process(l,r);
  if(plateReverb)return plateReverb->process(l,r);
  if(rotary)return rotary->process(l,r,stereo);
  if(reverseDelay)return reverseDelay->process(l,r);
  if(tapeEcho)return tapeEcho->process(l,r);
  if(polyphonicPitch)return polyphonicPitch->process(l,r,stereo);
  if(amp)return amp->process(l,r);
  if(autoSwell)return autoSwell->process(l,r);
  if(octaveFuzz)return octaveFuzz->process(l,r);
  if(stereoADT)return stereoADT->process(l,r);
  if(highBandTamer)return highBandTamer->process(l,r);
  if(glitchRepeat)return glitchRepeat->process(l,r);
  if(feedbackOvertone)return feedbackOvertone->process(l,r);
  if(sympatheticStrings)return sympatheticStrings->process(l,r);
  if(spectralGlitch)return spectralGlitch->process(l,r);
  if(petal)return petal->process(l,r);
  if(vowel)return vowel->process(l,r);
  if(glass)return glass->process(l,r);
  if(chordalResonator)return chordalResonator->process(l,r);
  return {l,r};
 }
 void command(unsigned bits)noexcept {if(loop)loop->command(bits);}
 unsigned status()const noexcept{return loop?unsigned(loop->layerCount())|(loop->isRecording()?256u:0u)|(loop->isPlaying()?512u:0u):0;}
 int midiNote()const noexcept{return note;}float midiVelocity()const noexcept{return velocity;}
private:
 int type,note=-1;float velocity=0,mix=0;double fs=48000;AdvancedValues values{};
 std::unique_ptr<StereoDelay>delay;std::unique_ptr<StereoReverb>reverb;std::unique_ptr<MultiHeadEcho>echo;
 std::unique_ptr<IntervalEcho>pitch;std::unique_ptr<LayerLoom>loop;std::unique_ptr<TrackingSynth>synth;std::unique_ptr<SequenceCrusher>crusher;
 std::unique_ptr<BassParallelDrive> bassDrive;
 std::unique_ptr<StereoWidth> width;
 std::unique_ptr<StereoLinkedCompressor> linkedCompressor;
 std::unique_ptr<HarmonicTremolo> harmonicTremolo;
 std::unique_ptr<SpringReverb> springReverb;
 std::unique_ptr<PlateReverb> plateReverb;
 std::unique_ptr<RotarySpeaker> rotary;
 std::unique_ptr<ReverseDelay> reverseDelay;
 std::unique_ptr<TapeEcho> tapeEcho;
 std::unique_ptr<PolyphonicPitchShift> polyphonicPitch;
 std::unique_ptr<OriginalAmpVoice> amp;
 std::unique_ptr<AutoSwell> autoSwell;
 std::unique_ptr<OctaveFuzz> octaveFuzz;
 std::unique_ptr<StereoADT> stereoADT;
 std::unique_ptr<HighBandTamer> highBandTamer;
 std::unique_ptr<GlitchRepeat> glitchRepeat;
 std::unique_ptr<FeedbackOvertone> feedbackOvertone;
 std::unique_ptr<SympatheticStrings> sympatheticStrings;
 std::unique_ptr<SpectralGlitch> spectralGlitch;
 std::unique_ptr<PetalCascade> petal;
 std::unique_ptr<VowelCurrent> vowel;
 std::unique_ptr<GlassArp> glass;
 std::unique_ptr<ChordalResonator> chordalResonator;
};
}
