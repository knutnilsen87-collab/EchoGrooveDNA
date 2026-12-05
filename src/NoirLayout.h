#pragma once
#include <algorithm>
#include <array>
namespace eg {
// Portable geometry for the main studio surface; all coordinates are relative
// to the editor's inset body, not screen pixels or host DPI.
struct NoirRect { int x,y,w,h; constexpr int right() const {return x+w;} constexpr int bottom() const {return y+h;} };
struct NoirLayout {
 NoirRect heading,genre,key,live,generate,hint,sequence,advanced,drag,keep;
};
inline NoirLayout noirLayout(int w,int h){
 const int center=w/2;
 const int genWidth=std::clamp(w/3,260,380),dragWidth=std::clamp(w/3+40,320,430);
 return {{0,0,w,30},{0,40,310,36},{326,40,202,36},{w-172,40,172,36},
  {center-genWidth/2,94,genWidth,66},{0,164,w,20},
  {0,193,w,h-280},{0,h-68,166,42},
  {center-dragWidth/2,h-76,dragWidth,58},{w-126,h-68,126,42}};
}
// The graphic is calculated from the actual MIDI note start and duration.
inline float noteTime(int tick,int loop){return std::clamp(float(tick)/float(std::max(1,loop)),0.f,1.f);}
inline float notePitch(int pitch,int lo,int hi){return 1.f-std::clamp(float(pitch-lo)/float(std::max(1,hi-lo)),0.f,1.f);}
}
