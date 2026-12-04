#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace eg {
struct CandyRGB { float r,g,b; };
struct CandyPalette { CandyRGB a,b,c; };
constexpr CandyRGB rgb(uint32_t n){return {float((n>>16)&255)/255.f,float((n>>8)&255)/255.f,float(n&255)/255.f};}
constexpr CandyPalette candy(uint32_t a,uint32_t b,uint32_t c){return {rgb(a),rgb(b),rgb(c)};}
inline CandyRGB blend(CandyRGB a,CandyRGB b,float t){return {a.r+(b.r-a.r)*t,a.g+(b.g-a.g)*t,a.b+(b.b-a.b)*t};}
inline CandyPalette blend(CandyPalette a,CandyPalette b,float t){return {blend(a.a,b.a,t),blend(a.b,b.b,t),blend(a.c,b.c,t)};}
enum class Mood { Edit, QuickStart, Generate, Evolve, Keep, Commit, Darker, Bounce, Soul, Space, Swing, Tension, Strip, Drive, Restore, Connect };
constexpr CandyPalette pagePalette(int page){switch(page){
 case 1:return candy(0x00e5ff,0x456cff,0x9366ff);
 case 2:return candy(0xa855f7,0xff4fbf,0x506eff);
 case 3:return candy(0x7b3cff,0x32edff,0xff4fbf);
 case 4:return candy(0x8255df,0x4c99ef,0xb76bff);
 case 5:return candy(0x2dd9e7,0x5375e9,0x99c8ff);
 default:return candy(0x00e5ff,0x9a55ff,0xff2d8a);}}
constexpr CandyPalette actionPalette(Mood mood){switch(mood){
 case Mood::QuickStart:return candy(0x36f3ff,0x8855ff,0xff4fbf);
 case Mood::Generate:return candy(0x6d5cff,0xff4fbf,0x36f3ff);
 case Mood::Evolve:return candy(0xc04dff,0xff4fbf,0x39c9ff);
 case Mood::Keep:return candy(0xf26bbb,0x9a55ff,0x5effcb);
 case Mood::Commit:return candy(0xd8f5ff,0x6d5cff,0xff79d0);
 case Mood::Darker:return candy(0x6747c8,0x5738a3,0xaf5eea);
 case Mood::Bounce:return candy(0x20e7eb,0x367cff,0x9762ff);
 case Mood::Soul:return candy(0xff63a9,0xb758ff,0x8199ff);
 case Mood::Space:return candy(0x5cefff,0x70a7ff,0xa28cff);
 case Mood::Swing:return candy(0x33dace,0xa073ff,0x78b5ff);
 case Mood::Tension:return candy(0xff3b98,0x8b45ff,0xea66d5);
 case Mood::Strip:return candy(0x728ac8,0x6657b8,0xa0a6db);
 case Mood::Drive:return candy(0xff63a0,0xff8165,0x9466ff);
 case Mood::Restore:return candy(0x64d8ff,0xb369ff,0xdf71ec);
 case Mood::Connect:return pagePalette(5);
 default:return candy(0x69dfff,0x9a70ff,0xe779ca);}}
struct CandyFrame { CandyPalette palette; float drift,pulse,bloom; bool motion; };
inline float smooth(float t){t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t);}
class Chameleon {
 int page=0; Mood mood=Mood::Edit; float age=99.f,elapsed=0.f; bool motion=true;
 CandyPalette current=pagePalette(0);
public:
 void setPage(int p){p=std::clamp(p,0,5);if(page!=p){page=p;age=99.f;if(!motion)current=pagePalette(page);}}
 void trigger(Mood m){mood=m;age=0.f;}
 bool isMotion()const{return motion;}
 void setMotion(bool on){motion=on;age=99.f;elapsed=0.f;if(!on)current=pagePalette(page);}
 CandyFrame advance(float dt,bool live,float phase){
  if(!motion)return {pagePalette(page),0.f,0.f,0.f,false};
  dt=std::isfinite(dt)?std::clamp(dt,0.f,.25f):0.f;
  age=std::min(99.f,age+dt);elapsed=std::fmod(elapsed+dt,10000.f);
  const float amount=smooth(age/.18f)*(1.f-smooth((age-.85f)/1.35f));
  current=blend(current,blend(pagePalette(page),actionPalette(mood),amount*.87f),1.f-std::exp(-dt/.19f));
  float pulse=0.f;if(live&&std::isfinite(phase)){const float beat=phase*16.f;const float frac=beat-std::floor(beat);pulse=std::exp(-5.f*frac);}
  return {current,std::sin(elapsed*.36f),pulse,amount,true};
 }
};
}
