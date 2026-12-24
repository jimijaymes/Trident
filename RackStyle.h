#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace rack {
using namespace juce;
const Colour ink(0xff101215),paper(0xffeee8db),metal(0xff404448),brass(0xffe1b577);
inline void plate(Graphics& g,Rectangle<float> r,Colour top,Colour bottom,float radius=5){
 g.setGradientFill(ColourGradient(top,r.getX(),r.getY(),bottom,r.getX(),r.getBottom(),false));
 g.fillRoundedRectangle(r,radius);
 g.setColour(Colours::white.withAlpha(.10f));g.drawRoundedRectangle(r.reduced(.5f),radius,1.f);
}
inline void disc(Graphics& g,float x,float y,float radius,Colour c){
 g.setColour(c);g.fillEllipse(x-radius,y-radius,2*radius,2*radius);
}
inline void cap(Graphics& g,float x,float y,float radius,Colour top,Colour bottom){
 g.setGradientFill(ColourGradient(top,x,y-radius,bottom,x,y+radius,false));
 g.fillEllipse(x-radius,y-radius,2*radius,2*radius);
}
inline void led(Graphics& g,float x,float y,Colour c,bool lit){
 disc(g,x,y,8,ink);
 disc(g,x,y,5,lit?c:c.darker(3.f));
 if(lit){disc(g,x,y,12,c.withAlpha(.1f));disc(g,x-1,y-1,2,Colours::white.withAlpha(.65f));}
}
inline void screw(Graphics& g,float x,float y){
 cap(g,x,y,5,Colour(0xff9b9c99),Colour(0xff303235));
 g.setColour(ink);g.drawLine(x-3,y+2,x+3,y-2,1.5f);
}

struct Style final:LookAndFeel_V4 {
 Style(){
  setColour(ComboBox::backgroundColourId,Colour(0xff121517));
  setColour(ComboBox::outlineColourId,Colour(0xff494d51));
  setColour(ComboBox::textColourId,paper);
  setColour(ComboBox::arrowColourId,paper);
  setColour(PopupMenu::backgroundColourId,Colour(0xff1c2024));
  setColour(PopupMenu::textColourId,paper);
  setColour(PopupMenu::highlightedBackgroundColourId,brass);
  setColour(PopupMenu::highlightedTextColourId,ink);
  setColour(TextButton::buttonOnColourId,brass);
  setColour(TextButton::textColourOnId,ink);
  setColour(TextButton::textColourOffId,paper);
  setColour(Slider::textBoxBackgroundColourId,ink);
  setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
  setColour(Slider::textBoxTextColourId,paper);
 }
 Font getComboBoxFont(ComboBox&)override{return FontOptions(15.f,Font::bold);}
 Font getTextButtonFont(TextButton&,int)override{return FontOptions(14.f,Font::bold);}
 void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool hover,bool down)override{
  auto c=b.getToggleState()?b.findColour(TextButton::buttonOnColourId):Colour(0xff31353a);
  if(hover)c=c.brighter(.16f);
  if(down)c=c.darker(.24f);
  auto r=b.getLocalBounds().toFloat();
  g.setColour(ink);g.fillRoundedRectangle(r,4);
  plate(g,r.reduced(1),c.brighter(.09f),c.darker(.22f),3);
 }
 void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float f,float start,float end,Slider& s)override{
  const auto accent=s.findColour(Slider::rotarySliderFillColourId);
  const auto face=s.findColour(Slider::thumbColourId);
  const auto ticks=s.findColour(Slider::rotarySliderOutlineColourId);
  const float cx=x+.5f*w,cy=y+.5f*h,r=jmax(6.f,.5f*jmin(w,h)-9.f);
  auto mark=[&](float angle,float a,float b,float thickness,Colour c){
   const float u=std::sin(angle),v=-std::cos(angle);
   g.setColour(c);g.drawLine(cx+a*u,cy+a*v,cx+b*u,cy+b*v,thickness);
  };
  for(int i=0;i<=20;++i)mark(start+(end-start)*i/20,r+3,r+(i%5?5:8),i%5?1.f:1.7f,ticks.withMultipliedAlpha(i%5?.55f:1.f));
  disc(g,cx,cy+3,r+2,Colours::black.withAlpha(.45f));
  disc(g,cx,cy,r+1,ink);
  cap(g,cx,cy,r-1,Colour(0xff727374),ink);
  for(int i=0;i<44;++i)mark(MathConstants<float>::twoPi*i/44,r-5,r-2,1.2f,ink);
  cap(g,cx,cy,r-5,face.brighter(.35f),face.darker(.65f));
  cap(g,cx,cy,r-6,face,face.darker(.48f));
  mark(start+f*(end-start),r*.28f,r-2,3,accent);
 }
 void drawLinearSlider(Graphics& g,int x,int y,int w,int h,float pos,float a,float b,
                       Slider::SliderStyle style,Slider& s)override{
  if(style!=Slider::LinearVertical){LookAndFeel_V4::drawLinearSlider(g,x,y,w,h,pos,a,b,style,s);return;}
  float cx=x+w*.5f;
  g.setColour(ink);g.fillRoundedRectangle(cx-5,y,10,h,4);
  g.setColour(Colour(0xff929597));
  for(int j=0;j<=10;++j){
   const float width=j%5?8:16;
   g.fillRect(cx-width-11,y+h*j/10.f,width,1.f);g.fillRect(cx+11,y+h*j/10.f,width,1.f);
  }
  g.setColour(ink);g.fillRoundedRectangle(cx-25,pos-14,50,30,4);
  plate(g,{cx-23,pos-13,46,26},Colour(0xffdeded7),Colour(0xff6c7175),3);
  g.setColour(ink);g.fillRect(cx-23,pos-2,46.f,4.f);
  g.setColour(s.findColour(Slider::trackColourId));g.fillRect(cx-23,pos-1,46.f,2.f);
 }
 int getSliderThumbRadius(Slider& s)override{
  return s.isVertical()?16:LookAndFeel_V4::getSliderThumbRadius(s);
 }
};

// One host parameter per bank. Automation and preset recall select the
// illuminated key without issuing a second gesture back to the host.
struct Bank final:Component {
 std::array<TextButton,3> buttons;
 int n=0;
 std::unique_ptr<ParameterAttachment> link;
 void bind(AudioProcessorValueTreeState& state,String key,StringArray options,Colour colour){
  n=options.size();jassert(n>0&&n<=3);
  auto& param=*state.getParameter(key);
  for(int i=0;i<n;++i){
   auto& b=buttons[i];addAndMakeVisible(b);b.setButtonText(options[i]);
   b.setColour(TextButton::buttonOnColourId,colour);
   b.onClick=[this,i]{link->setValueAsCompleteGesture(float(i));};
  }
  link=std::make_unique<ParameterAttachment>(param,[this](float value){
   for(int i=0;i<n;++i)buttons[i].setToggleState(i==roundToInt(value),dontSendNotification);
  });
  link->sendInitialUpdate();
 }
 void resized()override{
  for(int i=0;i<n;++i)buttons[i].setBounds(i*getWidth()/n,0,(i+1)*getWidth()/n-i*getWidth()/n-2,getHeight());
 }
};
}
