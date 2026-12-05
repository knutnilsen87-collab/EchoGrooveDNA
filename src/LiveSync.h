#pragma once
#include "Groove.h"
namespace eg {
// Host position is in quarter-note ticks. No independent tempo clock.
constexpr double syncEpsilon=1e-7;
inline double loopTick(double t){return std::fmod(std::fmod(t,double(LOOP))+LOOP,double(LOOP));}
inline double nextBarTick(double t){return std::ceil((t-syncEpsilon)/BAR)*BAR;}
inline bool transportJump(bool wasPlaying,double start,double lastEnd,double ticksPerSample){return !wasPlaying||std::abs(start-lastEnd)>std::max(3.0,3*ticksPerSample);}
inline int liveOffset(double t,double blockStart,double ticksPerSample,int samples){return std::clamp(int(std::llround((t-blockStart)/ticksPerSample)),0,samples-1);}
// Half-open tick windows: a switch exactly on a bar cannot lose or repeat an onset.
template<class F> inline void liveWindow(const Pattern& p,double from,double to,double blockStart,double ticksPerSample,int samples,F&& emit){
 if(!std::isfinite(from)||!std::isfinite(to)||!std::isfinite(blockStart)||!std::isfinite(ticksPerSample)||ticksPerSample<=0||samples<=0||to<=from||to-from>4*LOOP||std::abs(from)>1e12||std::abs(to)>1e12)return;
 const auto first=int64_t(std::floor(from/LOOP)),last=int64_t(std::floor(to/LOOP));
 for(auto cycle=first;cycle<=last;++cycle){const double base=double(cycle)*LOOP;
  for(int i=0;i<p.count;++i){const auto e=p.events[i];const double t=base+e.tick;
   if(t>=from-syncEpsilon&&t<to-syncEpsilon)emit(e,liveOffset(t,blockStart,ticksPerSample,samples));
  }
 }
}
// Re-trigger only notes held across a seek/start/reconnect point. Their normal
// scheduled note-offs still apply. A note on the exact boundary belongs to liveWindow.
template<class F> inline void chaseHeld(const Pattern& p,double absoluteTick,F&& emit){
 const double t=loopTick(absoluteTick);
 for(int i=0;i<p.n;++i){const auto n=p.notes[i];if(n.tick<t-syncEpsilon&&n.tick+n.dur>t+syncEpsilon)emit(Event{int(t),n.pitch,n.vel,n.ch});}
}
}
