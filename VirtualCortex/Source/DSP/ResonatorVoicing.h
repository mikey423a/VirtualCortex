#pragma once
#include "AdvancedGridParameters.h"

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
 bool event(const unsigned char* data,int size) noexcept {
  if(size!=3)return false;
  const int status=data[0],key=data[1];
  if(status==0xb0 && (key==120||key==123)){held={};return true;}
  if(key>127 || (status!=0x80 && status!=0x90))return false;
  const bool down=status==0x90 && data[2]>0;
  if(held[key]==down)return false;
  held[key]=down;
  return true;
 }
 void apply(AdvancedValues& v) const noexcept {
  if(v[13]<.5f)return;
  std::array<int,6> notes{};
  int count=0;
  for(int key=0;key<128 && count<6;++key)
   if(held[key])notes[count++]=key;
  if(count)for(int i=0;i<6;++i)v[6+i]=float(notes[i%count]);
 }
private:
 std::array<bool,128> held{};
};
}
