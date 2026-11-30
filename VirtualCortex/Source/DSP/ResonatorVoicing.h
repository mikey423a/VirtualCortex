#pragma once
#include "AdvancedGridParameters.h"
#include <limits>
#include <bitset>
#include <optional>

namespace vc {
inline void applyResonatorShape(AdvancedValues& values,int shape) noexcept {
 constexpr int intervals[3][6]={{0,7,10,14,15,24},{0,7,12,19,24,31},{0,5,7,12,17,19}};
 if(shape<0||shape>=3)return;
 int root=int(std::round(values[6]));
 while(root+intervals[shape][5]>96)root-=12;
 for(int i=0;i<6;++i)values[6+i]=float(root+intervals[shape][i]);
}

// MIDI selects pitches only; the guitar still supplies all excitation.
class ResonatorKeys {
public:
 void updateTransport(std::optional<bool> playing) noexcept {
  if(!playing.has_value())return;
  if(wasPlaying&&!*playing)clearNotes();
  wasPlaying=*playing;
 }
 bool event(const unsigned char* data,int size) noexcept {
  if(size!=3)return false;
  const int status=data[0],key=data[1];
  if(status==0xb0){
   if(key==120||key==123){
    // A host panic always restores the stored tuning, even with the pedal down.
    clearNotes();
    return true;
   }
   if(key!=64&&key!=121)return false;
   const bool nextPedal=key==64&&data[2]>=64;
   if(pedalDown==nextPedal)return false;
   pedalDown=nextPedal;
   if(pedalDown)return false;
   const bool changed=latched.any();
   latched.reset();
   return changed;
  }
  if(key>127 || (status!=0x80 && status!=0x90))return false;
  auto& count=presses[key];
  if(status==0x90&&data[2]>0){
   const bool wasSounding=count!=0||latched[key];
   if(count<std::numeric_limits<unsigned>::max())++count;
   latched.reset(key);
   return !wasSounding;
  }
  if(count==0||--count!=0)return false;
  latched.set(key,pedalDown);
  return !pedalDown;
 }
 void apply(AdvancedValues& v) const noexcept {
  if(v[13]<.5f)return;
  std::array<int,6> notes{};
  int count=0;
  for(int key=0;key<128 && count<6;++key)
   if(presses[key]||latched[key])notes[count++]=key;
  if(count)for(int i=0;i<6;++i)v[6+i]=float(notes[i%count]);
 }
private:
 void clearNotes() noexcept {
  presses.fill(0);
  latched.reset();
  pedalDown=false;
 }
 bool wasPlaying=false;
 std::array<unsigned,128> presses{};
 std::bitset<128> latched;
 bool pedalDown=false;
};
}
