#pragma once
#include "PluginProcessor.h"
#include "AdvancedEditorPages.h"
// Uses the same rotary look-and-feel as the main editor, with eight controls per
// page so every parameter remains readable at the original design resolution.
class AdvancedGridEditor final:public juce::Component {
public:
 explicit AdvancedGridEditor(VirtualCortexProcessor& p):processor(p){
  setComponentID("advanced-grid-editor");setOpaque(true);
  for(int i=0;i<vc::advancedPageCapacity;++i){auto& slider=sliders[i];slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,180,22);slider.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff57f5d5));
   slider.onValueChange=[this,i]{if(!refreshing&&sliders[i].isVisible())processor.setAdvancedValue(row,col,currentPage.indices[i],(float)sliders[i].getValue());};addChildComponent(slider);
   toggles[i].onClick=[this,i]{if(!refreshing&&toggles[i].isVisible())processor.setAdvancedValue(row,col,currentPage.indices[i],toggles[i].getToggleState()?1.f:0.f);};addChildComponent(toggles[i]);
  }
  previous.setComponentID("advanced-previous");next.setComponentID("advanced-next");
  previous.onClick=[this]{if(page>0){--page;layoutPage();}};next.onClick=[this]{if(page+1<pageCount()){++page;layoutPage();}};
  shapes.setComponentID("chord-shape");
  shapes.addItem("Minor 9",1);shapes.addItem("Open Fifths",2);shapes.addItem("Suspended",3);
  shapes.setTextWhenNothingSelected("Apply chord...");
  shapes.onChange=[this]{
   const int id=shapes.getSelectedId();
   if(id>0){processor.applyResonatorShape(row,col,id-1);shapes.setSelectedId(0,juce::dontSendNotification);refresh();}
  };
  addChildComponent(shapes);
  addAndMakeVisible(previous);addAndMakeVisible(next);
  const char* commands[]={"REC / OVERDUB","STOP","PLAY","UNDO","REDO","CLEAR"};
  for(int i=0;i<6;++i){loopButtons[i].setButtonText(commands[i]);loopButtons[i].setComponentID("advanced-loop-"+juce::String(i));loopButtons[i].onClick=[this,i]{processor.gridLoopCommand(row,col,1u<<i);};addChildComponent(loopButtons[i]);}
 }
 void select(int r,int c,int t){if(row==r&&col==c&&type==t){refresh();return;}row=r;col=c;type=t;page=0;layoutPage();}
 void refresh(){refreshValues(false);}
 void resized()override {const int w=getWidth()/4;for(int i=0;i<vc::advancedPageCapacity;++i){int x=(i%4)*w,y=(i/4)*98;sliders[i].setBounds(x+12,y+24,w-24,72);toggles[i].setBounds(x+20,y+38,w-40,40);}shapes.setBounds(10,201,144,28);previous.setBounds(getWidth()-280,201,120,28);next.setBounds(getWidth()-150,201,140,28);for(int i=0;i<6;++i)loopButtons[i].setBounds(8+i*(getWidth()-16)/6,128,(getWidth()-16)/6-5,34);}
 void paint(juce::Graphics& g)override {
  g.fillAll(juce::Colour(0xff1e1e1e));if(!vc::isAdvanced(type))return;const auto& d=vc::advancedDefinitions[type-vc::firstAdvanced];const int w=getWidth()/4;
  g.setFont(13.f);for(int i=0;i<currentPage.count;++i){const int index=currentPage.indices[i];int x=i%4*w,y=i/4*98;g.setColour(juce::Colour(0xff080808));g.drawRect(x,y,w,98);g.setColour(juce::Colours::white);g.drawFittedText(d.controls[index].label,x+10,y+4,w-20,22,juce::Justification::centredLeft,1);}
  g.setColour(juce::Colour(0xffaaaaaa));g.setFont(13.f);
  juce::String status=currentPage.name?currentPage.name:"PAGE";
  status+=" "+juce::String(page+1)+" / "+juce::String(pageCount())+"   |   ROW "+juce::String(row+1)+" / SLOT "+juce::String(col+1);
  if(type==static_cast<int>(vc::BlockType::GridLayerLoom)){const unsigned s=processor.gridLoopStatus(row,col);status=juce::String(s&255u)+" layers  |  "+((s&256)?"RECORDING":(s&512)?"PLAYING":"STOPPED")+"  |  Loop audio is session-only";}
  if(type==static_cast<int>(vc::BlockType::GridPrismSynth))status+="   |   MIDI CH "+juce::String((row*8+col)%15+2);
  const int statusX=shapes.isVisible()?162:12;
  g.drawFittedText(status,statusX,201,getWidth()-293-statusX,28,juce::Justification::centredLeft,1);
 }
