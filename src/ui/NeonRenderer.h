#pragma once
#include <JuceHeader.h>
#include "../NeonVisual.h"
namespace eg::ui {
inline const juce::Colour gold(0xffd8b56a), goldLight(0xffeacf85), goldShadow(0xffa88535), cyan(0xff00e5ff), cyanCore(0xffccfbff);
// Procedural anodized grain is generated once, not per animation frame.
class ChassisGrain {
 juce::Image tile{juce::Image::ARGB,96,96,true};
public:
 ChassisGrain(){unsigned seed=0x85ab321u;for(int y=0;y<96;++y)for(int x=0;x<96;++x){seed=1664525u*seed+1013904223u;int v=int((seed>>24)&255);tile.setPixelAt(x,y,juce::Colour::fromRGBA(juce::uint8(v),juce::uint8(v),juce::uint8(v),juce::uint8(8)));}}
 void draw(juce::Graphics& g,juce::Rectangle<float> r){g.setTiledImageFill(tile,0,0,1.f);g.fillRect(r);}
};
// The static optical cavity is cached per logical size. The note/radar layer is live.
class RecessedScreen {
 juce::Image cache;
public:
 void draw(juce::Graphics& g,juce::Rectangle<float> r){
  auto dest=r.getSmallestIntegerContainer();if(dest.isEmpty())return;
  if(!cache.isValid()||cache.getWidth()!=dest.getWidth()||cache.getHeight()!=dest.getHeight()){
   cache=juce::Image(juce::Image::ARGB,dest.getWidth(),dest.getHeight(),true);juce::Graphics q(cache);auto b=cache.getBounds().toFloat().reduced(1.f);
   juce::ColourGradient rim(juce::Colour(0xff505a65),b.getTopLeft(),juce::Colour(0xff242c35),b.getBottomRight(),false);rim.addColour(.28,juce::Colour(0xff151a20));rim.addColour(.62,juce::Colour(0xff080a0e));q.setGradientFill(rim);q.fillRoundedRectangle(b,12.f);q.setColour(juce::Colours::white.withAlpha(.12f));q.drawRoundedRectangle(b.reduced(.6f),12.f,1.f);
   auto cavity=b.reduced(4.f);q.setColour(juce::Colour(0xff020304));q.fillRoundedRectangle(cavity,9.f);
   auto screen=cavity.reduced(4.f);juce::ColourGradient surface(juce::Colour(0xff131f2a),screen.getCentre(),juce::Colour(0xff05080c),screen.getTopLeft(),true);q.setGradientFill(surface);q.fillRoundedRectangle(screen,6.f);
   for(int i=0;i<5;++i){q.setColour(juce::Colours::black.withAlpha(.10f));q.drawRoundedRectangle(screen.reduced(float(i)),6.f,1.f);}
   q.setColour(juce::Colours::white.withAlpha(.055f));q.drawLine(b.getX()+12,b.getBottom()-1,b.getRight()-12,b.getBottom()-1,1.f);
  }
  g.drawImageAt(cache,dest.getX(),dest.getY());
 }
};
inline void lightTube(juce::Graphics& g,juce::Rectangle<float> r,juce::Colour tint,juce::Colour core,NoteLight l,int velocity,bool motion){
 const float v=std::clamp(velocity,0,127)/127.f;
 if(motion){const float strength=l.held?.70f+.30f*l.glow:.30f+.20f*v;for(int i=4;i>=1;--i){const float spread=float(i)*(l.held?2.3f:1.3f);g.setColour(tint.withAlpha(strength*(5-i)*.085f));g.fillRoundedRectangle(r.expanded(spread),std::min(6.f,r.getHeight()*.5f+spread));}}
 g.setColour(tint.withAlpha(l.held?1.f:.83f+.17f*v));g.fillRoundedRectangle(r,std::min(3.f,r.getHeight()*.5f));
 auto inner=r.reduced(.4f,std::min(1.2f,r.getHeight()*.24f));
 if(!inner.isEmpty()){
  juce::ColourGradient fill((l.held?juce::Colours::white:core).withAlpha(l.held?1.f:.94f),inner.getTopLeft(),(l.held?core:tint).withAlpha(.98f),inner.getBottomLeft(),false);
  g.setGradientFill(fill);g.fillRoundedRectangle(inner,std::min(2.f,inner.getHeight()*.5f));
 }
}
inline void radar(juce::Graphics& g,juce::Rectangle<float> lane,float phase,bool motion){
 const float x=lane.getX()+lane.getWidth()*std::clamp(phase,0.f,1.f);
 if(motion){const float trail=std::min(80.f,lane.getWidth()*.13f);juce::ColourGradient sweep(cyan.withAlpha(0.f),x-trail,lane.getY(),cyan.withAlpha(.33f),x,lane.getY(),false);sweep.addColour(.5,cyan.withAlpha(.075f));sweep.addColour(.93,cyan.withAlpha(.38f));g.setGradientFill(sweep);g.fillRect(x-trail,lane.getY(),trail,lane.getHeight());g.setColour(cyan.withAlpha(.14f));g.fillRect(x-3.f,lane.getY(),6.f,lane.getHeight());}
 g.setColour(cyanCore);g.drawLine(x,lane.getY(),x,lane.getBottom(),motion?2.f:1.f);
}
inline void gear(juce::Graphics& g,juce::Rectangle<float> r,juce::Colour c){
 const auto center=r.getCentre();const float radius=std::min(r.getWidth(),r.getHeight())*.26f;
 g.setColour(c);g.drawEllipse(center.x-radius,center.y-radius,2*radius,2*radius,1.6f);g.drawEllipse(center.x-radius*.40f,center.y-radius*.40f,radius*.8f,radius*.8f,1.5f);
 for(int i=0;i<8;++i){const float a=float(i)*juce::MathConstants<float>::twoPi/8.f;const float x=std::cos(a),y=std::sin(a);g.drawLine(center.x+x*radius,center.y+y*radius,center.x+x*radius*1.36f,center.y+y*radius*1.36f,2.2f);}
}
}
