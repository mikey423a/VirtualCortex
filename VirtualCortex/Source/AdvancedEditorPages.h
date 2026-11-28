#pragma once
#include "DSP/AdvancedGridParameters.h"

namespace vc {
inline constexpr int advancedPageCapacity=8;

struct AdvancedEditorPage {
 const char* name=nullptr;
 int count=0;
 std::array<int,advancedPageCapacity> indices{};
};

constexpr AdvancedEditorPage controlRange(const char* name,int first,int count) noexcept {
 AdvancedEditorPage result{name,count,{}};
 for(int i=0;i<count;++i)result.indices[i]=first+i;
 return result;
}

constexpr bool hasNamedAdvancedPages(int type) noexcept {
 switch(static_cast<BlockType>(type)){
  case BlockType::ShimmerReverb:
  case BlockType::RotarySpeaker:
  case BlockType::ReverseDelay:
  case BlockType::ChordalResonator:
  case BlockType::TapeEcho:return true;
  default:return false;
 }
}

constexpr int advancedEditorPageCount(int type) noexcept {
 if(!isAdvanced(type))return 0;
 if(hasNamedAdvancedPages(type))return 2;
 return (advancedDefinitions[type-firstAdvanced].count+advancedPageCapacity-1)/advancedPageCapacity;
}

constexpr AdvancedEditorPage advancedEditorPage(int type,int page) noexcept {
 if(page<0||page>=advancedEditorPageCount(type))return {};
 switch(static_cast<BlockType>(type)){
  case BlockType::ShimmerReverb:
   return page==0?AdvancedEditorPage{"REVERB",7,{0,1,2,3,4,5,9}}:controlRange("PITCH",6,3);
  case BlockType::RotarySpeaker:return page==0?AdvancedEditorPage{"SPEED",4,{8,0,1,2}}:controlRange("SOUND",3,5);
  case BlockType::ReverseDelay:
   return page==0?controlRange("SOUND",1,5):AdvancedEditorPage{"TEMPO / DUCK",6,{0,6,7,8,9,10}};
  case BlockType::ChordalResonator:return page==0?controlRange("MATERIAL",0,6):controlRange("VOICING",6,8);
  case BlockType::TapeEcho:
   return page==0?AdvancedEditorPage{"SOUND",8,{1,2,11,3,4,5,6,7}}:
                  AdvancedEditorPage{"TEMPO / DUCK",6,{0,8,9,10,12,13}};
  default:break;
 }
 const int first=page*advancedPageCapacity;
 return controlRange(nullptr,first,std::min(advancedPageCapacity,advancedDefinitions[type-firstAdvanced].count-first));
}
}
