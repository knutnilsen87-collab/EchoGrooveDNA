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
// Reference: automotive candy paint over silver, metallic and black bases.
// Approximate screen colors, not calibrated paint specifications.
namespace candyCoat {
constexpr uint32_t silver=0xb7c6d6, smoke=0x394653, gold=0xd3a222, yellow=0xb9ac20,
 copper=0xc04b19, red=0xb92732, burgundy=0x79112f, magenta=0xb12779,
 violet=0x791ac6, green=0x459e24, emerald=0x167747, teal=0x298c95,
 sky=0x3696cb, cobalt=0x2859bd, sapphire=0x242fa0;
}
constexpr CandyPalette pagePalette(int page){using namespace candyCoat;switch(page){
 case 1:return candy(teal,cobalt,sapphire);
 case 2:return candy(magenta,violet,burgundy);
 case 3:return candy(violet,teal,magenta);
 case 4:return candy(gold,emerald,smoke);
 case 5:return candy(silver,smoke,teal);
 default:return candy(teal,violet,magenta);}}
constexpr CandyPalette actionPalette(Mood mood){using namespace candyCoat;switch(mood){
 case Mood::QuickStart:return candy(gold,copper,magenta);
 case Mood::Generate:return candy(cobalt,violet,teal);
 case Mood::Evolve:return candy(emerald,teal,violet);
 case Mood::Keep:return candy(gold,green,silver);
 case Mood::Commit:return candy(silver,cobalt,gold);
 case Mood::Darker:return candy(burgundy,smoke,sapphire);
 case Mood::Bounce:return candy(sky,teal,cobalt);
 case Mood::Soul:return candy(magenta,burgundy,gold);
 case Mood::Space:return candy(silver,teal,sky);
 case Mood::Swing:return candy(green,teal,yellow);
 case Mood::Tension:return candy(red,burgundy,violet);
 case Mood::Strip:return candy(silver,smoke,sapphire);
 case Mood::Drive:return candy(copper,red,gold);
 case Mood::Restore:return candy(sapphire,violet,magenta);
 case Mood::Connect:return pagePalette(5);
 default:return candy(teal,cobalt,violet);}}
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
