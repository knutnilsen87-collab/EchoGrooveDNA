#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
namespace eg {
constexpr int PPQ=480, STEP=120, BAR=1920, LOOP=7680, MAX=1024;
constexpr int PROGRESSION_COUNT=12;
struct Config {
 int key=5, style=0, prog=0, voicing=2, rhythm=0, swing=56, energy=68, sync=60, length=58, velocity=80, movement=54, clearance=60, human=4;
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
inline const char* qualityName(int q){static constexpr const char* names[]={"m9","maj9","6/9","13"};return names[std::clamp(q,0,3)];}
inline Pattern generate(Config raw,const Pattern* prior=nullptr){
 auto s=sanitize(raw);Pattern p;RNG rng{s.seed}, bassRng{s.seed^0xA152u};
 // Relative minor-key roots; preserve the original first three preset indices.
 constexpr int roots[PROGRESSION_COUNT][4]={{0,8,3,10},{0,0,5,5},{0,5,10,7},{0,3,8,7},{0,10,8,10},{0,5,8,7},{0,8,5,10},{0,3,10,5},{0,7,8,5},{0,5,0,10},{0,8,10,7},{0,10,5,0}};
 constexpr int qualities[PROGRESSION_COUNT][4]={{0,1,1,2},{0,0,0,0},{0,3,1,0},{0,1,1,3},{0,2,1,2},{0,0,1,3},{0,1,0,2},{0,1,2,0},{0,0,1,0},{0,0,0,2},{0,1,2,3},{0,2,0,0}};
 constexpr int intervals[4][5]={{0,3,7,10,14},{0,4,7,11,14},{0,4,7,9,14},{0,4,7,10,14}};
 for(int b=0;b<4;b++){p.roots[b]=(roots[s.prog][b]-roots[s.prog][0]+s.key+12)%12;p.qualities[b]=qualities[s.prog][b];}
 if(prior&&s.lockChords){p.roots=prior->roots;p.qualities=prior->qualities;}
 for(int b=0;b<4;b++){
  int pc=p.roots[b],q=p.qualities[b], low=rootAt(pc,36), high=rootAt(pc,50);std::array<int,6> v{};int nv=5;
  switch(s.voicing){case 0:v={high,high+intervals[q][1],high+7,high+intervals[q][3],high+14,0};break;case 1:v={low,low+7,low+12+intervals[q][3],low+26,low+24+intervals[q][1],low+33};nv=q==3?6:5;break;case 2:{nv=4;v={high+intervals[q][1],high+7,high+intervals[q][3],high+14,0,0};break;}default:v={low,high+intervals[q][1],high+7,high+intervals[q][3],high+14,0};break;}
  const int hits[3][4]={{2,6,10,14},{3,6,10,14},{0,-1,-1,-1}};
  if(!(prior&&s.lockChords))for(int j=0;j<4&&hits[s.rhythm][j]>=0;++j){int step=hits[s.rhythm][j];int t=b*BAR+step*STEP+(step%2?int((2*s.swing/100.0-1)*STEP):0)+int((rng.next()*2-1)*s.human);int d=s.rhythm==2?1240:(s.rhythm==1?108:162);for(int i=0;i<nv;++i)append(p,t,d,v[i],int((94+(j%2==0?8:0))*(.65+s.energy/200.0)),1);}
  // Three rhythm families, ported from the Lab v0.2 masks.
  constexpr int masks[3][2][8]={{{2,3,6,7,10,11,14,15},{1,3,6,9,10,14,-1,-1}},{{2,6,9,14,-1,-1,-1,-1},{2,5,10,14,-1,-1,-1,-1}},{{0,2,4,6,8,10,12,14},{2,6,10,14,-1,-1,-1,-1}}};
  std::array<bool,16> hit{};for(int i:masks[s.style][b%2])if(i>=0)hit[i]=true;if(s.sync<30){hit.fill(false);for(int i:{2,6,10,14})hit[i]=true;}else if(s.sync>80){hit[5]=hit[13]=true;}
  int num=0;for(int step=0;step<16;++step){if(!hit[step]||(s.kickAware&&s.clearance>=50&&step%4==0))continue;int t=b*BAR+step*STEP+(step%2?int((2*s.swing/100.0-1)*STEP):0);if(s.kickAware&&step%4==1)t+=int(s.clearance*.25);int d=int(STEP*(.42+s.length/100.0*1.6));if(s.kickAware&&s.clearance>35)d=std::min(d,std::max(12,b*BAR+(step/4+1)*PPQ-t-int(s.clearance*.45)));int interval=(num++==0||bassRng.next()*100>s.movement)?0:intervals[q][int(bassRng.next()*4)];int pitch=rootAt(pc,29)+interval;if(pitch>47)pitch-=12;append(p,t,d,pitch,int(45+s.velocity*.65+(bassRng.next()-.5)*12),2);}
 }
 if(prior&&s.lockChords)for(int i=0;i<prior->n;++i){auto e=prior->notes[i];if(e.ch==1)append(p,e.tick,e.dur,e.pitch,e.vel,1);}
 if(prior&&(s.lockBass||s.lockRhythm)){
  std::array<Note,MAX> fresh{};int f=0,keep=0;for(int i=0;i<p.n;++i){auto e=p.notes[i];if(e.ch==2)fresh[f++]=e;else p.notes[keep++]=e;}p.n=keep;int ix=0;for(int i=0;i<prior->n;++i){auto e=prior->notes[i];if(e.ch!=2)continue;int pitch=s.lockBass||!f?e.pitch:fresh[ix++%f].pitch;append(p,e.tick,e.dur,pitch,e.vel,2);}}
 if(s.kickOut)for(int i=0;i<16;++i)append(p,i*PPQ,144,36,108,3);
 // Bass is monophonic; shorten its notes against next bass onset, including different pitches.
 std::sort(p.notes.begin(),p.notes.begin()+p.n,[](auto a,auto b){return a.tick<b.tick;});int prev=-1;for(int i=0;i<p.n;++i)if(p.notes[i].ch==2){if(prev>=0)p.notes[prev].dur=std::min(p.notes[prev].dur,std::max(1,p.notes[i].tick-p.notes[prev].tick-1));prev=i;}
 finish(p);return p;
}
enum Mutation{Darker,Bounce,Soul,Space,Swing,Tension,Strip,Drive,Generate};
inline Config mutate(Config s,Mutation m){s.seed+=0x9e3779b9u;switch(m){case Darker:if(!s.lockChords){s.voicing=2;s.prog=1;}break;case Bounce:s.sync+=15;s.movement+=10;break;case Soul:if(!s.lockChords)s.voicing=(s.voicing+1)%4;break;case Space:s.clearance+=20;s.length-=10;s.kickAware=true;break;case Swing:s.swing+=4;break;case Tension:if(!s.lockChords)s.prog=(s.prog+1)%PROGRESSION_COUNT;break;case Strip:s.sync-=25;if(!s.lockChords)s.rhythm=0;break;case Drive:s.energy+=10;s.length+=10;break;case Generate:if(!s.lockChords){s.prog=(s.prog+1)%PROGRESSION_COUNT;s.voicing=(s.voicing+1)%4;s.rhythm=(s.rhythm+1)%3;}s.sync=35+s.seed%50;s.movement=30+(s.seed>>8)%60;break;}return sanitize(s);}
// Quick Start: vary the progression and phrasing, retain key, style and locks.
inline Config quickStart(Config raw,uint32_t entropy){
 auto s=sanitize(raw);RNG r{s.seed^entropy^0x9e3779b9u};
 s.seed+=0x9e3779b9u; s.seed^=entropy;
 if(!s.lockChords){int next=int(r.next()*(PROGRESSION_COUNT-1));s.prog=next+(next>=s.prog);s.voicing=int(r.next()*4);s.rhythm=int(r.next()*3);}
 if(!s.lockBass){s.movement=35+int(r.next()*51);if(!s.lockRhythm){s.sync=38+int(r.next()*49);s.length=35+int(r.next()*41);}}
 return sanitize(s);
}
// Sample-accurate conversion in host PPQ. Half-open intervals avoid duplicate boundary events.
template<class F> inline void schedule(const Pattern& p,double tickStart,double ticksPerSample,int samples,F&& emit){if(!std::isfinite(tickStart)||!std::isfinite(ticksPerSample)||ticksPerSample<=0||samples<=0)return;double end=tickStart+ticksPerSample*samples;if(!std::isfinite(end)||end-tickStart>LOOP*4)return;auto a=(int64_t)std::floor(tickStart/LOOP),z=(int64_t)std::floor(end/LOOP);for(auto cycle=a;cycle<=z;++cycle){double base=double(cycle)*LOOP;for(int i=0;i<p.count;++i){auto e=p.events[i];double t=base+e.tick;if(t>=tickStart-1e-7&&t<end-1e-7){int offset=std::clamp(int(std::llround((t-tickStart)/ticksPerSample)),0,samples-1);emit(e,offset);}}}}
}
