#include "Groove.h"
#include <cassert>
#include <iostream>
#include <vector>
using namespace eg;
int main(){int combinations=0;for(int s=0;s<3;s++)for(int k=0;k<12;k++)for(int p=0;p<PROGRESSION_COUNT;p++)for(int v=0;v<4;v++){Config c;c.style=s;c.key=k;c.prog=p;c.voicing=v;c.kickOut=true;auto a=generate(c);assert(a.n>0&&a.count==a.n*2);assert(a.roots[0]==k);int active[3][128]{};for(int i=0;i<a.count;i++){auto e=a.events[i];assert(e.tick>=0&&e.tick<LOOP);auto& n=active[e.ch-1][e.pitch];if(e.vel){assert(n==0);n=1;}else{assert(n==1);n=0;}}for(auto& ch:active)for(int n:ch)assert(n==0);combinations++;}
 // Check actual harmonic content, not only event pairing, across all genres.
 int checked=0;float costSum=0;
 for(int style=0;style<3;++style)for(int key=0;key<12;++key)for(int pr=0;pr<PROGRESSION_COUNT;++pr)for(int mode=0;mode<4;++mode){
  Config c;c.style=style;c.key=key;c.prog=pr;c.voicing=mode;c.rhythm=style==2?2:style==0?1:0;c.movement=40;c.seed=100+pr;
  auto a=generate(c);auto v=voiceLoop(a.roots,a.qualities,style,mode);float cost=0,naive=0;std::array<VoicingSet,4> sets{};
  for(int b=0;b<4;++b)sets[b]=candidates(a.roots[b],a.qualities[b],style,mode);
  for(int b=0;b<4;++b){assert(v[b].n>=3&&v[b].n<=5);cost+=v[b].cost+transition(v[b],v[(b+1)%4]);naive+=sets[b].list[0].cost+transition(sets[b].list[0],sets[(b+1)%4].list[0]);}
  assert(cost<=naive+.001f);costSum+=cost;
  int bassCount[4]{},rootCount[4]{},chordCount[4]{};
  for(int i=0;i<a.n;++i){auto n=a.notes[i];int bar=n.tick/BAR;assert(bar>=0&&bar<4);assert(n.tick+n.dur<(bar+1)*BAR);
   if(n.ch==1){assert(n.pitch>=52&&n.pitch<=81);assert(chordContains(a.roots[bar],a.qualities[bar],n.pitch));++chordCount[bar];}
   if(n.ch==2){assert(n.pitch>=24&&n.pitch<=47);assert(chordContains(a.roots[bar],a.qualities[bar],n.pitch));if(!bassCount[bar])assert(pc(n.pitch)==a.roots[bar]);++bassCount[bar];if(pc(n.pitch)==a.roots[bar])++rootCount[bar];}
  }
  for(int b=0;b<4;++b){assert(chordCount[b]>=3&&bassCount[b]>0);assert(rootCount[b]*2>=bassCount[b]);}
  ++checked;
 }
 assert(progression(0,0).roots!=progression(1,0).roots&&progression(1,0).roots!=progression(2,0).roots);
 for(int style=0;style<3;++style){Config q;q=selectGenre(q,style);q.style=style;for(uint32_t i=0;i<1000;++i){auto old=q;q=quickStart(q,i*1779033703u);assert(q.style==style&&q.key==old.key&&q.prog!=old.prog);auto a=generate(q);assert(a.roots[0]==q.key&&a.count==2*a.n);assert(a.roots!=generate(old).roots||a.qualities!=generate(old).qualities);}}
 {Config q;auto a=generate(q);q.lockBass=true;q.lockChords=true;q.lockRhythm=true;auto c=selectGenre(q,2);auto b=generate(c,&a);assert(b.roots==a.roots&&b.qualities==a.qualities&&b.n==a.n);for(int i=0;i<a.n;++i){auto x=a.notes[i],y=b.notes[i];assert(x.tick==y.tick&&x.dur==y.dur&&x.pitch==y.pitch&&x.vel==y.vel&&x.ch==y.ch);}}
 {Config q;q.lockRhythm=true;auto a=generate(q);q=selectGenre(q,1);auto b=generate(q,&a);std::vector<int> times1,times2;for(int i=0;i<a.n;++i)if(a.notes[i].ch==2)times1.push_back(a.notes[i].tick);for(int i=0;i<b.n;++i)if(b.notes[i].ch==2){auto n=b.notes[i];times2.push_back(n.tick);assert(chordContains(b.roots[n.tick/BAR],b.qualities[n.tick/BAR],n.pitch));}assert(times1==times2);}
 std::cout<<checked<<" harmonic / register / root-anchor / loop voice-leading checks, 3000 genre-specific Quick Starts and genre lock checks passed.\n";
 Config c;auto a=generate(c);auto b=generate(c);assert(a.count==b.count);for(int i=0;i<a.count;i++)assert(a.events[i].tick==b.events[i].tick&&a.events[i].pitch==b.events[i].pitch&&a.events[i].vel==b.events[i].vel);c.lockBass=true;c.lockChords=true;auto m=mutate(c,Generate);auto x=generate(m,&a);assert(x.n==a.n);for(int i=0;i<x.n;i++){assert(a.notes[i].pitch==x.notes[i].pitch&&a.notes[i].tick==x.notes[i].tick);}c.lockBass=false;c.lockRhythm=true;c.lockChords=false;x=generate(mutate(c,Bounce),&a);std::vector<int> aa,bb;for(int i=0;i<a.n;i++)if(a.notes[i].ch==2)aa.push_back(a.notes[i].tick);for(int i=0;i<x.n;i++)if(x.notes[i].ch==2)bb.push_back(x.notes[i].tick);assert(aa==bb);
 int events=0;for(int t=0;t<LOOP;t+=64)schedule(a,t,1,std::min(64,LOOP-t),[&](Event,int off){assert(off>=0&&off<64);events++;});assert(events==a.count);events=0;schedule(a,LOOP-32,1,64,[&](Event,int){events++;});int expected=0;for(int i=0;i<a.count;i++)if(a.events[i].tick>=LOOP-32||a.events[i].tick<32)expected++;assert(events==expected);
 Config safe;safe.style=2;safe.clearance=100;safe.kickAware=true;auto y=generate(safe);for(int i=0;i<y.n;i++)if(y.notes[i].ch==2){auto n=y.notes[i];assert(n.tick%PPQ>0);assert(n.tick+n.dur<((n.tick/PPQ)+1)*PPQ);}// Each unlocked Quick Start changes the progression; locks remain authoritative.
 Config q;for(uint32_t i=0;i<1000;++i){auto prev=q;auto before=generate(prev);q=quickStart(q,i*2654435761u);assert(q.prog!=prev.prog&&q.prog>=0&&q.prog<PROGRESSION_COUNT);assert(q.key==prev.key&&q.style==prev.style);auto after=generate(q,&before);assert(after.roots!=before.roots);assert(after.n>0&&after.count==after.n*2);}
 q.lockChords=true;q.lockBass=true;q.lockRhythm=true;auto before=generate(q);auto next=quickStart(q,44);auto after=generate(next,&before);assert(next.prog==q.prog&&next.voicing==q.voicing&&next.rhythm==q.rhythm&&next.lockChords&&next.lockBass&&next.lockRhythm);assert(before.n==after.n);for(int i=0;i<before.n;++i){auto a1=before.notes[i],a2=after.notes[i];assert(a1.tick==a2.tick&&a1.dur==a2.dur&&a1.pitch==a2.pitch&&a1.vel==a2.vel&&a1.ch==a2.ch);}
 std::cout<<"1000 Quick Start variants and lock preservation passed.\n";std::cout<<combinations<<" configurations; deterministic generation, balanced note pairs, locks, kick space, block and loop boundary scheduling passed.\n";}
