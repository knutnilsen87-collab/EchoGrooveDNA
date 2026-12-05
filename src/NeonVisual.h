#pragma once
#include "Groove.h"
#include <atomic>
namespace eg {
// Coherent, bounded transport publication for UI only. No UI locks on audio thread.
struct VisualStamp { double tick=0, bpm=125, ms=0; bool valid=false; };
class VisualClock {
 std::atomic<unsigned> sequence{0};
 std::atomic<double> tick{0},tempo{125},time{0};
 std::atomic<bool> valid{false};
public:
 void publish(VisualStamp s) noexcept {
  sequence.fetch_add(1);tick.store(s.tick);tempo.store(s.bpm);time.store(s.ms);valid.store(s.valid);sequence.fetch_add(1);
 }
 VisualStamp read() const noexcept {
  for(int i=0;i<4;++i){auto a=sequence.load();if(a&1u)continue;VisualStamp s{tick.load(),tempo.load(),time.load(),valid.load()};if(a==sequence.load())return s;}return {};
 }
};
// Interpolate between actual host callbacks, never free-run an independent clock.
inline double visualTick(VisualStamp s,double now,bool running) noexcept {
 if(!s.valid||!std::isfinite(s.tick)||std::abs(s.tick)>1e12)return 0;
 double elapsed=0;
 if(running&&std::isfinite(now)&&std::isfinite(s.ms)&&std::isfinite(s.bpm)&&s.bpm>0&&s.bpm<1000)elapsed=std::clamp(now-s.ms,0.0,100.0)*s.bpm*PPQ/60000.0;
 return std::fmod(std::fmod(s.tick+elapsed,double(LOOP))+LOOP,double(LOOP));
}
struct NoteLight { bool held=false; float glow=0; };
inline NoteLight noteLight(Note n,double tick,double bpm,bool live,bool motion,int energy) noexcept {
 if(!live||!std::isfinite(tick)||n.dur<=0||n.tick<0||n.tick>=LOOP||tick<n.tick||tick>=n.tick+n.dur)return {};
 if(!motion)return {true,0};
 const double ms=std::isfinite(bpm)&&bpm>0?(tick-n.tick)*60000.0/(bpm*PPQ):100.;
 const float strike=float(std::clamp(1.0-ms/55.0,0.0,1.0));
 const float weight=.35f+.35f*std::clamp(n.vel,0,127)/127.f+.30f*std::clamp(energy,0,100)/100.f;
 return {true,weight*(.35f+.65f*strike)};
}
}
