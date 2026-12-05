#include "NoirLayout.h"
#include "Groove.h"
#include <cassert>
#include <iostream>
using namespace eg;
static bool disjoint(NoirRect a,NoirRect b){return a.right()<=b.x||b.right()<=a.x||a.bottom()<=b.y||b.bottom()<=a.y;}
int main(){int layouts=0,notes=0;for(int w=968;w<=1848;w+=8)for(int h=488;h<=1038;h+=10){auto l=noirLayout(w,h);std::array<NoirRect,12> r={l.heading,l.genre,l.key,l.live,l.generate,l.hint,l.sequence,l.advanced,l.drag,l.keep,l.chordMix,l.bassMix};for(unsigned i=0;i<r.size();++i){assert(r[i].x>=0&&r[i].y>=0&&r[i].w>0&&r[i].h>0&&r[i].right()<=w&&r[i].bottom()<=h);for(unsigned j=i+1;j<r.size();++j)assert(disjoint(r[i],r[j]));}assert(l.sequence.h>=246);assert(l.generate.w==l.generate.h);assert(l.genre.right()<l.generate.x&&l.generate.right()<l.drag.x);assert(l.sequence.y>=l.generate.bottom()&&l.sequence.y>=l.drag.bottom());assert(l.chordMix.w>=248&&l.bassMix.w>=248);++layouts;}
 for(int s=0;s<3;++s)for(int k=0;k<12;++k)for(int i=0;i<PROGRESSION_COUNT;++i){Config c;c.style=s;c.key=k;c.prog=i;c.kickOut=true;auto p=generate(c);for(int j=0;j<p.n;++j){auto n=p.notes[j];auto a=noteTime(n.tick,LOOP),b=noteTime(n.tick+n.dur,LOOP),y=notePitch(n.pitch,0,127);assert(a>=0&&a<b&&b<=1&&y>=0&&y<=1);++notes;}}
 assert(noteTime(0,LOOP)==0&&noteTime(LOOP,LOOP)==1);assert(notePitch(60,48,72)==.5f);std::cout<<layouts<<" editor layouts; "<<notes<<" actual MIDI note coordinates passed.\n";}
