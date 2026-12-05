#include "LiveSync.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace eg;
int main(){
 assert(loopTick(-1)==LOOP-1&&loopTick(LOOP)==0&&nextBarTick(BAR)==BAR&&nextBarTick(BAR+.01)==2*BAR);
 assert(transportJump(false,0,0,.02)&&!transportJump(true,100,100,.02)&&transportJump(true,0,200,.02));
 Pattern p;append(p,0,240,60,90,1);append(p,120,60,36,95,2);append(p,BAR,240,64,90,1);append(p,LOOP-120,100,48,80,2);finish(p);
 std::vector<Event> chased;chaseHeld(p,150.,[&](Event e){chased.push_back(e);});assert(chased.size()==2);chased.clear();chaseHeld(p,0,[&](Event e){chased.push_back(e);});assert(chased.empty());chaseHeld(p,BAR+1,[&](Event e){chased.push_back(e);});assert(chased.size()==1&&chased[0].pitch==64);
 int old=0,next=0;liveWindow(p,BAR-.2,BAR,BAR-.2,.03,64,[&](Event,int){++old;});liveWindow(p,BAR,BAR+1.72,BAR-.2,.03,64,[&](Event e,int off){assert(e.pitch==64&&e.vel&&off==7);++next;});assert(!old&&next==1);
 int variants=0;for(double bpm:{90.,122.,125.,128.,150.})for(double sr:{44100.,48000.,96000.})for(int bs:{64,128,256,512,1024}){
  Config c;c.style=variants%3;c.prog=variants%PROGRESSION_COUNT;c.kickOut=true;auto pat=generate(c);const double step=bpm*PPQ/(60*sr);
  for(double origin:{0.,double(LOOP),double(-LOOP)}){
   int ix=0;for(double start=origin;start<origin+LOOP-syncEpsilon;start+=step*bs){double end=std::min(origin+LOOP,start+step*bs);liveWindow(pat,start,end,start,step,bs,[&](Event e,int off){assert(ix<pat.count);auto x=pat.events[ix++];assert(e.tick==x.tick&&e.pitch==x.pitch&&e.ch==x.ch&&e.vel==x.vel&&off>=0&&off<bs);});}assert(ix==pat.count);
  }
  ++variants;
 }
 std::cout<<variants<<" tempo / sample-rate / block-size configurations, 225 loop origins, seek chase and exact bar splits passed.\n";
}
