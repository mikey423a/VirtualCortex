#include "PluginEditor.h"
#include <cmath>

namespace {
const juce::Colour background(0xff090a0b), panel(0xff1c1c1c), muted(0xff8a8e93), mint(0xff61fbd8);
void drawCaption(juce::Graphics& g,const juce::String& s,juce::Rectangle<int> r,float size,juce::Colour c=juce::Colours::white,int align=juce::Justification::centredLeft,bool bold=false){
 g.setColour(c);g.setFont(juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain)));g.drawFittedText(s,r,align,1);
}
}
CortexLookAndFeel::CortexLookAndFeel(){
 setColour(juce::ResizableWindow::backgroundColourId,background);
 setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff202123));
 setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff36383b));
 setColour(juce::ComboBox::textColourId,juce::Colours::white);
 setColour(juce::PopupMenu::backgroundColourId,panel);
 setColour(juce::PopupMenu::highlightedBackgroundColourId,juce::Colour(0xff28483f));
 setColour(juce::ToggleButton::textColourId,juce::Colours::white);
 setColour(juce::ToggleButton::tickColourId,mint);
 setColour(juce::Slider::thumbColourId,mint);
 setColour(juce::Slider::trackColourId,mint);
 setColour(juce::Slider::backgroundColourId,juce::Colour(0xff303639));
 setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
 setColour(juce::Slider::textBoxTextColourId,juce::Colours::white);
 setColour(juce::Slider::textBoxBackgroundColourId,juce::Colours::transparentBlack);
}
void CortexLookAndFeel::drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool over,bool){
 const auto id=b.getComponentID();auto r=b.getLocalBounds().toFloat();
 if(id=="directory"||id=="edit-menu"){return;}
 if(id=="add-parallel-effect"){
  const auto shape=r.reduced(.75f);
  g.setColour(juce::Colour(over?0xff254840:0xff172a27));
  g.fillRoundedRectangle(shape,5.f);
  g.setColour(mint.withAlpha(over?.85f:.45f));
  g.drawRoundedRectangle(shape,5.f,1.f);
  return;
 }
 if(id.startsWith("stereo-page-")){g.setColour(panel);g.fillRoundedRectangle(r,4.f);if(b.getToggleState()){g.setColour(mint);g.fillRect(r.withHeight(2.f));}return;}
 if(id.startsWith("device-")){if(b.getToggleState()||over){g.setColour(juce::Colour(0xff111212));g.fillRoundedRectangle(r,6.f);}return;}
 g.setColour(juce::Colour(b.getToggleState()&&id.startsWith("quick-")?0xffffd545:(over?0xff292929:0xff1d1d1d)));g.fillRoundedRectangle(r.reduced(.5f),id.startsWith("lane-")?16.f:5.f);
}
void CortexLookAndFeel::drawButtonText(juce::Graphics& g,juce::TextButton& b,bool,bool){
 const auto id=b.getComponentID();auto r=b.getLocalBounds();
 if(id=="pedal"){g.setColour(juce::Colours::white);juce::Path foot;foot.startNewSubPath(20,23);foot.lineTo(25,15);foot.lineTo(35,12);foot.lineTo(38,7);foot.lineTo(43,10);foot.lineTo(45,18);foot.lineTo(36,22);foot.lineTo(33,26);foot.lineTo(20,26);foot.closeSubPath();g.strokePath(foot,juce::PathStrokeType(1.f));g.drawLine(17,29,46,29,1.f);return;}
 if(id=="save"){g.setColour(muted);auto box=r.toFloat().reduced(9.f);g.drawRect(box,1.5f);g.drawRect(box.reduced(4.f,0).withHeight(7.f),1.f);g.drawRect(box.reduced(4.f,0).withY(box.getBottom()-8).withHeight(8.f),1.f);return;}
 if(id=="open"){drawCaption(g,"...",r,21.f,muted,juce::Justification::centred);return;}
 const auto c=id.startsWith("row-route-")&&b.getToggleState()?mint:id.startsWith("stereo-page-")&&b.getToggleState()?mint:b.getToggleState()&&id.startsWith("quick-")?juce::Colours::black:(id.startsWith("device-")&&b.getToggleState()?juce::Colour(0xff8bf879):(id=="directory"?muted:juce::Colours::white));
 drawCaption(g,b.getButtonText(),id.startsWith("device-")?r.reduced(9,0):r,id.startsWith("quick-")?16.f:(id.startsWith("device-")?15.f:14.f),c,id.startsWith("device-")?juce::Justification::centredLeft:juce::Justification::centred);
}
void CortexLookAndFeel::drawToggleButton(juce::Graphics& g,juce::ToggleButton& b,bool over,bool){
 if(b.getComponentID()=="power"||b.getComponentID()=="bypass"){
  const auto r=b.getLocalBounds().toFloat().reduced(8.f);const auto c=b.getToggleState()?mint:muted;
  g.setColour(c);juce::Path arc;arc.addCentredArc(r.getCentreX(),r.getCentreY(),r.getWidth()*.4f,r.getWidth()*.4f,0,.55f,5.73f,true);g.strokePath(arc,juce::PathStrokeType(1.4f));g.drawLine(r.getCentreX(),r.getY()+1,r.getCentreX(),r.getCentreY(),1.4f);return;
 }
 if(b.getComponentID().startsWith("route-")&&b.getComponentID()!="route-average"){
  const auto r=b.getLocalBounds().toFloat().reduced(3.f,2.f);const bool on=b.getToggleState(),enabled=b.isEnabled();
  g.setColour(on?juce::Colour(0xff183c34):juce::Colour(over?0xff292e2d:0xff202524));g.fillRoundedRectangle(r,5.f);
  g.setColour(enabled?(on?mint:juce::Colour(0xff46504d)):juce::Colour(0xff2a302e));g.drawRoundedRectangle(r,5.f,on?1.5f:1.f);
  drawCaption(g,b.getButtonText(),r.toNearestInt(),13.f,enabled?(on?mint:juce::Colour(0xffb6bfbc)):juce::Colour(0xff505855),juce::Justification::centred);return;
 }
 juce::LookAndFeel_V4::drawToggleButton(g,b,over,false);
}
void CortexLookAndFeel::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider& s){
 const float size=juce::jmin((float)w,(float)h)-10.f;
 const auto r=juce::Rectangle<float>(size,size).withCentre({x+w*.5f,y+h*.5f});
 const float radius=size*.5f,angle=start+pos*(end-start);
 g.setColour(juce::Colour(0xff080909));g.fillEllipse(r.expanded(2.f));
 g.setColour(juce::Colour(0xff26282a));g.fillEllipse(r.reduced(7.f));
 juce::Path track;track.addCentredArc(r.getCentreX(),r.getCentreY(),radius,radius,0,start,end,true);
 g.setColour(juce::Colour(0xff35383b));g.strokePath(track,juce::PathStrokeType(3.f));
 juce::Path arc;arc.addCentredArc(r.getCentreX(),r.getCentreY(),radius,radius,0,start,angle,true);
 g.setColour(s.findColour(juce::Slider::rotarySliderFillColourId));g.strokePath(arc,juce::PathStrokeType(3.f));
 juce::Path pointer;pointer.startNewSubPath(0,-radius*.72f);pointer.lineTo(0,-radius*.18f);
 g.setColour(juce::Colours::white);g.strokePath(pointer,juce::PathStrokeType(2.f),juce::AffineTransform::rotation(angle).translated(r.getCentreX(),r.getCentreY()));
}
CortexBlockButton::CortexBlockButton():juce::Button("Signal slot"){setWantsKeyboardFocus(true);}
juce::Colour CortexBlockButton::colourFor(int type){
 if(type==static_cast<int>(vc::BlockType::BassParallelDrive))return juce::Colour(0xffe09956);
 if(type==static_cast<int>(vc::BlockType::StereoWidth))return juce::Colour(0xff79bbfa);
 if(type==static_cast<int>(vc::BlockType::StereoLinkedCompressor))return juce::Colour(0xffe6ad55);
 if(type==static_cast<int>(vc::BlockType::HarmonicTremolo))return juce::Colour(0xffab7af0);
 if(type==static_cast<int>(vc::BlockType::SpringReverb))return juce::Colour(0xff61fbd8);
 if(type>=static_cast<int>(vc::BlockType::StereoPlateReverb)&&vc::isAdvanced(type)){
  switch(static_cast<vc::BlockType>(type)){
   case vc::BlockType::StereoPlateReverb:return juce::Colour(0xff5fded3);
   case vc::BlockType::ShimmerReverb:return juce::Colour(0xff92ebc4);
   case vc::BlockType::RotarySpeaker:return juce::Colour(0xffb198ed);
   case vc::BlockType::ReverseDelay:return juce::Colour(0xff73bdf3);
   case vc::BlockType::TapeEcho:return juce::Colour(0xffe8aa60);
   case vc::BlockType::PolyphonicPitchShift:return juce::Colour(0xffc193fe);
   case vc::BlockType::AmpAmericanClean:return juce::Colour(0xfff4a66d);
   case vc::BlockType::AmpTightHighGain:return juce::Colour(0xfffb647e);
   case vc::BlockType::AutoSwell:return juce::Colour(0xff8bd8c7);
   case vc::BlockType::OctaveFuzz:return juce::Colour(0xfff18bb2);
   case vc::BlockType::StereoADT:return juce::Colour(0xffb4a1ee);
   case vc::BlockType::HighBandTamer:return juce::Colour(0xffe5ae72);
   case vc::BlockType::GlitchRepeat:return juce::Colour(0xff7cc7f2);
   case vc::BlockType::PetalCascade:return juce::Colour(0xffe79dbf);
   case vc::BlockType::GlassArp:return juce::Colour(0xff9ecde3);
   case vc::BlockType::VowelCurrent:return juce::Colour(0xff88d4de);
   case vc::BlockType::ChordalResonator:return juce::Colour(0xff85d9bd);
   case vc::BlockType::SpectralGlitch:return juce::Colour(0xffb9a0fa);
   case vc::BlockType::SympatheticStrings:return juce::Colour(0xff91d4aa);
   case vc::BlockType::FeedbackOvertone:return juce::Colour(0xffdc9ade);
   default:break;
  }
 }
 if(vc::isAdvanced(type))type-=7;
 const juce::uint32 values[]={0xff41454a,0xffd8a944,0xfff25562,0xff57d3bf,0xff4097ef,0xff43d8c9,0xff61fbd8,0xff9265ff,0xffe6ad55,0xffee8641,0xffe6546d,0xffb68af5,0xff829cff,0xffda88de,0xffd8bf55,0xff64bed6,0xffae81ed,0xffe28aaf,0xffa0b99c,0xff6fb8df,0xff75a5ec,0xff6bdbcb,0xffa0a7ad,0xff61fbd8,0xff61fbd8,0xffd8a944,0xffd8a944,0xff749bff,0xffeac967,0xff63dab5};
 return juce::Colour(values[juce::jlimit(0,29,type)]);
}
juce::String CortexBlockButton::nameFor(int type){
 if(vc::isAdvanced(type))return vc::advancedDefinitions[type-30].name;

 const char* names[]={"Empty","Gate","Amp","Cabinet","EQ","Delay","Reverb","Tremolo","Compressor","Overdrive","Distortion","Chorus","Flanger","Phaser","Wah","Bit-crusher","Vibrato","Ring modulator","Gain","Low / High Cut","Tone EQ","Room Reverb","Output","Stereo Delay","Stereo Reverb","Four-head Echo","Chase Pitch Delay","Layer Loom","Prism Synth","Ottocrush"};
 return names[juce::jlimit(0,29,type)];
}
void CortexBlockButton::drawIcon(juce::Graphics& g,juce::Rectangle<float> r,int type,juce::Colour colour){
 if(type==32||type==33)type=5;else if(type==35)type=7;
 if(type==30)type=5;else if(type==31)type=6;
 switch(static_cast<vc::BlockType>(type)){
  case vc::BlockType::StereoPlateReverb:case vc::BlockType::ShimmerReverb:type=6;break;
  case vc::BlockType::RotarySpeaker:type=11;break;
  case vc::BlockType::ReverseDelay:case vc::BlockType::TapeEcho:type=5;break;
  case vc::BlockType::PolyphonicPitchShift:type=16;break;
  case vc::BlockType::AmpAmericanClean:case vc::BlockType::AmpTightHighGain:type=2;break;
  case vc::BlockType::AutoSwell:type=18;break;
  case vc::BlockType::OctaveFuzz:type=10;break;
  case vc::BlockType::StereoADT:type=11;break;
  case vc::BlockType::HighBandTamer:type=4;break;
  case vc::BlockType::GlitchRepeat:type=15;break;
  case vc::BlockType::PetalCascade:type=6;break;
  case vc::BlockType::GlassArp:type=5;break;
  case vc::BlockType::VowelCurrent:type=14;break;
  case vc::BlockType::ChordalResonator:type=5;break;
  case vc::BlockType::SpectralGlitch:type=5;break;
  case vc::BlockType::SympatheticStrings:type=5;break;
  case vc::BlockType::FeedbackOvertone:type=16;break;
  default:break;
 }
 g.setColour(colour);const auto cx=r.getCentreX(),cy=r.getCentreY();const auto u=r.getWidth()/24.f;
 juce::Path p;
 if(type==1){
  // A fan of narrow gating envelopes, readable at sidebar and grid sizes.
  for(float angle:{0.f,.48f,.96f,1.44f}){
   juce::Path blade;
   blade.startNewSubPath(0.f,0.f);
   blade.lineTo(-1.8f*u,-17.f*u);
   blade.quadraticTo(2.5f*u,-12.f*u,0.f,0.f);
   blade.applyTransform(juce::AffineTransform::rotation(angle).translated(cx-7*u,cy+8*u));
   g.strokePath(blade,juce::PathStrokeType(1.25f*u));
  }
  return;
 }
 if(type==34){
  g.drawRoundedRectangle(r.reduced(1*u,3*u),2*u,1.2f);
  for(float offset:{-5.f,5.f}){g.drawEllipse(cx+(offset-3)*u,cy-5*u,6*u,6*u,1.2f);g.fillEllipse(cx+(offset-1)*u,cy-3*u,2*u,2*u);}
  g.drawLine(cx-6*u,cy+5*u,cx+6*u,cy+5*u,1.2f);return;
 }
 if(type==36){
  const float heights[]={4,12,7,17};for(int i=0;i<4;++i)g.drawRect(cx+(i*5-9)*u,cy+(9-heights[i])*u,3*u,heights[i]*u,1.2f);return;
 }
 if(type==static_cast<int>(vc::BlockType::SpringReverb)){
  juce::Path coil;
  for(int i=0;i<=48;++i){
   const float t=i/48.f;
   const float x=cx+(20.f*t-10.f)*u;
   const float y=cy+6.f*std::sin(6.2831853f*4.f*t)*u;
   if(i==0)coil.startNewSubPath(x,y);else coil.lineTo(x,y);
  }
  g.strokePath(coil,juce::PathStrokeType(1.4f*u));
  return;
 }
 if(type==static_cast<int>(vc::BlockType::HarmonicTremolo)){
  juce::Path waves;
  for(float direction:{-1.f,1.f}){
   for(int i=0;i<=20;++i){
    const float position=i/20.f;
    const float x=cx+(20.f*position-10.f)*u;
    const float y=cy+direction*(4.f+2.9f*std::sin(6.2831853f*position))*u;
    if(i==0)waves.startNewSubPath(x,y);else waves.lineTo(x,y);
   }
  }
  g.strokePath(waves,juce::PathStrokeType(1.4f*u));
  return;
 }
 if(type==static_cast<int>(vc::BlockType::StereoWidth)){
  g.drawLine(cx,cy-8*u,cx,cy+8*u,1.2f*u);
  for(float dir:{-1.f,1.f}){
   const float edge=cx+dir*10*u;
   g.drawLine(cx+dir*3*u,cy,edge,cy,1.4f*u);
   g.drawLine(edge-dir*4*u,cy-4*u,edge,cy,1.4f*u);
   g.drawLine(edge-dir*4*u,cy+4*u,edge,cy,1.4f*u);
  }
  return;
 }
 if(type==static_cast<int>(vc::BlockType::BassParallelDrive)){
  g.drawLine(cx-10*u,cy-5*u,cx+10*u,cy-5*u,1.4f*u);
  juce::Path drive;
  drive.startNewSubPath(cx-10*u,cy+8*u);
  drive.lineTo(cx-5*u,cy+8*u);
  drive.lineTo(cx+3*u,cy+1*u);
  drive.lineTo(cx+10*u,cy+1*u);
  g.strokePath(drive,juce::PathStrokeType(1.4f*u));
  return;
 }
 if(type==0){g.drawLine(cx-5*u,cy,cx+5*u,cy,1.2f);g.drawLine(cx,cy-5*u,cx,cy+5*u,1.2f);return;}
 // Render compact effect silhouettes at every grid and sidebar scale.
 if(type==20)type=4;
 if(type==21)type=6;
 if(type>=11&&type<=19){
  const auto stroke=juce::PathStrokeType(1.3f*u);
  if(type==18||type==19){
   p.startNewSubPath(cx-10*u,cy+7*u);
   if(type==19){p.lineTo(cx-5*u,cy-5*u);p.lineTo(cx+5*u,cy-5*u);p.lineTo(cx+10*u,cy+7*u);}
   else{p.lineTo(cx+9*u,cy-8*u);p.lineTo(cx+9*u,cy+7*u);p.closeSubPath();}
  }else if(type==15){
   p.startNewSubPath(cx-10*u,cy+8*u);
   for(int step=0;step<4;++step){auto x=cx+(-10+5*step)*u;auto y=cy+(4-4*step)*u;p.lineTo(x,y);p.lineTo(x+5*u,y);}
  }else{
   const int curves=(type==11||type==12||type==13||type==17)?2:1;
   for(int curve=0;curve<curves;++curve){
    for(int i=0;i<=32;++i){
     const float t=i/32.f;
     const float cycles=type==16?2.5f:type==17?1.f+curve:1.f;
     const float phase=curve*(type==13?3.14159f:type==12?1.57f:.65f);
     const float x=cx+(20*t-10)*u;
     const float y=cy+(type==14?8.f-15.f*std::sin(t*3.14159f):7.f*std::sin(t*6.2831853f*cycles+phase))*u;
     if(i==0)p.startNewSubPath(x,y);else p.lineTo(x,y);
    }
   }
  }
  g.strokePath(p,stroke);return;
 }
 if(type==8||type==static_cast<int>(vc::BlockType::StereoLinkedCompressor)){g.drawLine(cx-10*u,cy+7*u,cx-3*u,cy-6*u,1.5f);g.drawLine(cx-3*u,cy-6*u,cx+10*u,cy-9*u,1.5f);return;}
 if(type==9||type==10){g.drawRoundedRectangle(r.reduced(3*u,1*u),2*u,1.4f);g.drawLine(cx-5*u,cy,cx+5*u,cy,1.2f);g.fillEllipse(cx-2*u,cy+5*u,4*u,4*u);return;}
 if(type==2){g.drawRoundedRectangle(r.reduced(2*u,5*u),1.f,1.4f);g.drawLine(r.getX()+5*u,cy,r.getRight()-5*u,cy,1.2f);return;}
 if(type==3){g.drawEllipse(cx-8*u,cy-8*u,16*u,16*u,1.4f);g.drawEllipse(cx-3*u,cy-3*u,6*u,6*u,1.2f);return;}
 if(type==4){for(int i=0;i<3;++i){auto xx=cx+(i-1)*7*u;auto yy=cy+(i==1?3.f:-3.f)*u;g.drawLine(xx,cy-9*u,xx,cy+9*u,1.2f);g.fillRoundedRectangle(xx-2*u,yy-2*u,4*u,4*u,1.f);}return;}
 if(type==5){for(int wave=0;wave<3;++wave){juce::Path line;for(int i=0;i<=40;++i){float t=i/40.f;float xx=cx-9*u+6*u*t+wave*6*u;float yy=cy+std::sin(t*6.2831853f)*10*u;if(i==0)line.startNewSubPath(xx,yy);else line.lineTo(xx,yy);}g.strokePath(line,juce::PathStrokeType(1.f));}return;}
 if(type==6){p.startNewSubPath(cx-8*u,cy-4*u);p.lineTo(cx+2*u,cy-4*u);p.lineTo(cx+2*u,cy+7*u);p.lineTo(cx-8*u,cy+7*u);p.closeSubPath();p.startNewSubPath(cx-8*u,cy-4*u);p.lineTo(cx-2*u,cy-10*u);p.lineTo(cx+8*u,cy-10*u);p.lineTo(cx+8*u,cy+1*u);p.lineTo(cx+2*u,cy+7*u);p.startNewSubPath(cx+2*u,cy-4*u);p.lineTo(cx+8*u,cy-10*u);g.strokePath(p,juce::PathStrokeType(1.2f));return;}
 p.startNewSubPath(r.getX(),cy);
 for(int i=1;i<=40;++i){float t=i/40.f;float yy=type==1?(t<.45f?-.55f:.55f):std::sin(t*6.2831853f*(type==7?1.f:2.f))*.7f;p.lineTo(r.getX()+t*r.getWidth(),cy+yy*r.getHeight()*.45f);}
 g.strokePath(p,juce::PathStrokeType(1.5f));
}
namespace {
class GridRemoveBadge final : public juce::Button {
public:
 GridRemoveBadge():juce::Button("Remove selected block"){setComponentID("remove-block-badge");setTooltip("Remove this block");}
 void paintButton(juce::Graphics& g,bool over,bool down) override {
  auto r=getLocalBounds().toFloat().reduced(1.f);
  g.setColour(over||down?juce::Colours::white:findColour(juce::TextButton::buttonColourId));
  g.fillEllipse(r);
  auto cross=r.reduced(r.getWidth()*.32f);
  g.setColour(juce::Colours::black);
  g.drawLine(cross.getX(),cross.getY(),cross.getRight(),cross.getBottom(),1.5f);
  g.drawLine(cross.getRight(),cross.getY(),cross.getX(),cross.getBottom(),1.5f);
  if(hasKeyboardFocus(false)){g.setColour(juce::Colours::white);g.drawEllipse(r,2.f);}
 }
};
}
juce::Rectangle<float> CortexBlockButton::tileBounds() const {
 const auto bounds=getLocalBounds().toFloat();
 const float side=juce::jmin(iconSize,bounds.getWidth()-12.f);
 return juce::Rectangle<float>(side,side).withCentre({bounds.getCentreX(),iconCentre});
}
void CortexBlockButton::resized(){
 if(!removeBadge)return;
 auto tile=tileBounds();
 int side=getHeight()>100?20:14;
 removeBadge->setBounds(juce::Rectangle<int>(side,side).withCentre({juce::roundToInt(tile.getRight()-2),juce::jmax(side/2,juce::roundToInt(tile.getY()+2))}));
}
void CortexBlockButton::paintButton(juce::Graphics& g,bool over,bool){
 const auto bounds=getLocalBounds().toFloat();const auto colour=colourFor(type);
 if(rail){
  if(selected){g.setColour(mint);g.fillRect(0,12,2,getHeight()-24);}
  drawIcon(g,{bounds.getCentreX()-12,bounds.getCentreY()-12,24,24},type,selected?juce::Colours::white:juce::Colour(0xff66696b));return;
 }
 if(type==0&&!selected&&!over)return;
 const auto box=tileBounds();
 const float side=box.getWidth(),corner=side*.22f;
 const auto accent=blockEnabled?colour:colour.withAlpha(.35f);
 g.setColour(over?juce::Colour(0xff303031):juce::Colour(0xff212123));
 g.fillRoundedRectangle(box,corner);
 g.setColour(accent);
 g.drawRoundedRectangle(box,corner,selected?side*.075f:side*.035f);
 drawIcon(g,box.reduced(side*.19f),type,blockEnabled?juce::Colours::white:muted);
 if(hasKeyboardFocus(false)){g.setColour(mint.withAlpha(.7f));g.drawRoundedRectangle(box.expanded(2),corner+2,1.f);}
 if(type){
  const int y=static_cast<int>(std::ceil(box.getBottom()))+3;
  const juce::Rectangle<int> label(3,y,getWidth()-6,30);
  g.setFont(juce::Font(juce::FontOptions(14.f,juce::Font::bold)));
  g.setColour(blockEnabled?juce::Colours::white:muted);
  g.drawFittedText(nameFor(type),label,juce::Justification::centred,2,.85f);
  if(!blockEnabled)drawCaption(g,inactiveCaption(),{2,label.getBottom(),getWidth()-4,13},10.f,muted,juce::Justification::centred);
 }
}
VirtualCortexEditor::VirtualCortexEditor(VirtualCortexProcessor& p):AudioProcessorEditor(&p),processor(p){
 setLookAndFeel(&look);
 const std::array<const char*,111> ids={"gate","drive","tone","level","cab","delayTime","delayFeedback","delayMix","reverbMix","ampBias","inputHP","cabCut","tremRate","tremDepth","outputTrim","eqLow","eqMid","eqHigh","sdTimeL","sdTimeR","sdFeedback","sdCross","sdLowCut","sdHighCut","sdMix","sdModRate","sdModDepth","sdDucking","sdDuckRelease","sdWidth","sdWetLevel","sdGlide","sdBpm","sdBeatsL","sdBeatsR","sdFilterMix","srDecay","srSize","srPreDelay","srDiffusion","srEarly","srMix","srLowDecay","srHighDecay","srLowFreq","srHighFreq","srModRate","srModDepth","srWidth","srDucking","srRelease","srWetLevel","srInputHP","srInputLP","sdDiffusion","mh1Time","mh1Level","mh1Pan","mh1Feedback","mh2Time","mh2Level","mh2Pan","mh2Feedback","mh3Time","mh3Level","mh3Pan","mh3Feedback","mh4Time","mh4Level","mh4Pan","mh4Feedback","mhMix","ieTime","ieFeedback","ieA","ieB","ieStep","ieCutoff","ieMix","llLevel","llRate","llCutoff","syMix","syTranspose","syDetune","syCutoff","syResonance","syAttack","syRelease","syGlide","syWave","syGate","scBits","scRate","scCutoff","scStepMs","scDepth","scMix","scMode","scStutterMs","scStutter","scStep1","scStep2","scStep3","scStep4","scStep5","scStep6","ieBpm","ieBeats","scBpm","scBeats"};
 const std::array<const char*,111> labels={"THRESHOLD","DRIVE","TONE","LEVEL","CAB MIX","TIME","FEEDBACK","MIX","MIX","BIAS","INPUT HIGH PASS","LOW PASS","RATE","DEPTH","OUTPUT TRIM","BASS","MID","TREBLE","LEFT TIME","RIGHT TIME","FEEDBACK","CROSS FEEDBACK","LOOP HIGH PASS","LOOP LOW PASS","MIX","MOD RATE","MOD DEPTH","DUCKING","DUCK RELEASE","WIDTH","WET LEVEL","GLIDE TIME","MANUAL TEMPO","LEFT BEATS","RIGHT BEATS","LOOP FILTER MIX","DECAY","SIZE","PRE DELAY","DIFFUSION","EARLY BALANCE","MIX","LOW DECAY RATIO","HIGH DECAY RATIO","LOW CROSSOVER","HIGH CROSSOVER","MOD RATE","MOD DEPTH","WIDTH","DUCKING","DUCK RELEASE","WET LEVEL","INPUT HIGH PASS","INPUT LOW PASS","LOOP DIFFUSION","TIME","LEVEL","PAN","FEEDBACK","TIME","LEVEL","PAN","FEEDBACK","TIME","LEVEL","PAN","FEEDBACK","TIME","LEVEL","PAN","FEEDBACK","MIX","TIME","FEEDBACK","INTERVAL A","INTERVAL B","STEP TIME","LOW PASS","MIX","LOOP LEVEL","SPEED","LOW PASS","MIX","TRANSPOSE","DETUNE","FILTER","RESONANCE","ATTACK","RELEASE","GLIDE","WAVE","TRACKING GATE","BITS","SAMPLE RATE","LOW PASS","STEP TIME","SEQ DEPTH","MIX","SEQ TARGET","STUTTER TIME","STUTTER MIX","STEP 1","STEP 2","STEP 3","STEP 4","STEP 5","STEP 6","MANUAL TEMPO","STEP BEATS","MANUAL TEMPO","STEP BEATS"};
 for(size_t i=0;i<knobs.size();++i){auto& k=knobs[i];k.label=labels[i];k.slider.setComponentID(ids[i]);if(i==18||i==19)k.slider.setTooltip("Manual milliseconds; Tempo Sync uses beats on Dynamics / Tempo.");if(i==21)k.slider.setTooltip("Manual cross-feedback; Ping Pong forces full cross-feedback.");k.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);k.slider.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);addChildComponent(k.slider);k.attachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters,ids[i],k.slider);
  k.slider.valueFromTextFunction=[i](const juce::String& text){double v=text.getDoubleValue();if(i>=82)return (i==82||i==96||i==97||i==100)?v/100.:v;if(i>=72)return (i==73||i==78||i==79)?v/100.:v;if(i>=55)return ((i-55)%4==0&&i<71)?v:v/100.;if(i==54)return v/100.;if(i>=36)return (i==37||i==39||i==40||i==41||i==48||i==49)?v/100.:v;if(i>=18)return (i==20||i==21||i==24||i==27||i==29||i==35)?v/100.:v;return (i==0||i>=15||i==5||i==10||i==11||i==12||i==9)?v:v/100.;};
  k.slider.textFromValueFunction=[i](double v){if(i>=107)return juce::String(v,i==107||i==109?1:3)+(i==107||i==109?" BPM":" beats");if(i>=82){if(i==82||i==96||i==97||i==100)return juce::String(v*100,1)+" %";if(i==83)return juce::String(v,0)+" st";if(i==84)return juce::String(v,1)+" ct";if(i==85||i==93||i==94)return juce::String(v,0)+" Hz";if(i==87||i==88||i==89||i==95||i==99)return juce::String(v,0)+" ms";if(i==91)return juce::String(v,0)+" dB";if(i==98)return juce::String(v,0)+(v<.5?" Rate":v<1.5?" Filter":" Bits");if(i==90)return juce::String(v,1)+" wave";return juce::String(v,2);}if(i>=72){if(i==73||i==78||i==79)return juce::String(v*100,1)+" %";if(i==74||i==75)return juce::String(v,1)+" st";if(i==80)return juce::String(v,2)+" x";return juce::String(v,1)+(i==72||i==76?" ms":" Hz");}if(i>=55)return ((i-55)%4==0&&i<71)?juce::String(v,1)+" ms":juce::String(v*100,1)+" %";if(i==54)return juce::String(v*100,1)+" %";if(i>=36){if(i==37||i==39||i==40||i==41||i==48||i==49)return juce::String(v*100,1)+" %";if(i==38||i==47||i==50)return juce::String(v,1)+" ms";if(i==44||i==45||i==46||i==52||i==53)return juce::String(v,1)+" Hz";if(i==51)return juce::String(v,1)+" dB";if(i==36)return juce::String(v,2)+" s";return juce::String(v,2)+" x";}if(i>=18){if(i==20||i==21||i==24||i==27||i==29||i==35)return juce::String(v*100,1)+" %";if(i==18||i==19||i==26||i==28||i==31)return juce::String(v,1)+" ms";if(i==22||i==23||i==25)return juce::String(v,1)+" Hz";if(i==30)return juce::String(v,1)+" dB";if(i==32)return juce::String(v,1)+" BPM";return juce::String(v,3)+" beats";}if(i==0||i>=15)return juce::String(v,1)+" dB";if(i==5)return juce::String(v,0)+" ms";if(i==10||i==11)return juce::String(v,0)+" Hz";if(i==12)return juce::String(v,2)+" Hz";if(i==9)return juce::String(v,2);return juce::String(v*100,1)+" %";};
  k.value.setComponentID(juce::String(ids[i])+"Value");k.value.setFont(juce::Font(juce::FontOptions(15.f)));k.value.setBorderSize(juce::BorderSize<int>(0));k.value.setColour(juce::Label::textColourId,juce::Colours::white);k.value.setEditable(false,true,false);addChildComponent(k.value);
  k.slider.onValueChange=[this,i]{auto& item=knobs[i];if(!item.value.isBeingEdited())item.value.setText(item.slider.getTextFromValue(item.slider.getValue()),juce::dontSendNotification);};
  k.value.onTextChange=[this,i]{auto& item=knobs[i];item.slider.setValue(item.slider.getValueFromText(item.value.getText()),juce::sendNotificationSync);};
  k.value.setText(k.slider.getTextFromValue(k.slider.getValue()),juce::dontSendNotification);
 }
 const std::array<const char*,27> switchesIds={"gateOn","ampOn","cabOn","delayOn","reverbOn","tremOn","bypass","eqOn","irOn","gridMode","stereoDelayOn","sdPingPong","sdTape","sdSync","stereoReverbOn","srPreGlide","mhOn","ieOn","llOn","llReverse","syOn","syMidi","scOn","ieSync","scSync","scPitch","srDetailRead"};
 const std::array<const char*,27> switchesLabels={"ENABLED","ENABLED","ENABLED","ENABLED","ENABLED","ENABLED","BYPASS","ENABLED","USE IR","GRID ENGINE","ENABLED","PING PONG","TAPE GLIDE","TEMPO SYNC","ENABLED","PRE GLIDE","ENABLED","ENABLED","ENABLED","REVERSE","ENABLED","MIDI NOTES","ENABLED","TEMPO SYNC","TEMPO SYNC","PITCH SEQUENCE","TAIL DETAIL"};
 for(size_t i=0;i<switches.size();++i){auto& s=switches[i];s.button.setButtonText(switchesLabels[i]);addChildComponent(s.button);s.attachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters,switchesIds[i],s.button);}
 routingSelector.setComponentID("grid-routing");routingSelector.addItem("Parallel rows",1);routingSelector.addItem("Series rows",2);routingSelector.addItem("Dual mono (grid only)",3);routingSelector.addItem("Custom row mixer",4);routingSelector.setSelectedId(processor.getRoutingMode()+1,juce::dontSendNotification);routingSelector.setTooltip("Dual: left rows 1-2, right rows 3-4. Global input/post effects are bypassed. Enable GRID ENGINE.");routingSelector.onChange=[this]{processor.setRoutingMode(routingSelector.getSelectedId()-1);if(routingSelector.getSelectedId()==4){routingPanel.refresh();routingPanel.setVisible(true);routingPanel.toFront(false);}repaint();};addAndMakeVisible(routingSelector);
 presetBox.addItem("Clean ambience",2);presetBox.addItem("Crunch rhythm",3);presetBox.addItem("Lead delay",4);
 presetBox.addItem("Shred Lead",5);presetBox.setComponentID("factory-preset");
 presetBox.setTextWhenNothingSelected("1A Virtual Cortex MAIN");presetBox.onChange=[this]{applyPreset(presetBox.getSelectedId());};addAndMakeVisible(presetBox);
 for(auto* b:{&savePresetButton,&loadPresetButton,&addButton,&removeButton,&loadIRButton,&loadGridIRButton,&loadNeuralButton,&clearNeuralButton})addAndMakeVisible(*b);
 for(auto* l:{&irName,&gridIRName,&neuralName,&statusLabel}){l->setColour(juce::Label::textColourId,muted);l->setFont(juce::Font(juce::FontOptions(11.f)));addAndMakeVisible(*l);}
 for(int i=0;i<16;++i){auto& b=browserButtons[(size_t)i];b.rail=true;b.type=i==15?22:i+1;b.setTooltip(CortexBlockButton::nameFor(b.type));b.onClick=[this,i]{browserType=browserButtons[(size_t)i].type;variant=0;masterPage=(i==15);lastView=-1;updateView();};addAndMakeVisible(b);}
 parallelButton.setComponentID("add-parallel-effect");
 parallelButton.setTooltip("Choose a grid device above. In Custom row mixer, select a source block to split after.");
 parallelButton.onClick=[this]{showParallelEffectsMenu();};
 addAndMakeVisible(parallelButton);
 addButton.onClick=[this]{insertBlock(browserType);};removeButton.setButtonText("");removeButton.setComponentID("edit-menu");removeButton.setTooltip("Selected block options");
 removeButton.onClick=[this]{juce::PopupMenu menu;menu.addItem(1,"Remove selected block");menu.addItem(2,"Toggle selected block bypass");auto safe=juce::Component::SafePointer<VirtualCortexEditor>(this);menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&removeButton),[safe](int item){if(!safe)return;if(item==1)safe->insertBlock(0);if(item==2)safe->toggleSelectedSlot();});};
 slotEnabled.onClick=[this]{toggleSelectedSlot();};addAndMakeVisible(slotEnabled);
 repeatFxButton.setComponentID("repeat-fx");repeatFxButton.setTooltip("Filter the repeat return path; dry input and first repeat stay unfiltered. Grid Delay only.");repeatFxButton.onClick=[this]{auto p=processor.getGridSlotParameters((size_t)selectedRow,(size_t)selectedColumn);p.repeatFx=repeatFxButton.getToggleState();processor.setGridSlotParameters((size_t)selectedRow,(size_t)selectedColumn,p);lastView=-1;updateView();};addChildComponent(repeatFxButton);
 detailedModulationButton.setComponentID("detail-modulation");
 detailedModulationButton.setTooltip("Use cubic interpolation for a brighter fractional delay read. Chorus, Flanger and Vibrato.");
 detailedModulationButton.onClick=[this]{
  auto p=processor.getGridSlotParameters(selectedRow,selectedColumn);
  p.detailedModulation=detailedModulationButton.getToggleState();
  processor.setGridSlotParameters(selectedRow,selectedColumn,p);
 };
 addChildComponent(detailedModulationButton);
 adjustableGateButton.setComponentID("adjustable-gate");
 adjustableGateButton.setTooltip("Enable threshold, attack, hold and release for this slot. Switch off for the original gate.");
 adjustableGateButton.onClick=[this]{
  auto p=processor.getGridSlotParameters(selectedRow,selectedColumn);
  p.adjustableGate=adjustableGateButton.getToggleState();
  processor.setGridSlotParameters(selectedRow,selectedColumn,p);
  refreshSlotControls();
 };
 addChildComponent(adjustableGateButton);
 for(int r=0;r<4;++r){auto& lane=laneButtons[(size_t)r];lane.setButtonText("ROW "+juce::String(r+1));lane.setComponentID("lane-"+juce::String(r));lane.setTooltip("Enable parallel row: same input, averaged with other enabled rows in Grid mode");lane.setClickingTogglesState(true);lane.onClick=[this,r]{processor.setGridLaneEnabled((size_t)r,laneButtons[(size_t)r].getToggleState());refreshGridControls();};addAndMakeVisible(lane);
  for(int c=0;c<8;++c){auto& b=gridCells[(size_t)r][(size_t)c];b.setComponentID("grid-"+juce::String(r)+"-"+juce::String(c));b.onClick=[this,r,c]{selectSlot(r,c);};
   b.removeBadge=std::make_unique<GridRemoveBadge>();
   b.addChildComponent(*b.removeBadge);
   b.removeBadge->onClick=[this,r,c]{if(selectedRow==r&&selectedColumn==c)insertBlock(0);};
   b.onGridDrop=[this,r,c](const juce::MouseEvent& e){moveGridSlotToPosition(r,c,e.getEventRelativeTo(this).position);};b.setTooltip("Drag to move; dropping on another block swaps both devices.");addAndMakeVisible(b);}
 }
 for(int i=0;i<6;++i){auto& s=slotSliders[(size_t)i];s.setRange(0.,1.,.001);s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);s.setComponentID("slot-param-"+juce::String(i));s.valueFromTextFunction=[this,i](const juce::String& text){double v=text.getDoubleValue();if(i>=82)return (i==82||i==96||i==97||i==100)?v/100.:v;if(i>=72)return (i==73||i==78||i==79)?v/100.:v;if(i>=55)return ((i-55)%4==0&&i<71)?v:v/100.;
   const int type=currentType();
   if(type==1){
    if(i==0)return (v+80.)/75.;
    const double minimum=i==1?.2:i==2?0.:2.;
    const double span=i==1?49.8:i==2?500.:998.;
    return std::sqrt(juce::jlimit(0.,1.,(v-minimum)/span));
   }
   if(type==2&&processor.isGridNAM(selectedRow,selectedColumn)&&(i==0||i==1))return (v+24.)/48.;
   if(type==5&&processor.getGridSlotParameters((size_t)selectedRow,(size_t)selectedColumn).repeatFx){if(i==0)return (v-20.)/980.;if(i==5)return (v-1000.)/19000.;if(i==4)return v/100.;}
   if(type==31){if(i==2)return (v-.2)/19.8;if(i==0)return (v-.5)/1.5;if(i==4)return v/500.;return v/(i==3?150.:100.);}
   if(type==30){if(i==2||i==4)return (v-1.)/3999.;return v/(i==3?95.:100.);}
   if(type==17){if(i==4)return std::log(juce::jlimit(10.,2000.,v)/10.)/std::log(200.);return v/100.;}
   if(type==18){if(i==0)return (v+60.)/72.;return text.containsIgnoreCase("inv")?1.:0.;}
   if(type==19){if(i==0)return (v-20.)/980.;if(i==2)return (v-1000.)/19000.;return v/100.;}
   if(type==20){if(i==0||i==2||i==3)return (v+12.)/24.;if(i==4)return (v-100.)/3900.;if(i==5)return (v-.3)/3.7;return v/100.;}
   if(type==21){if(i==2)return (v-.2)/7.8;if(i==4)return v/100.;return v/100.;}
   if((type>=11&&type<=13)||type==16){if(i==4)return (v-((type==11||type==16)?.1:.05))/((type==11||type==16)?9.9:4.95);if(i==2)return (type==11||type==16)?(v-5.)/20.:type==12?(v-.2)/5.:(v-150.)/1350.;return v/100.;}
   if(type==14){if(i==4)return (v-2.)/98.;if(i==5)return (v-50.)/950.;if(i==3)return (v-.5)/4.5;return v/100.;}
   if(type==15){if(i==0)return (v-4.)/12.;if(i==2)return (v-1.)/63.;return v/(i==5?200.:100.);}
   if(currentType()==8){if(i==0)return (v+48.)/48.;if(i==3)return (v-1.)/19.;if(i==4)return (v-.1)/99.9;if(i==5)return (v-10.)/990.;if(i==2)return v/24.;return v/100.;}
   if(currentType()==9||currentType()==10){if(i==0)return v/36.;if(i==4)return (v-500.)/9500.;if(i==5)return v/200.;return v/100.;}if(i==2)return (v-20.)/480.;if(i==4)return (v-.1)/9.9;return v/(i==3?90.:100.);};s.textFromValueFunction=[this,i](double v){
   const int type=currentType();
   if(type==1){
    using Params=vc::SlotParameters;
    const float n=static_cast<float>(v);
    if(i==0)return juce::String(Params::gateThresholdDb(n),1)+" dB";
    const float ms=i==1?Params::gateAttackMs(n):i==2?Params::gateHoldMs(n):Params::gateReleaseMs(n);
    return juce::String(ms,1)+" ms";
   }
   if(type==2&&processor.isGridNAM(selectedRow,selectedColumn)&&(i==0||i==1))return juce::String(-24.+48.*v,1)+" dB";
   if(type==5&&processor.getGridSlotParameters((size_t)selectedRow,(size_t)selectedColumn).repeatFx){if(i==0)return juce::String(20.+980.*v,0)+" Hz";if(i==5)return juce::String(1000.+19000.*v,0)+" Hz";if(i==4)return juce::String(v*100.,1)+" %";}
   if(type==31){if(i==2)return juce::String(.2+19.8*v,2)+" s";if(i==0)return juce::String(.5+1.5*v,2)+" x";if(i==4)return juce::String(500*v,1)+" ms";return juce::String(v*(i==3?150.:100.),1)+" %";}
   if(type==30){if(i==2||i==4)return juce::String(1.+3999.*v,1)+" ms";return juce::String(v*(i==3?95.:100.),1)+" %";}
   if(type==17){if(i==4)return juce::String(10.*std::pow(200.,v),1)+" Hz";return juce::String(v*100.,1)+" %";}
   if(type==18){if(i==0)return juce::String(-60.+72.*v,1)+" dB";return juce::String(v>=.5?"Inverted":"Normal");}
   if(type==19){if(i==0)return juce::String(20.+980.*v,0)+" Hz";if(i==2)return juce::String(1000.+19000.*v,0)+" Hz";return juce::String(v*100.,1)+" %";}
   if(type==20){if(i==0||i==2||i==3)return juce::String(-12.+24.*v,1)+" dB";if(i==4)return juce::String(100.+3900.*v,0)+" Hz";if(i==5)return juce::String(.3+3.7*v,2)+" Q";return juce::String(v*100.,1)+" %";}
   if(type==21){if(i==2)return juce::String(.2+7.8*v,2)+" s";if(i==4)return juce::String(v*100.,1)+" ms";return juce::String(v*100.,1)+" %";}
   if((type>=11&&type<=13)||type==16){if(i==4)return juce::String(((type==11||type==16)?.1:.05)+((type==11||type==16)?9.9:4.95)*v,2)+" Hz";if(i==2)return type==13?juce::String(150.+1350.*v,0)+" Hz":juce::String(((type==11||type==16)?5.:.2)+((type==11||type==16)?20.:5.)*v,1)+" ms";return juce::String(v*100.,1)+" %";}
   if(type==14){if(i==4)return juce::String(2.+98.*v,1)+" ms";if(i==5)return juce::String(50.+950.*v,0)+" ms";if(i==3)return juce::String(.5+4.5*v,2)+" Q";return juce::String(v*100.,1)+" %";}
   if(type==15){if(i==0)return juce::String(4+(int)std::round(12.*v))+" bits";if(i==2)return juce::String(1+(int)std::round(63.*v))+" samples";return juce::String(v*(i==5?200.:100.),1)+" %";}
   if(currentType()==8){if(i==0)return juce::String(-48.+48.*v,1)+" dB";if(i==3)return juce::String(1.+19.*v,1)+":1";if(i==4)return juce::String(.1+99.9*v,1)+" ms";if(i==5)return juce::String(10.+990.*v,0)+" ms";if(i==2)return juce::String(24.*v,1)+" dB";return juce::String(v*100.,1)+" %";}
   if(currentType()==9||currentType()==10){if(i==0)return juce::String(v*36.,1)+" dB";if(i==4)return juce::String(500.+9500.*v,0)+" Hz";if(i==5)return juce::String(v*200.,1)+" %";return juce::String(v*100.,1)+" %";}if(i==2)return juce::String(20.+480.*v,0)+" ms";if(i==4)return juce::String(.1+9.9*v,2)+" Hz";return juce::String(v*(i==3?90.:100.),1)+" %";};s.onValueChange=[this]{commitSlotControls();};addChildComponent(s);
  auto& value=slotValues[(size_t)i];value.setFont(juce::Font(juce::FontOptions(15.f)));value.setBorderSize(juce::BorderSize<int>(0));value.setColour(juce::Label::textColourId,juce::Colours::white);value.setEditable(false,true,false);value.onTextChange=[this,i]{slotSliders[(size_t)i].setValue(slotSliders[(size_t)i].getValueFromText(slotValues[(size_t)i].getText()),juce::sendNotificationSync);};addChildComponent(value);}
 loadIRButton.onClick=[this]{irChooser=std::make_unique<juce::FileChooser>("Load cabinet IR",juce::File{},"*.wav;*.aiff;*.aif");auto safe=juce::Component::SafePointer<VirtualCortexEditor>(this);irChooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe](const juce::FileChooser& c){if(safe&&c.getResult().existsAsFile()){safe->statusLabel.setText(safe->processor.loadCabinetIR(c.getResult())?"Cabinet IR loaded":"Could not load IR",juce::dontSendNotification);safe->refreshSlotControls();}});};
 loadGridIRButton.onClick=[this]{const auto r=selectedRow,c=selectedColumn;irChooser=std::make_unique<juce::FileChooser>("Load selected cabinet WAV IR",juce::File{},"*.wav");auto safe=juce::Component::SafePointer<VirtualCortexEditor>(this);irChooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe,r,c](const juce::FileChooser& chooser){if(safe&&chooser.getResult().existsAsFile()){bool ok=safe->processor.loadGridCabinetIR(chooser.getResult(),(size_t)r,(size_t)c);safe->statusLabel.setText(ok?"Slot IR loaded":"IR rejected: WAV, max 4096 taps",juce::dontSendNotification);safe->refreshSlotControls();}});};
 clearNeuralButton.setComponentID("clear-amp-model");clearNeuralButton.onClick=[this]{processor.clearGridNeuralModel(selectedRow,selectedColumn);lastView=-1;updateView();statusLabel.setText("Model removed; original amplifier restored",juce::dontSendNotification);};
 loadNeuralButton.onClick=[this]{const auto r=selectedRow,c=selectedColumn;neuralChooser=std::make_unique<juce::FileChooser>("Load NAM or VCMLP1 amplifier model",juce::File{},"*.nam;*.vcmlp;*.txt");auto safe=juce::Component::SafePointer<VirtualCortexEditor>(this);neuralChooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe,r,c](const juce::FileChooser& chooser){if(safe&&chooser.getResult().existsAsFile()){bool ok=safe->processor.loadGridNeuralModel(chooser.getResult(),(size_t)r,(size_t)c);const auto message=ok?juce::String("Model loaded"):safe->processor.getLastModelError();safe->statusLabel.setText(message,juce::dontSendNotification);safe->statusLabel.setTooltip(message);safe->lastView=-1;safe->updateView();}});};
 savePresetButton.onClick=[this]{presetChooser=std::make_unique<juce::FileChooser>("Save preset",juce::File{},"*.vcpreset");auto safe=juce::Component::SafePointer<VirtualCortexEditor>(this);presetChooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,[safe](const juce::FileChooser& c){if(!safe||c.getResult()==juce::File{})return;juce::MemoryBlock data;safe->processor.getStateInformation(data);bool ok=c.getResult().withFileExtension(".vcpreset").replaceWithData(data.getData(),data.getSize());safe->statusLabel.setText(ok?"Preset saved":"Preset save failed",juce::dontSendNotification);});};
 loadPresetButton.onClick=[this]{presetChooser=std::make_unique<juce::FileChooser>("Open preset",juce::File{},"*.vcpreset");auto safe=juce::Component::SafePointer<VirtualCortexEditor>(this);presetChooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe](const juce::FileChooser& c){if(safe&&c.getResult()!=juce::File{})safe->loadPresetFile(c.getResult());});};
 statusLabel.setComponentID("preset-status");
 savePresetButton.setComponentID("save");loadPresetButton.setComponentID("open");directoryButton.setComponentID("directory");
 for(size_t i=0;i<switches.size();++i)if(i!=8&&i!=9&&i<11){switches[i].button.setComponentID(i==6?"bypass":"power");switches[i].button.setTooltip(i==6?"Global bypass":"Enable selected effect");}
 slotEnabled.setComponentID("power");
 for(int i=0;i<8;++i){auto& b=deviceEntries[(size_t)i];b.setComponentID("device-"+juce::String(i));b.onClick=[this,i]{applyDeviceVariant(i);};addChildComponent(b);
  auto& q=quickSelectors[(size_t)i];q.setComponentID("quick-"+juce::String(i));q.setButtonText(juce::String::charToString((juce::juce_wchar)('A'+i)));q.setTooltip("Scene "+juce::String::charToString((juce::juce_wchar)('A'+i))+": click to recall; Shift-click to store. Empty scenes store on first click.");q.onClick=[this,i]{
   const bool save=juce::ModifierKeys::getCurrentModifiersRealtime().isShiftDown()||!processor.hasScene(i);
   const bool ok=save?processor.storeScene(i):processor.recallScene(i);
   refreshGridControls();refreshSlotControls();lastView=-1;updateView();
   statusLabel.setText(ok?juce::String("Scene ")+juce::String::charToString((juce::juce_wchar)('A'+i))+(save?" stored — save preset to keep changes":" recalled"):"Scene unavailable",juce::dontSendNotification);
  };addAndMakeVisible(q);}
 for(int i=0;i<2;++i){auto& b=bankButtons[(size_t)i];b.setButtonText(i==0?"I":"II");b.onClick=[this,i]{rowBank=i;selectSlot(i*2,selectedColumn);};addAndMakeVisible(b);}
 previousPreset.onClick=[this]{
  const int index=presetBox.getSelectedItemIndex();
  presetBox.setSelectedItemIndex(index<=0?presetBox.getNumItems()-1:index-1);
 };
 nextPreset.onClick=[this]{
  const int index=presetBox.getSelectedItemIndex();
  presetBox.setSelectedItemIndex((index+1)%presetBox.getNumItems());
 };
 directoryButton.onClick=[this]{loadPresetButton.triggerClick();};headerStompButton.onClick=[this]{processor.parameters.getParameter("gridMode")->setValueNotifyingHost(1.f);lastView=-1;updateView();};
 ioButton.onClick=[this]{statusLabel.setText("I/O: "+juce::String(processor.getTotalNumInputChannels())+" inputs / "+juce::String(processor.getTotalNumOutputChannels())+" outputs. Standalone driver settings are in the application's Audio Settings menu.",juce::dontSendNotification);};
 headerStompButton.setComponentID("pedal");headerStompButton.setTooltip("Stomp mode / enable Grid engine");
 for(auto* b:{&headerStompButton,&previousPreset,&nextPreset,&directoryButton,&ioButton})addAndMakeVisible(*b);
 editorsButton.setComponentID("editors-toggle");editorsButton.onClick=[this]{setEditorsVisible(!editorsVisible);};addAndMakeVisible(editorsButton);
 trackingPageButton.setComponentID("tracking-page");trackingPageButton.onClick=[this]{trackingPage=1-trackingPage;lastView=-1;updateView();};addAndMakeVisible(trackingPageButton);
 addChildComponent(advancedEditor);
 categoryBox.setComponentID("device-category");for(int type=1;type<=vc::lastAdvanced;++type)categoryBox.addItem(CortexBlockButton::nameFor(type),type);categoryBox.setSelectedId(browserType,juce::dontSendNotification);categoryBox.onChange=[this]{browserType=categoryBox.getSelectedId();variant=0;masterPage=browserType>=22;lastView=-1;updateView();};addAndMakeVisible(categoryBox);
 for(int i=0;i<4;++i){auto& b=echoPages[i];b.setButtonText("HEAD "+juce::String(i+1));b.setComponentID("echo-head-"+juce::String(i));b.onClick=[this,i]{echoPage=i;lastView=-1;updateView();};addChildComponent(b);}
 const char* loopNames[]={"REC / DUB","STOP","PLAY","UNDO","REDO","CLEAR"};const unsigned commands[]={1,2,4,8,16,32};for(int i=0;i<6;++i){auto& b=loopButtons[i];b.setButtonText(loopNames[i]);b.setComponentID("loop-command-"+juce::String(i));const auto command=commands[i];b.onClick=[this,command]{if(command==1||command==4)processor.parameters.getParameter("llOn")->setValueNotifyingHost(1.f);processor.loopCommand(command);};addChildComponent(b);}
 const char* reverbNames[]={"SPACE","TONE / MOD","OUTPUT / DYNAMICS"};for(int i=0;i<3;++i){auto& button=reverbPages[(std::size_t)i];button.setButtonText(reverbNames[i]);button.setComponentID("stereo-page-reverb-"+juce::String(i));button.onClick=[this,i]{reverbPage=i;lastView=-1;updateView();};addChildComponent(button);}
 const char* pageNames[]={"MAIN","TONE / MOD","DYNAMICS / TEMPO"};for(int i=0;i<3;++i){auto& button=stereoPages[(std::size_t)i];button.setButtonText(pageNames[i]);button.setComponentID("stereo-page-"+juce::String(i));button.onClick=[this,i]{stereoPage=i;lastView=-1;updateView();};addChildComponent(button);}
 fullScreenButton.setComponentID("fullscreen-toggle");
 fullScreenButton.setTooltip("Full screen: F11. Exit: Esc or F11.");
 fullScreenButton.onClick=[this]{setFullScreenMode(!isFullScreenMode());};
 addChildComponent(fullScreenButton);
 fullScreenButton.setVisible(processor.wrapperType==juce::AudioProcessor::wrapperType_Standalone);
 catalogButton.setComponentID("catalog-toggle");catalogButton.setTooltip("Browse playable originals and the complete reference device inventory");
 catalogButton.onClick=[this]{catalogPanel.setVisible(!catalogPanel.isVisible());if(catalogPanel.isVisible())catalogPanel.toFront(false);};
 addAndMakeVisible(catalogButton);addChildComponent(catalogPanel);addChildComponent(routingPanel);routingPanel.onChange=[this]{routingSelector.setSelectedId(processor.getRoutingMode()+1,juce::dontSendNotification);refreshGridControls();repaint();};
 for(int r=0;r<4;++r){auto& b=routeButtons[r];b.setButtonText("ROUTE");b.setComponentID("row-route-"+juce::String(r));b.setTooltip("Open custom row sources, output mix, level and balance");b.onClick=[this]{routingPanel.refresh();routingPanel.setVisible(true);routingPanel.toFront(false);};addAndMakeVisible(b);}
 catalogPanel.onChooseOriginal=[this](int type){
  if(type<=21||vc::isAdvanced(type)){if(!insertBlock(type))return;}
  else {browserType=type;masterPage=true;lastView=-1;updateView();}
  setEditorsVisible(true);catalogPanel.setVisible(false);
 };
 setWantsKeyboardFocus(true);
 setResizable(true,true);setResizeLimits(800,584,7680,4320);
 int width=1536,height=864;if(auto* display=juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()){height=juce::jlimit(584,864,display->userArea.getHeight()-100);width=(int)std::round(height*16./9.);if(width>display->userArea.getWidth()-60){width=juce::jmax(800,display->userArea.getWidth()-60);height=(int)std::round(width*9./16.);}}
 setSize(width,height);refreshSlotControls();updateView();startTimerHz(12);
}
VirtualCortexEditor::~VirtualCortexEditor(){stopTimer();setLookAndFeel(nullptr);}
bool VirtualCortexEditor::isFullScreenMode() const {
 if(processor.wrapperType!=juce::AudioProcessor::wrapperType_Standalone)return false;
 if(auto* window=dynamic_cast<juce::ResizableWindow*>(getTopLevelComponent()))return window->isFullScreen();
 return false;
}
bool VirtualCortexEditor::setFullScreenMode(bool enabled){
 if(processor.wrapperType!=juce::AudioProcessor::wrapperType_Standalone)return false;
 auto* window=dynamic_cast<juce::ResizableWindow*>(getTopLevelComponent());
 if(window==nullptr)return false;
 if(enabled==window->isFullScreen())return true;
 if(enabled)windowedBounds=window->getBounds();
 window->setFullScreen(enabled);
 if(!enabled&&!windowedBounds.isEmpty())window->setBounds(windowedBounds);
 fullScreenButton.setButtonText(enabled?"EXIT FULL SCREEN":"FULL SCREEN");
 return true;
}
bool VirtualCortexEditor::keyPressed(const juce::KeyPress& key){
 if(key.getKeyCode()==juce::KeyPress::escapeKey&&routingPanel.isVisible()){routingPanel.setVisible(false);return true;}
 if(key.getKeyCode()==juce::KeyPress::escapeKey&&catalogPanel.isVisible()){catalogPanel.setVisible(false);return true;}
 if(key.getKeyCode()==juce::KeyPress::F11Key)return setFullScreenMode(!isFullScreenMode());
 if(key.getKeyCode()==juce::KeyPress::escapeKey&&isFullScreenMode())return setFullScreenMode(false);
 return false;
}
bool VirtualCortexEditor::gridMode() const{return processor.parameters.getRawParameterValue("gridMode")->load()>.5f;}
int VirtualCortexEditor::currentType() const{if(masterPage)return browserType;if(!gridMode())return browserType;const auto grid=processor.getEditableGrid();return (int)grid.get((size_t)selectedRow,(size_t)selectedColumn)->type;}
std::vector<int> VirtualCortexEditor::visibleKnobs() const{
 switch(currentType()){case 28:return trackingPage?std::vector<int>{87,88,89}:std::vector<int>{82,83,84,85,86,90,91};case 29:return trackingPage?std::vector<int>{99,100,101,102,103,104,105,106}:std::vector<int>{92,93,94,95,96,97,98,109,110};case 26:return {72,73,74,75,76,77,78,107,108};case 27:return {79,80,81};case 25:return {55+echoPage*4,56+echoPage*4,57+echoPage*4,58+echoPage*4,71};case 1:return {0,10};case 2:return {1,2,9,3};case 3:return {4,11};case 4:return {15,16,17};case 5:return {5,6,7};case 6:return {8};case 7:return {12,13};case 22:return {14};case 23:if(stereoPage==0)return {18,19,20,21,24,29};if(stereoPage==1)return {22,23,35,25,26,31,54};return {27,28,30,32,33,34};case 24:if(reverbPage==0)return {36,37,38,39,40,41};if(reverbPage==1)return {42,43,44,45,46,47};return {48,49,50,51,52,53};default:return {};}
}
std::vector<int> VirtualCortexEditor::visibleSlotControls() const{
 switch(currentType()){case 1:return {0,1,2,3};case 30:case 31:case 32:case 33:case 34:case 35:case 36:return {};case 2:return processor.isGridNAM(selectedRow,selectedColumn)?std::vector<int>{0,1}:std::vector<int>{0};case 5:if(processor.getGridSlotParameters((size_t)selectedRow,(size_t)selectedColumn).repeatFx)return {2,3,1,0,5,4};return {1,2,3};case 6:return {1};case 7:return {4,5};case 8:return {0,3,4,5,2,1};case 9:case 10:return {0,4,5,1};case 11:case 12:case 13:return {4,5,2,3,1};case 14:return {0,2,3,4,5,1};case 15:return {0,2,5,1};case 16:return {4,5,2,1};case 17:return {4,5,1};case 18:return {0,3};case 19:return {0,2,1};case 20:return {0,2,3,4,5,1};case 21:return {2,3,4,5,1};default:return {};}
}
void VirtualCortexEditor::selectSlot(int row,int col){if(!vc::SignalGrid::valid((size_t)row,(size_t)col))return;selectedWireSource=selectedWireDestination=-1;selectedRow=row;selectedColumn=col;rowBank=row/2;masterPage=false;repaint();const auto grid=processor.getEditableGrid();const int type=(int)grid.get((size_t)row,(size_t)col)->type;if(type)browserType=type;lastView=-1;refreshSlotControls();updateView();}
bool VirtualCortexEditor::insertBlock(int type){if(type<0||(type>21&&!vc::isAdvanced(type)))return false;bool ok=processor.setGridBlock((size_t)selectedRow,(size_t)selectedColumn,{(vc::BlockType)type,true});masterPage=false;if(type)browserType=type;lastView=-1;updateView();statusLabel.setText(gridMode()?"Block updated":"Block updated. Enable GRID ENGINE to hear the grid.",juce::dontSendNotification);return ok;}
void VirtualCortexEditor::showParallelEffectsMenu(){
 const int type=browserType,mode=processor.getRoutingMode();
 const int source=selectedRow,column=selectedColumn;
 const auto revision=processor.routingRevision();
 const auto recall=processor.stateRecallRevision();
 juce::String message;
 if(mode!=0&&mode!=3)message="Use Parallel rows or Custom row mixer to add a branch.";
 else if(type<=0||type>vc::lastAdvanced||!vc::SignalGrid::validType(static_cast<vc::BlockType>(type)))
  message="Choose a grid device in the directory first.";
 const auto grid=processor.getEditableGrid();
 const auto sourceSlot=*grid.get(source,column);
 const auto rows=message.isEmpty()?processor.availableParallelRows(source,column,mode):0u;
 if(rows==0){
  if(message.isEmpty())message=mode==0?"No unused, disabled row.":"Select a source block with an unused row below it.";
  statusLabel.setText(message,juce::dontSendNotification);
  return;
 }
 juce::PopupMenu menu;
 menu.addSectionHeader(CortexBlockButton::nameFor(type));
 const auto feed=mode==0?juce::String("Grid input")
     :"After row "+juce::String(source+1)+" "+juce::String::charToString('A'+column)
        +" "+CortexBlockButton::nameFor(static_cast<int>(sourceSlot.type));
 for(int row=0;row<4;++row)
  if(rows&(1u<<row))menu.addItem(row+1,feed+"  >  Row "+juce::String(row+1)+" A");
 auto safe=juce::Component::SafePointer<VirtualCortexEditor>(this);
 menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&parallelButton),
                    [safe,source,column,type,mode,revision,recall,sourceSlot](int result){
  if(safe&&result>0)safe->insertParallelEffect(source,column,result-1,type,mode,revision,recall,sourceSlot);
 });
}

