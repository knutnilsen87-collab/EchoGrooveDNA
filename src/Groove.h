#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include "Harmony.h"
namespace eg {
constexpr int PPQ=480, STEP=120, BAR=1920, LOOP=7680, MAX=1024;
struct Config {
 int key=5, style=0, prog=0, voicing=2, rhythm=0, swing=56, energy=68, sync=60, length=58, velocity=80, movement=28, clearance=60, human=4;
 bool kickAware=true, lockBass=false, lockRhythm=false, lockChords=false, kickOut=false;
 uint32_t seed=20261204;
};
inline Config sanitize(Config s){s.key=std::clamp(s.key,0,11);s.style=std::clamp(s.style,0,2);s.prog=std::clamp(s.prog,0,PROGRESSION_COUNT-1);s.voicing=std::clamp(s.voicing,0,3);s.rhythm=std::clamp(s.rhythm,0,2);s.swing=std::clamp(s.swing,50,75);s.human=std::clamp(s.human,0,12);for(auto p:{&s.energy,&s.sync,&s.length,&s.velocity,&s.movement,&s.clearance})*p=std::clamp(*p,0,100);return s;}
struct Note {int tick=0,dur=0,pitch=0,vel=0,ch=1;};
struct Event {int tick=0,pitch=0,vel=0,ch=1;};
struct Pattern {std::array<Note,MAX> notes{};int n=0;std::array<Event,MAX*2> events{};int count=0;std::array<int,4> roots{},qualities{};};
inline int rootAt(int pc,int lo){return lo+((pc-lo)%12+12)%12;}
struct RNG{uint32_t state;double next(){uint32_t t=(state+=0x6D2B79F5u);t=(t^(t>>15))*(t|1u);t^=t+(t^(t>>7))*(t|61u);return double(t^(t>>14))/4294967296.0;}};
inline void append(Pattern& p,int t,int d,int n,int v,int ch){if(p.n<MAX){t=std::clamp(t,0,LOOP-2);p.notes[p.n++]={t,std::clamp(d,1,LOOP-t-1),std::clamp(n,0,127),std::clamp(v,1,127),ch};}}
inline void finish(Pattern& p){
 std::sort(p.notes.begin(),p.notes.begin()+p.n,[](auto a,auto b){if(a.tick!=b.tick)return a.tick<b.tick;if(a.ch!=b.ch)return a.ch<b.ch;return a.pitch<b.pitch;});
 std::array<std::array<int,128>,3> last{};for(auto& a:last)a.fill(-1);int n=0;
 for(int i=0;i<p.n;++i){auto e=p.notes[i];auto& prev=last[e.ch-1][e.pitch];if(prev>=0){auto& old=p.notes[prev];if(old.tick==e.tick)continue;old.dur=std::min(old.dur,e.tick-old.tick);}prev=n;p.notes[n++]=e;}p.n=n;p.count=0;
 for(int i=0;i<n;++i){auto e=p.notes[i];p.events[p.count++]={e.tick,e.pitch,e.vel,e.ch};p.events[p.count++]={e.tick+e.dur,e.pitch,0,e.ch};}
 std::sort(p.events.begin(),p.events.begin()+p.count,[](auto a,auto b){if(a.tick!=b.tick)return a.tick<b.tick;return (a.vel==0)>(b.vel==0);});
}
inline const char* chordName(int pc){static constexpr const char* names[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};return names[std::clamp(pc,0,11)];}
// Select a register-safe bass motive rather than independent random chord tones.
inline int bassPitch(int root,int quality,int style,int step,int ordinal,int movement,uint32_t seed){
 const int base=rootAt(root,28);
 if(ordinal==0)return base;
 RNG r{seed^0xAC21u};const int a=int(r.next()*100),b=int(r.next()*100);
 int interval=0;
 if(style==0){if((step==7||step==15)&&a<movement)interval=12;else if(step==11&&b<movement/2)interval=7;}
 else if(style==1){if((step==9||step==10)&&a<movement)interval=7;else if(step==14&&b<movement/2){interval=chordContains(root,quality,root+3)?3:chordContains(root,quality,root+4)?4:7;}}
 else if((step==6||step==14||step==15)&&a<movement)interval=12;
 int pitch=base+interval;if(interval==12&&pitch>47)return base-12;while(pitch>47)pitch-=12;return pitch;
}
inline Config selectGenre(Config raw,int genre){
 auto s=sanitize(raw);genre=std::clamp(genre,0,2);if(genre==s.style)return s;s.style=genre;
 if(!s.lockChords){s.prog=0;s.voicing=genre==0?2:genre==1?2:3;s.rhythm=genre==0?1:genre==1?0:2;}
 if(!s.lockBass){s.movement=genre==0?28:genre==1?38:22;if(!s.lockRhythm){s.sync=genre==0?64:genre==1?48:32;s.length=genre==0?48:genre==1?62:55;s.swing=genre==0?58:genre==1?55:51;}}
 return sanitize(s);
}
inline Pattern generate(Config raw,const Pattern* prior=nullptr){
 auto s=sanitize(raw);Pattern p;RNG rng{s.seed},bassRng{s.seed^0xA152u};
 const auto& prog=progression(s.style,s.prog);
 for(int b=0;b<4;++b){p.roots[b]=pc(prog.roots[b]+s.key);p.qualities[b]=prog.qualities[b];}
 if(prior&&s.lockChords){p.roots=prior->roots;p.qualities=prior->qualities;}
 const auto voices=voiceLoop(p.roots,p.qualities,s.style,s.voicing);
 // Sparse stabs, a swung response, or long phrases; alternate bars retain a motif.
 constexpr int chordHits[3][2][2][4]={
  {{{2,10,-1,-1},{2,7,14,-1}},{{3,10,-1,-1},{3,7,14,-1}}},
  {{{2,6,14,-1},{2,10,14,-1}},{{3,6,12,-1},{3,9,14,-1}}},
  {{{2,10,-1,-1},{2,10,-1,-1}},{{0,6,14,-1},{0,10,-1,-1}}}
 };
 constexpr int masks[3][2][8]={{{2,3,6,7,10,11,14,15},{2,3,6,7,10,14,15,-1}},{{2,6,9,10,14,-1,-1,-1},{2,6,9,10,14,15,-1,-1}},{{0,2,4,6,8,10,12,14},{0,2,4,6,8,10,12,14}}};
 for(int b=0;b<4;++b){
  int root=p.roots[b],q=p.qualities[b];const auto& v=voices[b];
  if(!(prior&&s.lockChords)){
   if(s.rhythm==2){for(int i=0;i<v.n;++i)append(p,b*BAR,BAR-48,v.notes[i],int(70+s.energy*.25),1);}
   else for(int j=0;j<4;++j){int step=chordHits[s.style][s.rhythm][b%2][j];if(step<0)break;
    int t=b*BAR+step*STEP+(step%2?int((2*s.swing/100.0-1)*STEP):0)+int((rng.next()*2-1)*s.human);
    t=std::clamp(t,b*BAR,(b+1)*BAR-2);
    const int d=s.style==0?(s.rhythm==1?96:132):s.style==1?(s.rhythm==1?144:224):360;
    for(int i=0;i<v.n;++i)append(p,t,std::min(d,(b+1)*BAR-t-1),v.notes[i],int((j==0?88:78)+s.energy*.15+(rng.next()-.5)*4),1);
   }
  }
  std::array<bool,16> hit{};for(int i:masks[s.style][b%2])if(i>=0)hit[i]=true;
  if(s.sync<30){hit.fill(false);for(int i:{2,6,10,14})hit[i]=true;}else if(s.sync>80){hit[5]=hit[13]=true;}
  int num=0;for(int step=0;step<16;++step){if(!hit[step]||(s.kickAware&&s.clearance>=50&&step%4==0))continue;
   int t=b*BAR+step*STEP+(step%2?int((2*s.swing/100.0-1)*STEP):0);if(s.kickAware&&step%4==1)t+=int(s.clearance*.25);
   int d=int(STEP*(.42+s.length/100.0*1.6));if(s.kickAware&&s.clearance>35)d=std::min(d,std::max(12,b*BAR+(step/4+1)*PPQ-t-int(s.clearance*.45)));
   int pitch=bassPitch(root,q,s.style,step,num++,s.movement,s.seed);
   append(p,t,std::min(d,(b+1)*BAR-t-1),pitch,int(40+s.velocity*.65+(step%4==2?7:0)+(bassRng.next()-.5)*8),2);
  }
 }
 if(prior&&s.lockChords)for(int i=0;i<prior->n;++i){auto e=prior->notes[i];if(e.ch==1)append(p,e.tick,e.dur,e.pitch,e.vel,1);}
 if(prior&&(s.lockBass||s.lockRhythm)){
  int keep=0;for(int i=0;i<p.n;++i)if(p.notes[i].ch!=2)p.notes[keep++]=p.notes[i];p.n=keep;
  int ord[4]{};for(int i=0;i<prior->n;++i){auto e=prior->notes[i];if(e.ch!=2)continue;
   const int bar=std::clamp(e.tick/BAR,0,3),step=std::clamp((e.tick%BAR)/STEP,0,15);
   const int pitch=s.lockBass?e.pitch:bassPitch(p.roots[bar],p.qualities[bar],s.style,step,ord[bar]++,s.movement,s.seed);
   append(p,e.tick,e.dur,pitch,e.vel,2);
  }}
 if(s.kickOut)for(int i=0;i<16;++i)append(p,i*PPQ,144,36,108,3);
 // Bass is monophonic; shorten its notes against next bass onset, including different pitches.
 std::sort(p.notes.begin(),p.notes.begin()+p.n,[](auto a,auto b){return a.tick<b.tick;});int prev=-1;for(int i=0;i<p.n;++i)if(p.notes[i].ch==2){if(prev>=0)p.notes[prev].dur=std::min(p.notes[prev].dur,std::max(1,p.notes[i].tick-p.notes[prev].tick-1));prev=i;}
 finish(p);return p;
}
enum Mutation{Darker,Bounce,Soul,Space,Swing,Tension,Strip,Drive,Generate};
// Quick Start stays inside the selected genre and avoids extreme random settings.
inline Config quickStart(Config raw,uint32_t entropy){
 auto s=sanitize(raw);RNG r{s.seed^entropy^0x9e3779b9u};s.seed+=0x9e3779b9u;s.seed^=entropy;
 if(!s.lockChords){int next=int(r.next()*(PROGRESSION_COUNT-1));s.prog=next+(next>=s.prog);
  const float v=float(r.next()),rh=float(r.next());
  s.voicing=s.style==0?(v<.65f?2:0):s.style==1?(v<.65f?2:3):(v<.7f?3:0);
  s.rhythm=s.style==0?(rh<.7f?1:0):s.style==1?(rh<.7f?0:1):(rh<.8f?2:0);
 }
 if(!s.lockBass){s.movement=(s.style==0?20:s.style==1?28:12)+int(r.next()*24);if(!s.lockRhythm){s.sync=(s.style==0?48:s.style==1?36:30)+int(r.next()*25);s.length=(s.style==0?40:s.style==1?50:45)+int(r.next()*23);}}
 return sanitize(s);
}
inline Config mutate(Config s,Mutation m){
 if(m==Generate)return quickStart(s,s.seed^0xD1B54A35u);
 s.seed+=0x9e3779b9u;
 switch(m){case Darker:if(!s.lockChords){s.voicing=2;s.prog=1;}break;
 case Bounce:s.sync+=12;s.movement+=8;break;
 case Soul:if(!s.lockChords)s.voicing=(s.voicing==2?3:2);break;
 case Space:s.clearance+=20;s.length-=10;s.kickAware=true;break;
 case Swing:s.swing+=4;break;
 case Tension:if(!s.lockChords)s.prog=s.style==0?5:s.style==1?5:2;break;
 case Strip:s.sync-=25;if(!s.lockChords)s.rhythm=0;break;
 case Drive:s.energy+=10;s.length+=10;break;case Generate:break;}
 return sanitize(s);
}
// Sample-accurate conversion in host PPQ. Half-open intervals avoid duplicate boundary events.
template<class F> inline void schedule(const Pattern& p,double tickStart,double ticksPerSample,int samples,F&& emit){if(!std::isfinite(tickStart)||!std::isfinite(ticksPerSample)||ticksPerSample<=0||samples<=0)return;double end=tickStart+ticksPerSample*samples;if(!std::isfinite(end)||end-tickStart>LOOP*4)return;auto a=(int64_t)std::floor(tickStart/LOOP),z=(int64_t)std::floor(end/LOOP);for(auto cycle=a;cycle<=z;++cycle){double base=double(cycle)*LOOP;for(int i=0;i<p.count;++i){auto e=p.events[i];double t=base+e.tick;if(t>=tickStart-1e-7&&t<end-1e-7){int offset=std::clamp(int(std::llround((t-tickStart)/ticksPerSample)),0,samples-1);emit(e,offset);}}}}
}
