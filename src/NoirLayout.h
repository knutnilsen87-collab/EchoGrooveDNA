#pragma once
#include <algorithm>
#include <array>
namespace eg {
// Portable geometry for the main studio surface; all coordinates are relative
// to the editor's inset body, not screen pixels or host DPI.
struct NoirRect { int x,y,w,h; constexpr int right() const {return x+w;} constexpr int bottom() const {return y+h;} };
struct NoirLayout {
 NoirRect heading,genre,key,live,generate,hint,sequence,advanced,drag,keep,chordMix,bassMix;
};
inline NoirLayout noirLayout(int w,int h){
 const int center=w/2,control=152;
 const int left=std::min(310,w/3-18),right=std::min(360,w/3-18);
 const int group=std::min(280,(w-324)/2),mixX=(176+w-136-2*group-12)/2;
 // Create (left), generate (centre), audition/export (right), then the full-width score.
 return {{0,0,w,28},{0,51,left,38},{0,99,left,38},{w-right,46,right,36},
  {center-control/2,30,control,control},{0,147,left,30},
  {0,194,w,h-242},{0,h-40,166,34},
  {w-right,94,right,80},{w-126,h-40,126,34},
  {mixX,h-40,group,34},{mixX+group+12,h-40,group,34}};
}
// The graphic is calculated from the actual MIDI note start and duration.
inline float noteTime(int tick,int loop){return std::clamp(float(tick)/float(std::max(1,loop)),0.f,1.f);}
inline float notePitch(int pitch,int lo,int hi){return 1.f-std::clamp(float(pitch-lo)/float(std::max(1,hi-lo)),0.f,1.f);}
}