bool VirtualCortexEditor::insertParallelEffect(int source,int column,int destination,int type,int mode,
                                               unsigned routingRevision,std::uint64_t recallRevision,vc::BlockSlot sourceSlot){
 if(type<=0||type>vc::lastAdvanced||
    !processor.addParallelEffect(source,column,destination,static_cast<vc::BlockType>(type),
                                 mode,routingRevision,recallRevision,sourceSlot)){
  statusLabel.setText("Could not add the branch. Check the selected device and available rows.",juce::dontSendNotification);
  return false;
 }
 processor.parameters.getParameter("gridMode")->setValueNotifyingHost(1.f);
 selectSlot(destination,0);
 setEditorsVisible(true);
 statusLabel.setText("Parallel effect added to row "+juce::String(destination+1)+".",juce::dontSendNotification);
 return true;
}

bool VirtualCortexEditor::toggleSelectedSlot(){const auto grid=processor.getEditableGrid();const auto slot=*grid.get((size_t)selectedRow,(size_t)selectedColumn);if(slot.type==vc::BlockType::Empty)return false;bool ok=processor.setGridBlock((size_t)selectedRow,(size_t)selectedColumn,{slot.type,!slot.enabled});refreshGridControls();return ok;}
void VirtualCortexEditor::refreshGridControls(){
 const auto recall=processor.stateRecallRevision();
 if(recall!=observedStateRecall){observedStateRecall=recall;selectedWireSource=selectedWireDestination=-1;repaint();}
 const auto routes=processor.getRowRouting();const bool custom=processor.getRoutingMode()==3;
 if(selectedWireSource>=0&&selectedWireDestination>=0){
  const auto& selectedRoute=routes.rows[(std::size_t)selectedWireDestination];
  if(!custom||!(selectedRoute.sources&(2u<<selectedWireSource))||selectedRoute.sourceTaps[(std::size_t)selectedWireSource]!=selectedWireTap||selectedRoute.entryColumn!=selectedWireEntry){selectedWireSource=selectedWireDestination=-1;repaint();}
 }
 for(int r=0;r<4;++r){routeButtons[r].setButtonText(custom?(routes.rows[r].output?"OUT":"BUS"):"ROUTE");routeButtons[r].setToggleState(gridMode()&&processor.isGridLaneEnabled(r)&&custom&&routes.rows[r].output,juce::dontSendNotification);}const auto grid=processor.getEditableGrid();for(int r=0;r<4;++r){laneButtons[(size_t)r].setToggleState(processor.isGridLaneEnabled((size_t)r),juce::dontSendNotification);for(int c=0;c<8;++c){const auto slot=*grid.get((size_t)r,(size_t)c);auto& b=gridCells[(size_t)r][(size_t)c];b.type=(int)slot.type;b.gridEngineOff=!gridMode();b.routingSkipped=custom&&c<routes.rows[r].entryColumn;b.blockEnabled=gridMode()&&slot.enabled&&processor.isGridLaneEnabled((size_t)r)&&!b.routingSkipped;b.selected=r==selectedRow&&c==selectedColumn;b.removeBadge->setVisible(b.selected&&b.type!=0);b.removeBadge->setColour(juce::TextButton::buttonColourId,CortexBlockButton::colourFor(b.type).brighter(.4f));b.caption=juce::String::charToString((juce::juce_wchar)('A'+c));const auto description="Row "+juce::String(r+1)+", slot "+b.caption+": "+CortexBlockButton::nameFor((int)slot.type)+(!gridMode()?" (grid engine off)":b.routingSkipped?" (skipped by routing)":b.blockEnabled?"":" (bypassed)");b.setName(description);b.setTooltip(description+". Drag to move; select to edit.");b.repaint();}}
 for(int c=0;c<8;++c)quickSelectors[(size_t)c].setToggleState(c==processor.selectedScene(),juce::dontSendNotification);
 slotEnabled.setToggleState(grid.get((size_t)selectedRow,(size_t)selectedColumn)->enabled,juce::dontSendNotification);
}
void VirtualCortexEditor::refreshSlotControls(){const auto p=processor.getGridSlotParameters((size_t)selectedRow,(size_t)selectedColumn);adjustableGateButton.setToggleState(p.adjustableGate,juce::dontSendNotification);
 const bool editable=currentType()!=1||p.adjustableGate;
 for(size_t i=0;i<4;++i){slotSliders[i].setEnabled(editable);slotValues[i].setEnabled(editable);}
 repeatFxButton.setToggleState(p.repeatFx,juce::dontSendNotification);detailedModulationButton.setToggleState(p.detailedModulation,juce::dontSendNotification);const float values[]={p.drive,p.mix,p.time,p.feedback,p.rate,p.depth};for(int i=0;i<6;++i)if(!slotSliders[(size_t)i].isMouseButtonDown())slotSliders[(size_t)i].setValue(values[i],juce::dontSendNotification);irName.setText(processor.getCabinetIRName(),juce::dontSendNotification);gridIRName.setText(processor.getGridCabinetIRName((size_t)selectedRow,(size_t)selectedColumn),juce::dontSendNotification);neuralName.setText(processor.getGridNeuralModelName((size_t)selectedRow,(size_t)selectedColumn),juce::dontSendNotification);
 neuralName.setTooltip(neuralName.getText());
 for(auto& k:knobs)if(!k.value.isBeingEdited())k.value.setText(k.slider.getTextFromValue(k.slider.getValue()),juce::dontSendNotification);
 for(size_t i=0;i<6;++i)if(!slotValues[i].isBeingEdited())slotValues[i].setText(slotSliders[i].getTextFromValue(slotSliders[i].getValue()),juce::dontSendNotification);
}
void VirtualCortexEditor::commitSlotControls(){auto p=processor.getGridSlotParameters((size_t)selectedRow,(size_t)selectedColumn);p.drive=(float)slotSliders[0].getValue();p.mix=(float)slotSliders[1].getValue();p.time=(float)slotSliders[2].getValue();p.feedback=(float)slotSliders[3].getValue();p.rate=(float)slotSliders[4].getValue();p.depth=(float)slotSliders[5].getValue();processor.setGridSlotParameters((size_t)selectedRow,(size_t)selectedColumn,p);}
void VirtualCortexEditor::timerCallback(){if(routingPanel.isVisible())routingPanel.refresh();advancedEditor.refresh();routingSelector.setSelectedId(processor.getRoutingMode()+1,juce::dontSendNotification);updateView();refreshSlotControls();if(currentType()==27){const auto state=processor.loopStatus();loopButtons[0].setButtonText((state&256)?"END RECORD":"REC / DUB");statusLabel.setText(juce::String((state&256)?"Recording":(state&512)?"Playing":"Stopped")+" | Layers "+juce::String((int)(state&255))+" / 8 | 16-second maximum | Session-only audio",juce::dontSendNotification);}}
void VirtualCortexEditor::updateView(){refreshGridControls();const int type=currentType();advancedEditor.select(selectedRow,selectedColumn,type);advancedEditor.setVisible(editorsVisible&&gridMode()&&!masterPage&&vc::isAdvanced(type));const bool gm=gridMode(),sync=processor.parameters.getRawParameterValue("sdSync")->load()>.5f,ping=processor.parameters.getRawParameterValue("sdPingPong")->load()>.5f; const bool intervalSync=processor.parameters.getRawParameterValue("ieSync")->load()>.5f,crusherSync=processor.parameters.getRawParameterValue("scSync")->load()>.5f;const bool hasNam=type==2&&processor.isGridNAM(selectedRow,selectedColumn);
 const bool repeatFx=gm&&!masterPage&&type==5&&processor.getGridSlotParameters(selectedRow,selectedColumn).repeatFx;
 if(repeatFx==lastRepeatFx&&hasNam==lastNam&&type==lastView&&intervalSync==lastIntervalSync&&crusherSync==lastCrusherSync&&gm==lastGridMode&&sync==lastStereoSync&&ping==lastStereoPing)return;
 lastRepeatFx=repeatFx;lastNam=hasNam;lastIntervalSync=intervalSync;lastCrusherSync=crusherSync;lastStereoSync=sync;lastStereoPing=ping;if(gm!=lastGridMode)statusLabel.setText({},juce::dontSendNotification);lastView=type;lastGridMode=gm;for(auto& k:knobs){k.slider.setVisible(false);k.value.setVisible(false);}for(auto& s:slotSliders)s.setVisible(false);for(auto& value:slotValues)value.setVisible(false);for(auto& s:switches)s.button.setVisible(false);
 switches[6].button.setVisible(true);switches[9].button.setVisible(true);
 slotLabels={"DRIVE","MIX","TIME","FEEDBACK","RATE","DEPTH"};
 if(type==2&&processor.isGridNAM(selectedRow,selectedColumn)){slotLabels[0]="NAM INPUT GAIN";slotLabels[1]="NAM OUTPUT GAIN";}
 if(type==31)slotLabels={"SIZE","MIX","DECAY","WIDTH","PRE DELAY","DIFFUSION"};
 if(type==30)slotLabels={"DIFFUSION","MIX","LEFT TIME","FEEDBACK","RIGHT TIME","CROSS FEEDBACK"};
 if(type==1)slotLabels={"THRESHOLD","ATTACK","HOLD","RELEASE","",""};
 if(type==8)slotLabels={"THRESHOLD","MIX","MAKEUP","RATIO","ATTACK","RELEASE"};
 if(type==9||type==10)slotLabels={"DRIVE","MIX","TIME","FEEDBACK","TONE","LEVEL"};
 if(type>=11&&type<=13)slotLabels={"DRIVE","MIX",type==13?"CENTER":"BASE DELAY","FEEDBACK","RATE","DEPTH"};
 if(type==14)slotLabels={"SENSITIVITY","MIX","POSITION","RESONANCE","ATTACK","RELEASE"};
 if(type==15)slotLabels={"RESOLUTION","MIX","HOLD","FEEDBACK","RATE","LEVEL"};
 if(type==16)slotLabels={"DRIVE","MIX","BASE DELAY","FEEDBACK","RATE","DEPTH"};
 if(type==17)slotLabels={"DRIVE","MIX","TIME","FEEDBACK","FREQUENCY","DEPTH"};
 if(type==18)slotLabels={"GAIN","MIX","TIME","POLARITY","RATE","DEPTH"};
 if(type==19)slotLabels={"HIGH PASS","MIX","LOW PASS","FEEDBACK","RATE","DEPTH"};
 if(type==20)slotLabels={"LOW GAIN","MIX","MID GAIN","HIGH GAIN","MID FREQ","MID Q"};
 if(type==21)slotLabels={"DRIVE","MIX","DECAY","DAMPING","PRE DELAY","DIFFUSION"};
 if(type==5&&gm)slotLabels={"LOOP HIGH PASS","MIX","TIME","FEEDBACK","LOOP FILTER MIX","LOOP LOW PASS"};
 adjustableGateButton.setVisible(gm&&!masterPage&&type==1);
 repeatFxButton.setVisible(gm&&type==5);
 detailedModulationButton.setVisible(gm&&(type==11||type==12||type==16));
 for(int i=0;i<3;++i){stereoPages[(std::size_t)i].setVisible(type==23);stereoPages[(std::size_t)i].setToggleState(i==stereoPage,juce::dontSendNotification);}
 for(int i=0;i<3;++i){reverbPages[(std::size_t)i].setVisible(type==24);reverbPages[(std::size_t)i].setToggleState(i==reverbPage,juce::dontSendNotification);}
 for(int i=0;i<4;++i){echoPages[i].setVisible(type==25);echoPages[i].setToggleState(i==echoPage,juce::dontSendNotification);}switches[16].button.setVisible(type==25);
 switches[23].button.setVisible(type==26);switches[24].button.setVisible(type==29);switches[25].button.setVisible(type==29&&trackingPage==1);
 knobs[76].slider.setEnabled(!intervalSync);knobs[76].value.setEnabled(!intervalSync);knobs[95].slider.setEnabled(!crusherSync);knobs[95].value.setEnabled(!crusherSync);
 trackingPageButton.setVisible(type==28||type==29);trackingPageButton.setButtonText(trackingPage?"MAIN":type==28?"ENVELOPES":"PITCH / STEPS");switches[20].button.setVisible(type==28);switches[21].button.setVisible(type==28);switches[22].button.setVisible(type==29);
 for(auto& b:loopButtons)b.setVisible(type==27);switches[17].button.setVisible(type==26);switches[18].button.setVisible(type==27);switches[19].button.setVisible(type==27);
 switches[14].button.setVisible(type==24);switches[15].button.setVisible(type==24);switches[26].button.setVisible(type==24);
 if(type==23)for(int i=10;i<14;++i)switches[(std::size_t)i].button.setVisible(true);
 const auto colour=CortexBlockButton::colourFor(type);
 if(!gm||masterPage){for(int i:visibleKnobs()){knobs[(size_t)i].slider.setVisible(true);knobs[(size_t)i].value.setVisible(true);knobs[(size_t)i].slider.setColour(juce::Slider::rotarySliderFillColourId,colour);knobs[(size_t)i].slider.setEnabled(true);knobs[(size_t)i].value.setEnabled(true);}int enable=-1;switch(type){case 1:enable=0;break;case 2:enable=1;break;case 3:enable=2;break;case 4:enable=7;break;case 5:enable=3;break;case 6:enable=4;break;case 7:enable=5;break;}if(enable>=0)switches[(size_t)enable].button.setVisible(true);switches[8].button.setVisible(type==3&&!gm);}
 else for(int i:visibleSlotControls()){slotSliders[(size_t)i].setVisible(true);slotValues[(size_t)i].setVisible(true);slotSliders[(size_t)i].setColour(juce::Slider::rotarySliderFillColourId,colour);}
 if(type==23){for(int i:{18,19}){knobs[(std::size_t)i].slider.setEnabled(!sync);knobs[(std::size_t)i].value.setEnabled(!sync);}for(int i:{33,34}){knobs[(std::size_t)i].slider.setEnabled(sync);knobs[(std::size_t)i].value.setEnabled(sync);}knobs[21].slider.setEnabled(!ping);knobs[21].value.setEnabled(!ping);}
 slotEnabled.setVisible(gm&&!masterPage&&type!=0);loadIRButton.setVisible(!gm&&type==3);irName.setVisible(!gm&&type==3);loadGridIRButton.setVisible(gm&&type==3);gridIRName.setVisible(gm&&type==3);loadNeuralButton.setVisible(gm&&type==2);clearNeuralButton.setVisible(gm&&type==2);neuralName.setVisible(gm&&type==2);addButton.setVisible(false);addButton.setEnabled(browserType<22);removeButton.setEnabled(!masterPage);
 for(int i=0;i<16;++i){browserButtons[(size_t)i].selected=browserButtons[(size_t)i].type==browserType;browserButtons[(size_t)i].repaint();}refreshDeviceList();
 if(type==26){knobs[76].slider.setEnabled(!intervalSync);knobs[76].value.setEnabled(!intervalSync);}if(type==29){knobs[95].slider.setEnabled(!crusherSync);knobs[95].value.setEnabled(!crusherSync);}
 refreshSlotControls();resized();repaint();
}
bool VirtualCortexEditor::moveGridSlotToPosition(int row,int col,juce::Point<float> position){
 for(int r=0;r<4;++r)for(int c=0;c<8;++c)if(gridCells[r][c].getBoundsInParent().toFloat().contains(position)){
  if(!processor.swapGridSlots(row,col,r,c))return false;
  selectSlot(r,c);refreshGridControls();refreshSlotControls();statusLabel.setText("Blocks moved with settings and assets. Save preset to keep changes.",juce::dontSendNotification);return true;
 }
 return false;
}
void VirtualCortexEditor::setEditorsVisible(bool visible){editorsVisible=visible;lastView=-1;updateView();}
void VirtualCortexEditor::resized(){
 designScale=juce::jmin(getWidth()/1184.f,getHeight()/864.f);designWidth=getWidth()/designScale;designOffsetX=0.f;designOffsetY=(getHeight()-864.f*designScale)*.5f;
 const bool editingGridSlot=gridMode()&&!masterPage;
 const auto controls=editingGridSlot?visibleSlotControls():visibleKnobs();
 // Amp and cabinet editors reserve space for their asset-loading controls.
 const bool fitsOneRow=editingGridSlot&&currentType()!=2&&currentType()!=3
     && !controls.empty()&&controls.size()<=4;
 gridLayout={};
 if(!editorsVisible)gridLayout={153,160,134,84,47.f,0};
 else if(fitsOneRow)gridLayout={132,134,128,60,36.f,112};
 const int offset=gridLayout.parameterOffset;
 browserArea={53,78,240,752};gridArea={302,gridLayout.top,872,4*gridLayout.step};parameterArea={302,558+offset,872,272-offset};
 previousPreset.setBounds(302,78,35,36);nextPreset.setBounds(339,78,35,36);presetBox.setBounds(376,78,340,36);savePresetButton.setBounds(718,78,35,36);loadPresetButton.setBounds(755,78,34,36);
 for(int i=0;i<8;++i)quickSelectors[(size_t)i].setBounds(798+i*38,78,35,36);headerStompButton.setBounds(1106,78,68,36);
 bankButtons[0].setBounds(224,37,25,27);bankButtons[1].setBounds(253,37,25,27);directoryButton.setBounds(638,30,142,44);ioButton.setBounds(1046,35,32,32);switches[6].button.setBounds(976,35,32,32);switches[9].button.setBounds(354,837,120,24);
 for(int i=0;i<16;++i)browserButtons[(size_t)i].setBounds(9,78+i*47,43,47);
 categoryBox.setBounds(62,84,224,29);
 for(int i=0;i<8;++i)deviceEntries[(size_t)i].setBounds(62,119+i*38,224,36);
 addButton.setBounds(62,751,224,31);
 parallelButton.setBounds(62,789,224,31);
 bankButtons[0].setVisible(false);bankButtons[1].setVisible(false);
 const int rowStep=gridLayout.step,rowTop=gridLayout.top;
 for(int r=0;r<4;++r){laneButtons[(size_t)r].setVisible(true);laneButtons[(size_t)r].setBounds(302,rowTop+r*rowStep+5,49,gridLayout.endpointHeight);for(int c=0;c<8;++c){auto& cell=gridCells[(size_t)r][(size_t)c];cell.iconCentre=gridLayout.centre;cell.iconSize=editorsVisible?(fitsOneRow?64.f:52.f):76.f;cell.setVisible(true);cell.setBounds(363+c*93,rowTop+r*rowStep,94,gridLayout.cellHeight);}}
 routingSelector.setBounds(638,35,165,32);directoryButton.setVisible(false);catalogButton.setBounds(511,35,115,32);catalogPanel.setBounds(53,78,1121,752);routingPanel.setBounds(53,78,1121,752);
 for(int r=0;r<4;++r)routeButtons[r].setBounds(1124,rowTop+r*rowStep+5,49,gridLayout.endpointHeight);
 fullScreenButton.setBounds(805,35,162,32);
 editorsButton.setButtonText(editorsVisible?"HIDE EDITORS":"SHOW EDITORS");editorsButton.setBounds(205,837,140,24);
 advancedEditor.setBounds(302,594,872,236);advancedEditor.setVisible(editorsVisible&&gridMode()&&!masterPage&&vc::isAdvanced(currentType()));
 for(std::size_t index=0;index<controls.size();++index){
  const auto i=static_cast<std::size_t>(controls[index]);
  const auto cell=gridLayout.parameterCell(static_cast<int>(index));
  const juce::Rectangle<int> knob(cell.getRight()-82,cell.getY()+43,76,76);
  const juce::Rectangle<int> value(cell.getX()+6,cell.getY()+83,92,28);
  auto& slider=editingGridSlot?slotSliders[i]:knobs[i].slider;
  auto& label=editingGridSlot?slotValues[i]:knobs[i].value;
  slider.setBounds(knob);
  label.setBounds(value);
 }
 for(auto& sw:switches)
  if(&sw!=&switches[6]&&&sw!=&switches[9])sw.button.setBounds(1137,558,36,35);
 slotEnabled.setBounds(1137,558+offset,36,35);
 const juce::Rectangle<int> headerSwitch(918,559+offset,210,32);
 const juce::Rectangle<int> lowerSwitch(838,732,245,32);
 adjustableGateButton.setBounds(headerSwitch);
 repeatFxButton.setBounds(gridLayout.hasSingleParameterRow()?headerSwitch:lowerSwitch);
 detailedModulationButton.setBounds(gridLayout.hasSingleParameterRow()?headerSwitch:lowerSwitch);
 switches[10].button.setBounds(1137,558,36,35);for(int i=11;i<14;++i)switches[(std::size_t)i].button.setBounds(650+(i-11)*170,729,165,34);
 for(int i=0;i<3;++i){stereoPages[(std::size_t)i].setBounds(650+i*170,777,165,32);reverbPages[(std::size_t)i].setBounds(650+i*170,777,165,32);}
 for(int i=0;i<4;++i)echoPages[i].setBounds(480+i*170,777,165,32);
 for(int i=0;i<6;++i)loopButtons[i].setBounds(310+i*142,777,136,32);switches[19].button.setBounds(1000,729,165,34);switches[17].button.setComponentID("power");switches[18].button.setComponentID("power");
 switches[25].button.setBounds(825,729,170,34);switches[25].button.setComponentID("crusher-pitch");
 switches[23].button.setBounds(1000,729,165,34);switches[24].button.setBounds(1000,729,165,34);switches[23].button.setComponentID("interval-sync");switches[24].button.setComponentID("crusher-sync");
 trackingPageButton.setBounds(1000,777,165,32);switches[21].button.setBounds(1000,729,165,34);switches[20].button.setComponentID("power");switches[22].button.setComponentID("power");
 switches[16].button.setComponentID("power");
 switches[14].button.setComponentID("power");switches[14].button.setBounds(1138,558,34,34);
 switches[26].button.setBounds(836,729,165,34);
 switches[26].button.setComponentID("reverb-tail-detail");
 switches[26].button.setTooltip("Use cubic interpolation on the audible reverb tail. The feedback and early reflections keep their existing settings.");
 switches[15].button.setBounds(650,729,165,34);switches[15].button.setComponentID("reverb-pre-glide");switches[15].button.setTooltip("Off: clean 20 ms pre-delay crossfade. On: pitch-changing glide. Size and modulation retain their moving reads.");
 switches[8].button.setBounds(309,729,150,34);removeButton.setBounds(302,558+offset,35,35);
 for(auto* b:{&loadIRButton,&loadGridIRButton,&loadNeuralButton})b->setBounds(838,732,245,32);
 for(auto* l:{&irName,&gridIRName,&neuralName})l->setBounds(838,770,245,25);clearNeuralButton.setBounds(838,770,245,25);neuralName.setBounds(838,798,290,25);
 statusLabel.setBounds(482,836,500,24);
 if(!editorsVisible){
  for(auto& k:knobs){k.slider.setVisible(false);k.value.setVisible(false);}for(auto& s:slotSliders)s.setVisible(false);for(auto& v:slotValues)v.setVisible(false);
  for(size_t i=0;i<switches.size();++i)if(i!=6&&i!=9)switches[i].button.setVisible(false);
  trackingPageButton.setVisible(false);
 for(auto& b:loopButtons)b.setVisible(false);
  for(auto& b:echoPages)b.setVisible(false);
  for(auto& button:stereoPages)button.setVisible(false);for(auto& button:reverbPages)button.setVisible(false);
  adjustableGateButton.setVisible(false);
  detailedModulationButton.setVisible(false);
  repeatFxButton.setVisible(false);slotEnabled.setVisible(false);removeButton.setVisible(false);loadIRButton.setVisible(false);loadGridIRButton.setVisible(false);loadNeuralButton.setVisible(false);clearNeuralButton.setVisible(false);irName.setVisible(false);gridIRName.setVisible(false);neuralName.setVisible(false);
 }
 else removeButton.setVisible(true);
 // Reflow horizontal space before applying a uniform DPI/size scale. Icons and knobs stay round.
 for(int i=0;i<getNumChildComponents();++i){auto* child=getChildComponent(i);
  if(dynamic_cast<juce::ResizableCornerComponent*>(child)||dynamic_cast<juce::TooltipWindow*>(child))continue;
  const auto original=child->getBounds();auto bounds=layoutRect(original);
  if(auto* slider=dynamic_cast<juce::Slider*>(child);slider&&slider->getSliderStyle()==juce::Slider::RotaryHorizontalVerticalDrag)
   bounds=original.withCentre(bounds.getCentre());
  child->setBounds(bounds);
 }
 gridArea=layoutRect(gridArea);parameterArea=layoutRect(parameterArea);
 const auto transform=juce::AffineTransform::scale(designScale).translated(designOffsetX,designOffsetY);
 for(int i=0;i<getNumChildComponents();++i){auto* child=getChildComponent(i);if(dynamic_cast<juce::ResizableCornerComponent*>(child)==nullptr&&dynamic_cast<juce::TooltipWindow*>(child)==nullptr)child->setTransform(transform);}
}
void VirtualCortexEditor::paint(juce::Graphics& g){
 auto drawCaption=[this](juce::Graphics& target,const juce::String& text,juce::Rectangle<int> area,float size,juce::Colour colour=juce::Colours::white,int align=juce::Justification::centredLeft,bool bold=false){::drawCaption(target,text,layoutRect(area),size,colour,align,bold);};
 g.fillAll(juce::Colours::black);g.addTransform(juce::AffineTransform::scale(designScale).translated(designOffsetX,designOffsetY));
 g.setColour(juce::Colour(0xff313031));g.fillRect(0,0,juce::roundToInt(designWidth),26);drawCaption(g,"Virtual Cortex",{440,1,300,23},12.f,juce::Colour(0xffa5a5a5),juce::Justification::centred);
 g.setColour(juce::Colour(0xff5845ff));g.fillRoundedRectangle(10,2,65,18,9);g.setColour(juce::Colours::white);g.drawRoundedRectangle(35,5,16,11,1.5f,1.f);g.drawLine(39,18,47,18,1.f);g.fillEllipse(45,10,4,4);
 CortexBlockButton::drawIcon(g,{14,38,24,27},7,juce::Colours::white);drawCaption(g,"Virtual Cortex",{55,36,160,32},14.f,juce::Colour(0xff777777));
 drawCaption(g,"GRID",{438,30,66,45},14.f,juce::Colours::white,juce::Justification::centred);g.setColour(juce::Colour(0xff85f87d));g.fillRect(layoutRect({438,26,66,2}));
 g.setColour(juce::Colour(0xff131313));g.fillRoundedRectangle(9,78,43,752,6);g.setColour(panel);g.fillRoundedRectangle(browserArea.toFloat(),6.f);

 const int rowStep=gridLayout.step,rowTop=gridLayout.top;
 for(int row=0;row<4;++row){const int y=rowTop+row*rowStep;const bool active=processor.isGridLaneEnabled((size_t)row);g.setColour(juce::Colour(active?0xffe2dfd9:0xff444443));const float cy=(float)y+gridLayout.centre;g.drawLine(layoutX(352),cy,layoutX(1124),cy,1.f);g.setColour(juce::Colour(0xff111212));g.fillRoundedRectangle(layoutRect({1124,y+5,49,gridLayout.endpointHeight}).toFloat(),16);drawCaption(g,"Mix",{1125,y+static_cast<int>(gridLayout.centre)-12,47,25},12.f,juce::Colours::white,juce::Justification::centred);}
 if(processor.getRoutingMode()==3){
  const auto routes=processor.getRowRouting();
  for(int destination=1;destination<4;++destination)for(int source=0;source<destination;++source){
   const auto& route=routes.rows[destination];
   if(!(route.sources&(2u<<source)))continue;
   const float startX=layoutX(357.f+93.f*route.sourceTaps[source]);
   const float endX=layoutX(357.f+93.f*route.entryColumn);
   const float startY=(float)(rowTop+source*rowStep)+gridLayout.centre;
   const float endY=(float)(rowTop+destination*rowStep)+gridLayout.centre;
   const bool active=gridMode()&&processor.isGridLaneEnabled(source)&&processor.isGridLaneEnabled(destination);
   const bool focused=source==selectedRow||destination==selectedRow;
   const bool individuallySelected=source==selectedWireSource&&destination==selectedWireDestination;
   const float wireWidth=individuallySelected?3.f:active&&focused?2.f:1.f;
   g.setColour(active?(individuallySelected?juce::Colour(0xffffd84a):mint.withAlpha(focused?1.f:.3f)):muted.withAlpha(individuallySelected?.5f:.2f));
   const auto points=routingWire(source,destination,route);
   juce::Path wire;wire.startNewSubPath(points[0].x,points[0].y);
   for(std::size_t i=1;i<points.size();++i)wire.lineTo(points[i].x,points[i].y);
   g.strokePath(wire.createPathWithRoundedCorners(3.f),juce::PathStrokeType(wireWidth));
   g.fillEllipse(startX-2.f,startY-2.f,4.f,4.f);
   juce::Path arrow;arrow.startNewSubPath(endX-3.f,endY-5.f);arrow.lineTo(endX,endY);arrow.lineTo(endX+3.f,endY-5.f);
   g.strokePath(arrow,juce::PathStrokeType(wireWidth));
  }
 }
 if(!editorsVisible&&processor.getRoutingMode()==3){const auto routes=processor.getRowRouting();
  for(int r=0;r<4;++r){juce::StringArray inputs;const auto& row=routes.rows[r];if(row.sources&1)inputs.add("IN");for(int from=0;from<r;++from)if(row.sources&(2u<<from))inputs.add("R"+juce::String(from+1)+(row.sourceTaps[from]==0?juce::String(" BEFORE A"):juce::String(" AFTER ")+juce::String::charToString('A'+row.sourceTaps[from]-1)));
   const auto text=(inputs.isEmpty()?juce::String("NO INPUT"):inputs.joinIntoString(" + "))+"  >  R"+juce::String(r+1)+" "+juce::String::charToString('A'+row.entryColumn)+"-H"+(row.output?"  >  OUTPUT":"  >  ROW BUS");
   drawCaption(g,text,{368,rowTop+r*rowStep+136,735,18},11.f,gridMode()&&processor.isGridLaneEnabled(r)?mint:muted);
  }
 }
 if(!editorsVisible&&(switches[10].button.getToggleState()||switches[14].button.getToggleState()))drawCaption(g,juce::String("POST CHAIN: ")+(switches[10].button.getToggleState()?"STEREO DELAY":"")+(switches[10].button.getToggleState()&&switches[14].button.getToggleState()?" > ":"")+(switches[14].button.getToggleState()?"STEREO REVERB":""),{363,801,760,25},13.f,mint);
 if(!editorsVisible&&processor.getRoutingMode()!=3)drawCaption(g,processor.getRoutingMode()==0?"PARALLEL: same input / averaged rows":processor.getRoutingMode()==1?"SERIES: row 1 > 2 > 3 > 4":processor.getRoutingMode()==3?"CUSTOM: select OUT / BUS to edit connections and row levels":"DUAL MONO: L rows 1 > 2 / R rows 3 > 4 / grid effects only",{363,768,760,35},14.f,muted);
 if(editorsVisible){
 const int offset=gridLayout.parameterOffset;
 g.setColour(juce::Colour(0xff111111));g.fillRoundedRectangle(parameterArea.toFloat(),5);g.setColour(panel);g.fillRect(layoutRect({302,594+offset,872,236-offset}));
 for(int i=0;i<3;++i){g.setColour(muted);g.fillEllipse(layoutX(318.f),565.f+offset+i*7.f,2.f,2.f);}
 drawCaption(g,CortexBlockButton::nameFor(currentType()),{347,559+offset,vc::isAdvanced(currentType())?350:currentType()==26?195:135,33},18.f,muted);drawCaption(g,currentType()==2?(gridMode()&&processor.isGridNAM(selectedRow,selectedColumn)?processor.getGridNeuralModelName(selectedRow,selectedColumn):juce::String("Original amplifier")):currentType()==3?"Cabinet IR":currentType()>=30?"GRID DEVICE":currentType()>=28?"INPUT PROCESSOR":currentType()>=23?"POST CHAIN":currentType()==8?"Original peak compressor":currentType()==9?"Original soft clipping":currentType()==10?"Original hard clipping":"Original",{vc::isAdvanced(currentType())?710:currentType()==26?545:485,559+offset,vc::isAdvanced(currentType())?410:currentType()==26?540:600,33},18.f,CortexBlockButton::colourFor(currentType()));
 const bool editingGridSlot=gridMode()&&!masterPage;
 const auto indices=editingGridSlot?visibleSlotControls():visibleKnobs();
 const int cells=gridLayout.hasSingleParameterRow()?4:10;
 for(int index=0;index<cells;++index){
  const auto cell=gridLayout.parameterCell(index);
  const float right=layoutX(static_cast<float>(cell.getRight()));
  const float bottom=static_cast<float>(cell.getBottom());
  g.setColour(juce::Colour(0xff070707));
  g.drawLine(right,static_cast<float>(cell.getY()+8),right,bottom,1.f);
  g.drawLine(layoutX(static_cast<float>(cell.getX())),bottom,right,bottom,1.f);
  if(index<static_cast<int>(indices.size())){
   const auto i=static_cast<std::size_t>(indices[static_cast<std::size_t>(index)]);
   drawCaption(g,editingGridSlot?slotLabels[i]:knobs[i].label,{cell.getX()+9,cell.getY()+6,156,23},15.f);
  }
 }
 if(indices.empty())drawCaption(g,currentType()==0?"Select a slot, then choose a device from the directory.":currentType()==3?"Load a cabinet impulse response.":"Fixed settings in the current grid engine.",{320,621,730,44},14.f,muted);

 }
 drawCaption(g,gridMode()?"GRID":"SERIAL",{20,836,65,24},11.f,muted);drawCaption(g,processor.getSampleRate()>0?juce::String(processor.getSampleRate()/1000.,1)+" kHz":"AUDIO",{103,836,100,24},11.f,muted);drawCaption(g,"Virtual Cortex v6.61.0",{1006,837,170,22},11.f,juce::Colour(0xff676767));
}
void VirtualCortexEditor::applyPreset(int index){
 if(index==5){
  if(processor.loadShredLeadPreset()){
   selectSlot(0,0);
   statusLabel.setText("Shred Lead loaded",juce::dontSendNotification);
  }
  return;
 }
 auto set=[this](const char* id,float value){if(auto* p=processor.parameters.getParameter(id))p->setValueNotifyingHost(p->convertTo0to1(value));};if(index<2)return;set("gridMode",0.f);
 if(index==2){set("drive",.12f);set("tone",.7f);set("level",.65f);set("delayMix",.12f);set("reverbMix",.25f);set("ampBias",0.f);set("delayOn",1.f);set("reverbOn",1.f);}
 if(index==3){set("drive",.48f);set("tone",.56f);set("level",.48f);set("delayMix",0.f);set("reverbMix",.04f);set("ampBias",.08f);set("delayOn",0.f);set("reverbOn",0.f);}
 if(index==4){set("drive",.73f);set("tone",.62f);set("level",.38f);set("delayTime",390.f);set("delayFeedback",.32f);set("delayMix",.22f);set("reverbMix",.15f);set("delayOn",1.f);set("reverbOn",1.f);}lastView=-1;updateView();}
