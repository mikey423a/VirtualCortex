#include "DSP/ResonatorVoicing.h"
#include <cstdlib>
#include <iostream>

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
}
