#include "DSP/ResonatorVoicing.h"
#include "DSP/ChordalResonator.h"
#include <cstdlib>
#include <iostream>
#include <vector>

static std::vector<float> render(double rate,bool transportStop,bool panic){
 vc::ResonatorKeys keys;
 vc::ChordalResonator effect;
 effect.prepare(rate);
 auto saved=vc::advancedDefaults(int(vc::BlockType::ChordalResonator));
 saved[5]=1.f;
 saved[13]=1.f;
 auto midi=[&](unsigned char status,unsigned char key,unsigned char value){
  const unsigned char message[]={status,key,value};
  keys.event(message,3);
 };
 std::vector<float> samples;
 for(int block=0;block<48;++block){
  keys.updateTransport(!transportStop||block<16||block>=24);
  if(block==0)midi(0x90,69,100);
  if(block==1)midi(0xb0,64,127);
  if(block==2)midi(0x80,69,0);
  if(block==16&&panic)midi(0xb0,123,0);
  if(block==20)midi(0x90,57,100);
  if(block==32)midi(0x80,57,0);
  auto live=saved;
  keys.apply(live);
  effect.configure(live);
  for(int i=0;i<128;++i){
   const float input=block>=16&&block<20?0.f:
       float(.25*std::sin(2.*vc::timefx::pi*440.*(128*block+i)/rate));
   samples.push_back(effect.process(input,0.f)[0]);
  }
 }
 return samples;
}

int main(){
 vc::ResonatorKeys keys;
 auto midi=[&](unsigned char status,unsigned char key,unsigned char value){
  const unsigned char message[]={status,key,value};
  keys.event(message,3);
 };
 auto expect=[&](int first,int second,const char* error){
  auto values=vc::advancedDefaults(int(vc::BlockType::ChordalResonator));
  values[13]=1.f;
  keys.apply(values);
  if(values[6]!=first||values[7]!=second){
   std::cerr<<error<<'\n';
   std::exit(1);
  }
 };
 keys.updateTransport(true);
 midi(0xb0,123,0);
 midi(0xb0,64,127);
 midi(0x90,60,100);
 midi(0x80,60,0);
 midi(0x90,67,100);
 keys.updateTransport(std::nullopt);
 expect(60,67,"Unknown transport discarded playing notes");
 keys.updateTransport(false);
 expect(40,47,"Stopping retained a pressed or pedal-held note");
 midi(0x90,72,100);
 keys.updateTransport(false);
 expect(72,72,"Stopped host discarded live MIDI");
 keys.updateTransport(true);
 expect(72,72,"Restart discarded a monitored note");
 midi(0x80,72,0);
 expect(40,47,"Stop left the pedal down");
 midi(0x90,74,100);
 keys.updateTransport(false);
 expect(40,47,"Second stop failed to clear notes");

 for(const double rate:{44100.,48000.,96000.}){
  const auto stopped=render(rate,true,false);
  if(stopped!=render(rate,false,true)||stopped==render(rate,false,false)){
   std::cerr<<"Wrong stopped voicing at "<<rate<<" Hz\n";
   return 1;
  }
  double tailEnergy=0.;
  for(int i=16*128;i<20*128;++i)tailEnergy+=double(stopped[i])*stopped[i];
  if(!std::isfinite(tailEnergy)||tailEnergy<=1.e-8){
   std::cerr<<"Missing resonator tail at "<<rate<<" Hz\n";
   return 1;
  }
  std::cout<<rate<<" Hz: transport stop matches MIDI panic, tail energy "<<tailEnergy<<'\n';
 }
}