juce::AudioProcessorEditor* VirtualCortexProcessor::createEditor(){return new VirtualCortexEditor(*this);}

juce::StringArray VirtualCortexEditor::deviceNames() const{
 if(vc::isAdvanced(browserType)&&browserType>31)return {"Place device in selected slot"};
 if(gridMode()&&(browserType==1||browserType==4))return {"Original "+CortexBlockButton::nameFor(browserType)};
 switch(browserType){
 case 1:return {"Gentle","Balanced","Tight","Hard gate"};
 case 2:return {"Original amplifier","Clean","Edge of breakup","Crunch","High gain","Load NAM / VCMLP1 model..."};
 case 3:return {"Built-in cabinet","Load cabinet IR..."};
 case 4:return {"Flat","Warm","Bright","Mid boost","Mid cut"};
 case 5:return {"Slapback","Short echo","Medium echo","Long echo","Ambient echo"};
 case 6:return {"Dry","Light","Medium","Deep","Full"};
 case 7:return {"Slow","Gentle","Classic","Fast","Maximum"};
 case 8:return {"Original peak compressor","Gentle compression","Firm compression","Parallel compression"};
 case 9:return {"Original soft overdrive","Low drive","Medium drive","High drive"};
 case 10:return {"Original hard distortion","Low distortion","Medium distortion","High distortion"};
 case 11:return {"Original chorus","Gentle chorus","Wide chorus","Fast chorus"};
 case 12:return {"Original flanger","Slow flange","Deep flange","Fast flange"};
 case 13:return {"Original six-stage phaser","Slow phase","Deep phase","Fast phase"};
 case 14:return {"Original envelope wah","Gentle envelope","Sharp envelope","Manual sweep"};
 case 15:return {"Original bit-crusher","Low resolution","Sample hold","Subtle crunch"};
 case 16:return {"Original vibrato","Gentle vibrato","Deep vibrato","Fast vibrato"};
 case 17:return {"Original ring modulation","Slow carrier","Metallic carrier","Blended modulation"};
 case 18:return {"Unity","-6 dB","-12 dB","Invert polarity"};
 case 19:return {"Full range","Guitar cuts","Dark cuts","Band limited"};
 case 20:return {"Original flat tone EQ","Warm tone","Mid presence","Mid scoop"};
 case 21:return {"Original room reverb","Small room","Long room","Dark room"};
 case 28:return {"Prism lead","Sub bass"};
 case 29:return {"Digital staircase","Filter stutter","Octave steps"};
 case 26:return {"Interval staircase","Octave wander"};
 case 31:return {"Place stereo reverb in selected slot"};
 case 30:return {"Place stereo delay in selected slot"};
 case 27:return {"Session looper"};
 case 25:return {"Four-head spread","Rhythmic cascade"};
 case 24:return {"Original stereo FDN","Short space","Long space","Dark space","Ducked space"};
 case 23:return {"Original stereo delay","Ping-pong echoes","Stereo slapback","Wide echoes","Tempo dotted","Diffuse cloud","Slow bloom"};
 case 22:return {"Unity","-6 dB","-12 dB","Mute"};
 default:return {};
 }
}
void VirtualCortexEditor::refreshDeviceList(){categoryBox.setSelectedId(browserType,juce::dontSendNotification);const auto names=deviceNames();for(int i=0;i<8;++i){auto& b=deviceEntries[(size_t)i];b.setVisible(i<names.size());if(i<names.size()){b.setButtonText(names[i]);b.setToggleState(i==variant,juce::dontSendNotification);}}}
void VirtualCortexEditor::applyDeviceVariant(int index){
 const auto names=deviceNames();if(index<0||index>=names.size())return;variant=index;
 auto set=[this](const char* id,float v){if(auto* p=processor.parameters.getParameter(id))p->setValueNotifyingHost(p->convertTo0to1(v));};
 if(vc::isAdvanced(browserType)){set("gridMode",1);insertBlock(browserType);setEditorsVisible(true);return;}
 if(browserType==30){set("gridMode",1);insertBlock(30);setEditorsVisible(true);return;}
 if(browserType==28){set("syOn",1);set("syTranspose",index?-12:0);set("syCutoff",index?600:1800);set("syMix",1);set("syWave",1);masterPage=true;lastView=-1;updateView();statusLabel.setText("Mono tracking | Left input | MIDI channel 1 (host routing)",juce::dontSendNotification);return;}
 if(browserType==29){set("scOn",1);set("scMode",index==1?1:0);set("scPitch",index==2?1:0);set("scStutter",index==1?.7f:0);set("scMix",.7f);masterPage=true;lastView=-1;updateView();statusLabel.setText("Six steps | Optional tempo sync | Rate / Filter / Bits / Pitch",juce::dontSendNotification);return;}
 if(browserType==26){set("ieOn",1);set("ieA",index?12:7);set("ieB",index?-12:-5);set("ieTime",350);set("ieFeedback",.4f);set("ieMix",.3f);set("ieStep",500);set("ieCutoff",5000);masterPage=true;lastView=-1;updateView();statusLabel.setText("Chase Pitch Delay: original sequenced digital pitch delay",juce::dontSendNotification);return;}
 if(browserType==27){set("llOn",1);masterPage=true;lastView=-1;updateView();statusLabel.setText("Layer Loom: 16 seconds, 8 layers. Session audio is not saved in presets.",juce::dontSendNotification);return;}
 if(browserType==25){set("mhOn",1);set("mhMix",.3f);for(int i=1;i<=4;++i){const auto prefix="mh"+juce::String(i);set((prefix+"Time").toRawUTF8(),(index?125.f:100.f)*i);set((prefix+"Level").toRawUTF8(),.5f);set((prefix+"Pan").toRawUTF8(),i%2?-.7f:.7f);set((prefix+"Feedback").toRawUTF8(),i==4?.55f:0.f);}masterPage=true;lastView=-1;updateView();return;}
 if(browserType==24){
  const float decays[]={2.5f,.7f,6.f,3.5f,3.f};set("stereoReverbOn",1);set("srPreGlide",0);set("srDecay",decays[index]);set("srSize",index==1?.65f:(index==2?1.5f:1.f));set("srHighDecay",index==3?.25f:.5f);set("srLowDecay",1);set("srPreDelay",index==1?5.f:20.f);set("srDucking",index==4?.75f:0.f);set("srMix",.2f);set("srDiffusion",.7f);set("srEarly",.2f);set("srWidth",1);set("srModDepth",.3f);set("srModRate",.35f);reverbPage=0;masterPage=true;lastView=-1;updateView();statusLabel.setText("Stereo Reverb enabled after Stereo Delay and the main chain",juce::dontSendNotification);return;
 }
 if(browserType==23){
  set("stereoDelayOn",1);set("sdDiffusion",index>=5?1.f:0.f);set("sdPingPong",index==1?1.f:0.f);set("sdTape",0);set("sdSync",index==4?1.f:0.f);set("sdTimeL",index==2?90.f:320.f);set("sdTimeR",index==2?120.f:480.f);set("sdFeedback",index>=5?.75f:(index==2?.15f:.35f));set("sdCross",index==3?.4f:0.f);set("sdMix",.2f);set("sdWidth",index==3?1.4f:1.f);set("sdModDepth",index>=5?.6f:(index==3?1.f:0.f));set("sdModRate",.5f);set("sdBpm",120);set("sdBeatsL",1);set("sdBeatsR",1.5f);set("sdFilterMix",1);set("sdLowCut",80);set("sdHighCut",index>=5?6000.f:16000.f);if(index==6){set("sdTimeL",700);set("sdTimeR",930);set("sdDucking",.65f);}else set("sdDucking",0);stereoPage=index>=5?1:0;masterPage=true;lastView=-1;updateView();statusLabel.setText("Stereo Delay enabled after the main chain",juce::dontSendNotification);return;
 }
 if(browserType==22){const float levels[]={1.f,.501187f,.251189f,0.f};set("outputTrim",levels[index]);statusLabel.setText("Output level updated",juce::dontSendNotification);refreshDeviceList();return;}
 if(browserType>=8&&browserType<=21&&!gridMode()){set("gridMode",1.f);lastView=-1;updateView();}
 if(gridMode())insertBlock(browserType);
 if(browserType==2&&index==5){if(!gridMode()){set("gridMode",1.f);insertBlock(2);}lastView=-1;updateView();loadNeuralButton.triggerClick();return;}
 if(browserType==3&&index==1){lastView=-1;updateView();if(gridMode())loadGridIRButton.triggerClick();else loadIRButton.triggerClick();return;}
 if(gridMode()){
  auto p=processor.getGridSlotParameters((size_t)selectedRow,(size_t)selectedColumn);
  if(browserType==8){p.drive=index==2?.35f:.5f;p.feedback=index==2?.37f:.158f;p.rate=.05f;p.depth=.18f;p.time=0.f;p.mix=index==3?.5f:1.f;}
  if(browserType==9||browserType==10){const float drives[]={.4f,.15f,.4f,.75f};p.drive=drives[index];p.rate=.5f;p.depth=.35f;p.mix=1.f;}
  if(browserType==2){const float drives[]={.5f,.08f,.2f,.45f,.8f};p.drive=drives[index];}
  if(browserType==5){const float ms[]={90,180,320,480,450};p.time=(ms[index]-20.f)/480.f;p.feedback=.15f+.15f*index;p.mix=.15f+.08f*index;}
  if(browserType==6){const float mixes[]={0,.15f,.3f,.55f,1.f};p.mix=mixes[index];}
  if(browserType==7){const float rates[]={.05f,.2f,.4f,.75f,1.f};p.rate=rates[index];p.depth=.5f;}
  if(browserType>=11&&browserType<=13){p.rate=index==3?.6f:(index==1?.04f:.08f);p.depth=index==2?.9f:(index==1?.2f:.4f);p.time=.4f;p.feedback=index==2?.7f:.2f;p.mix=index==1?.35f:.5f;}
  if(browserType==14){p.drive=index==3?0.f:(index==2?.85f:.4f);p.time=index==3?.5f:.05f;p.feedback=index==2?.75f:.35f;p.rate=.05f;p.depth=.2f;p.mix=1.f;}
  if(browserType==15){p.drive=index==1?.16f:.66f;p.time=index==2?.24f:0.f;p.depth=.5f;p.mix=index==3?.25f:1.f;}
  if(browserType==16){p.rate=index==3?.6f:.18f;p.depth=index==2?.9f:(index==1?.15f:.4f);p.time=.25f;p.feedback=0;p.mix=1;}
  if(browserType==17){p.rate=index==1?.13082f:(index==2?.69624f:.43459f);p.depth=index==3?.5f:1.f;p.mix=index==3?.5f:1.f;}
  if(browserType==18){const float levels[]={0,-6,-12,0};p.drive=(60.f+levels[index])/72.f;p.feedback=index==3?1.f:0.f;}
  if(browserType==19){const float hp[]={20,80,100,300},lp[]={20000,8000,4000,3000};p.drive=(hp[index]-20.f)/980.f;p.time=(lp[index]-1000.f)/19000.f;p.mix=1;}
  if(browserType==20){p.drive=index==1?.625f:.5f;p.time=index==2?.666667f:(index==3?.333333f:.5f);p.feedback=index==1?.416667f:.5f;p.rate=.230769f;p.depth=.189189f;p.mix=1;}
  if(browserType==21){const float seconds[]={1.8f,.5f,4.f,3.f};p.time=(seconds[index]-.2f)/7.8f;p.feedback=index==3?.8f:.45f;p.rate=index==1?0.f:.2f;p.depth=.6f;p.mix=index==2?.4f:.3f;}
  processor.setGridSlotParameters((size_t)selectedRow,(size_t)selectedColumn,p);
 }else{
  if(browserType==1){const float values[]={-74,-62,-50,-36};set("gate",values[index]);}
  if(browserType==2){const float drives[]={.35f,.08f,.2f,.45f,.8f};set("drive",drives[index]);set("level",index>=3?.45f:.65f);}
  if(browserType==3){set("cabOn",1);set("irOn",0);set("cab",1);}
  if(browserType==4){const float values[5][3]={{0,0,0},{3,0,-2},{-1,0,4},{0,4,0},{0,-4,0}};set("eqLow",values[index][0]);set("eqMid",values[index][1]);set("eqHigh",values[index][2]);}
  if(browserType==5){const float ms[]={90,180,320,480,650};set("delayTime",ms[index]);set("delayFeedback",.15f+.12f*index);set("delayMix",.15f+.08f*index);set("delayOn",1);}
  if(browserType==6){const float values[]={0,.1f,.2f,.35f,.55f};set("reverbMix",values[index]);set("reverbOn",1);}
  if(browserType==7){const float rates[]={.5f,2,4,8,12};set("tremRate",rates[index]);set("tremDepth",.5f);set("tremOn",1);}
 }
 lastView=-1;refreshSlotControls();updateView();statusLabel.setText(names[index]+" selected",juce::dontSendNotification);
}