private:
 VirtualCortexProcessor& processor;int row=-1,col=-1,type=0,page=0;bool refreshing=false;
 vc::AdvancedEditorPage currentPage;
 std::array<juce::Slider,vc::advancedPageCapacity> sliders;
 std::array<juce::ToggleButton,vc::advancedPageCapacity> toggles;
 std::array<juce::TextButton,6> loopButtons;
 juce::ComboBox shapes;
 juce::TextButton previous{"PREVIOUS"},next{"NEXT"};
 int pageCount()const{return vc::advancedEditorPageCount(type);}

 void refreshValues(bool rebind){
  if(!vc::isAdvanced(type))return;
  refreshing=true;
  const auto values=processor.getAdvancedValues(row,col);
  for(int i=0;i<currentPage.count;++i){
   const float value=values[currentPage.indices[i]];
   if(rebind||(!sliders[i].isMouseButtonDown()&&!sliders[i].hasKeyboardFocus(true)))
    sliders[i].setValue(value,juce::dontSendNotification);
   toggles[i].setToggleState(value>.5f,juce::dontSendNotification);
   if(type==int(vc::BlockType::ChordalResonator)&&currentPage.indices[i]==13)
    toggles[i].setButtonText(value>.5f?"ON":"OFF");
  }
  refreshing=false;
  repaint();
 }

 void layoutPage(){
  refreshing=true;
  // Close edits on the old page before the same component is bound to a new control.
  for(auto& slider:sliders)slider.hideTextBox(true);
  shapes.setVisible(type==int(vc::BlockType::ChordalResonator)&&page==1);
  currentPage=vc::advancedEditorPage(type,page);
  for(int i=0;i<vc::advancedPageCapacity;++i){
   if(i>=currentPage.count){
    sliders[i].setComponentID({});
    toggles[i].setComponentID({});
    sliders[i].setVisible(false);
    toggles[i].setVisible(false);
    continue;
   }
   const auto& c=vc::advancedDefinitions[type-vc::firstAdvanced].controls[currentPage.indices[i]];
   const auto id="advanced-"+juce::String(c.id);
   sliders[i].setComponentID(id);
   toggles[i].setComponentID(id);
   sliders[i].setRange(c.low,c.high,c.step);
   sliders[i].setNumDecimalPlacesToDisplay(c.step>=1.f?0:(c.high-c.low)>100?1:3);
   sliders[i].setDoubleClickReturnValue(true,c.initial);
   toggles[i].setButtonText("ON");
   const bool pitchDelay=type==static_cast<int>(vc::BlockType::PolyphonicPitchShift)&&currentPage.indices[i]==2;
   toggles[i].setTooltip(pitchDelay?"At 48 kHz the shifted signal arrives about 16 ms sooner.":"");
   sliders[i].setVisible(!c.toggle);
   toggles[i].setVisible(c.toggle);
  }
  for(auto& b:loopButtons)b.setVisible(type==static_cast<int>(vc::BlockType::GridLayerLoom));
  const int count=pageCount();
  const auto* previousPage=vc::advancedEditorPage(type,0).name;
  const auto* nextPage=vc::advancedEditorPage(type,1).name;
  previous.setButtonText(previousPage?previousPage:"PREVIOUS");
  next.setButtonText(nextPage?nextPage:"NEXT");
  previous.setEnabled(page>0);
  next.setEnabled(page+1<count);
  previous.setVisible(count>1);
  next.setVisible(count>1);
  refreshing=false;
  refreshValues(true);
  resized();
 }
};
