#include "NeonVisual.h"
#include <cassert>
#include <iostream>
#include <limits>
using namespace eg;
int main(){
 VisualClock clock;assert(!clock.read().valid);clock.publish({480,120,1000,true});auto s=clock.read();assert(s.valid&&s.tick==480&&s.bpm==120&&s.ms==1000);
 assert(visualTick(s,1050,true)==528);assert(visualTick(s,900,true)==480);assert(visualTick(s,5000,true)==576);assert(visualTick(s,1050,false)==480);
 assert(visualTick({LOOP-24.,120,1000,true},1050,true)==24);assert(visualTick({-1.,120,0,true},0,false)==LOOP-1);
 assert(visualTick({std::numeric_limits<double>::quiet_NaN(),120,1000,true},1050,true)==0);
 Note n{120,96,60,100,1};assert(!noteLight(n,119,125,true,true,80).held);assert(noteLight(n,120,125,true,true,80).held);assert(!noteLight(n,216,125,true,true,80).held);
 assert(noteLight(n,120,125,true,true,80).glow>noteLight(n,160,125,true,true,80).glow);assert(noteLight(n,120,125,true,true,100).glow>noteLight(n,120,125,true,true,0).glow);assert(!noteLight(n,140,125,false,true,80).held);assert(noteLight(n,140,125,true,false,80).held&&noteLight(n,140,125,true,false,80).glow==0);
 int count=0;for(int genre=0;genre<3;++genre)for(int key=0;key<12;++key)for(int prog=0;prog<PROGRESSION_COUNT;++prog){Config c;c.style=genre;c.key=key;c.prog=prog;c.kickOut=true;auto p=generate(c);for(int i=0;i<p.n;++i){auto a=p.notes[i];auto on=noteLight(a,a.tick,125,true,true,c.energy);auto off=noteLight(a,a.tick+a.dur,125,true,true,c.energy);assert(on.held&&on.glow>0&&on.glow<=1&&!off.held);++count;}}
 std::cout<<count<<" real note on/off boundaries, interpolation, seek/wrap, stale clamp and calm mode passed.\n";
}