vc::WirePolyline VirtualCortexEditor::routingWire(int source,int destination,const vc::RowRoute& route) const {
 const int step=gridLayout.step,top=gridLayout.top;
 const float startX=layoutX(357.f+93.f*route.sourceTaps[source]);
 const float endX=layoutX(357.f+93.f*route.entryColumn);
 const float startY=float(top+source*step)+gridLayout.centre;
 const float endY=float(top+destination*step)+gridLayout.centre;
 const float railX=layoutX(357.f+93.f*route.sourceTaps[source]-6.f+3.f*source);
 const float bendY=float(top+destination*step)-2.f;
 return {{{startX,startY},{railX,startY},{railX,bendY},{endX,bendY},{endX,endY}}};
}
bool VirtualCortexEditor::disconnectRoutingWire(int source,int destination,unsigned routingRevision,std::uint64_t recallRevision){
 const bool removed=processor.disconnectRowSource(source,destination,routingRevision,recallRevision);
 refreshGridControls();routingPanel.refresh();repaint();
 statusLabel.setText(removed?"Connection removed. Save preset to keep changes.":"Routing changed; select the connection again.",juce::dontSendNotification);
 return removed;
}
void VirtualCortexEditor::mouseDown(const juce::MouseEvent& event) {
 selectRoutingWireAt(event.position);
 if(!event.mods.isPopupMenu()||selectedWireSource<0)return;
 const int source=selectedWireSource,destination=selectedWireDestination;
 const auto routingRevision=selectedWireRoutingRevision;
 const auto recallRevision=observedStateRecall;
 juce::PopupMenu menu;
 menu.addSectionHeader("Row "+juce::String(source+1)+" to Row "+juce::String(destination+1));
 juce::PopupMenu taps;
 for(int tap=0;tap<=8;++tap){
  const auto label=tap==0?juce::String("Before A"):juce::String("After ")+juce::String::charToString((juce::juce_wchar)('A'+tap-1));
  taps.addItem(10+tap,label,true,tap==selectedWireTap);
 }
 menu.addSubMenu("Source tap — row "+juce::String(source+1),taps);
 juce::PopupMenu entries;
 entries.addSectionHeader("Affects ALL inputs to row "+juce::String(destination+1));
 for(int entry=0;entry<8;++entry)entries.addItem(30+entry,"Enter at "+juce::String::charToString((juce::juce_wchar)('A'+entry)),true,entry==selectedWireEntry);
 menu.addSubMenu("Destination entry — ALL row "+juce::String(destination+1)+" inputs",entries);
 menu.addItem(1,"Disconnect this connection");
 auto safe=juce::Component::SafePointer<VirtualCortexEditor>(this);
 menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea({event.getScreenPosition().x,event.getScreenPosition().y,1,1}),[safe,source,destination,routingRevision,recallRevision](int item){
  if(!safe)return;
  if(item==1)safe->disconnectRoutingWire(source,destination,routingRevision,recallRevision);
  else if(item>=10&&item<=18)safe->setRoutingWireTap(source,destination,item-10,routingRevision,recallRevision);
  else if(item>=30&&item<=37)safe->setRoutingWireEntry(source,destination,item-30,routingRevision,recallRevision);
 });
}
void VirtualCortexEditor::selectRoutingWireAt(juce::Point<float> position) {
 // Consume any completed recall before accepting a new user selection.
 refreshGridControls();
 selectedWireSource=selectedWireDestination=-1;
 if(processor.getRoutingMode()==3 && designScale>0){
  selectedWireRoutingRevision=processor.routingRevision();
  const auto routes=processor.getRowRouting();
  std::array<vc::WirePolyline,6> wires{};std::array<std::array<int,2>,6> ids{};std::size_t count=0;
  for(int d=1;d<4;++d)for(int s=0;s<d;++s)if(routes.rows[d].sources&(2u<<s)){
   wires[count]=routingWire(s,d,routes.rows[d]);ids[count++]={s,d};
  }
  const vc::WirePoint p{(position.x-designOffsetX)/designScale,(position.y-designOffsetY)/designScale};
  const int hit=vc::hitRoutingWire(p,wires,count,6.f/designScale);
  if(hit>=0){selectedWireSource=ids[(std::size_t)hit][0];selectedWireDestination=ids[(std::size_t)hit][1];selectedWireTap=routes.rows[(std::size_t)selectedWireDestination].sourceTaps[(std::size_t)selectedWireSource];selectedWireEntry=routes.rows[(std::size_t)selectedWireDestination].entryColumn;}
 }
 repaint();
}


