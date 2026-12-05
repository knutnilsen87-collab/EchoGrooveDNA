#include "LaneMix.h"
#include "LiveSync.h"
#include <cassert>
#include <iostream>
using namespace eg;
int main(){
 LaneMix both;assert(both.enabled(1)&&both.enabled(2)&&both.enabled(3));
 LaneMix bass=both;bass.toggle(1);assert(!bass.enabled(1)&&bass.enabled(2)&&!bass.enabled(3));assert(changedLanes(both,bass)==5u);
 LaneMix chord=both;chord.toggle(2);assert(changedLanes(both,chord)==6u);
 auto low=both;low.shift(2,-1);assert(changedLanes(both,low)==2u);assert(mixedPitch(36,2,low)==24&&mixedPitch(60,1,low)==60);
 auto high=both;high.shift(1,2);assert(changedLanes(both,high)==1u&&mixedPitch(60,1,high)==84);
 assert(mixedPitch(10,2,low)==-1&&mixedPitch(120,1,high)==-1);
 bass.toggle(2);assert(changedLanes(both,bass)==7u&&!bass.enabled(3));
 int cases=0,notes=0;for(int style=0;style<3;++style)for(int key=0;key<12;++key)for(int prog=0;prog<PROGRESSION_COUNT;++prog){
  Config cfg;cfg.style=style;cfg.key=key;cfg.prog=prog;cfg.kickOut=true;auto pattern=generate(cfg);
  for(int mask=0;mask<4;++mask)for(int co=-2;co<=2;++co)for(int bo=-2;bo<=2;++bo){
   LaneMix mix{bool(mask&1),bool(mask&2),co,bo};assert(LaneMix::unpack(mix.pack()).pack()==mix.pack());
   int held[3][128]{};int count=0;
   for(int i=0;i<pattern.count;++i){auto e=pattern.events[i],original=e;if(!mixEvent(e,mix))continue;
    assert(mix.enabled(e.ch)&&e.pitch>=0&&e.pitch<=127&&e.pitch-original.pitch==12*mix.octave(e.ch)&&e.tick==original.tick&&e.vel==original.vel);
    auto& n=held[e.ch-1][e.pitch];if(e.vel){assert(!n);n=1;}else{assert(n);n=0;}++count;
   }
   for(auto& lane:held)for(int n:lane)assert(n==0);
   assert(hasMixedNotes(pattern,mix)==(count>0));if(mask==0)assert(count==0);notes+=count;++cases;
  }
 }
 // A held chord and bass at a mid-bar register change: only bass is reset/chased.
 Pattern p;append(p,0,960,60,100,1);append(p,0,960,36,100,2);finish(p);
 unsigned changed=changedLanes(both,low);int chased=0;chaseHeld(p,480,[&](Event e){if((changed&(1u<<(e.ch-1)))&&mixEvent(e,low)){assert(e.ch==2&&e.pitch==24);++chased;}});assert(chased==1);
 int offs=0;liveWindow(p,960,961,960,.02,64,[&](Event e,int){assert(!e.vel&&mixEvent(e,low));assert(e.pitch==(e.ch==1?60:24));++offs;});assert(offs==2);
 std::cout<<cases<<" mix configurations; "<<notes<<" filtered/transposed events; selective chase and balanced note pairs passed.\n";
}