bool VirtualCortexEditor::loadPresetFile(const juce::File& file){
 constexpr int maximumBytes=1024*1024;
 auto fail=[this](const char* message){statusLabel.setText(message,juce::dontSendNotification);return false;};
 if(!file.existsAsFile())return fail("Preset not found.");
 auto input=file.createInputStream();
 if(!input||input->getStatus().failed())return fail("Cannot read preset.");
 juce::MemoryBlock data;
 input->readIntoMemoryBlock(data,maximumBytes+1);
 if(input->getStatus().failed())return fail("Cannot read preset.");
 if(data.getSize()>maximumBytes)return fail("Preset exceeds 1 MB limit.");
 if(!processor.restoreStateInformation(data.getData(),(int)data.getSize()))return fail("Invalid preset; state unchanged.");
 refreshSlotControls();lastView=-1;updateView();
 statusLabel.setText("Preset loaded",juce::dontSendNotification);
 return true;
}

bool VirtualCortexEditor::setRoutingWireTap(int source,int destination,int tap,unsigned routingRevision,std::uint64_t recallRevision){
 const bool changed=processor.setRowSourceTap(source,destination,tap,routingRevision,recallRevision);
 refreshGridControls();routingPanel.refresh();repaint();
 statusLabel.setText(changed?"Source tap updated. Save preset to keep changes.":"Routing changed; select the connection again.",juce::dontSendNotification);
 return changed;
}

bool VirtualCortexEditor::setRoutingWireEntry(int source,int destination,int entry,unsigned routingRevision,std::uint64_t recallRevision){
 const bool changed=processor.setRowDestinationEntry(source,destination,entry,routingRevision,recallRevision);
 refreshGridControls();routingPanel.refresh();repaint();
 statusLabel.setText(changed?"Entry updated for all row inputs. Save preset.":"Routing changed; select the connection again.",juce::dontSendNotification);
 return changed;
}
