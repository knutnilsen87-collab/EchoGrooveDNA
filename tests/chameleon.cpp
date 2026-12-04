#include "Chameleon.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
using namespace eg;
static float distance(CandyPalette a,CandyPalette b){return std::abs(a.a.r-b.a.r)+std::abs(a.a.g-b.a.g)+std::abs(a.a.b-b.a.b)+std::abs(a.b.r-b.b.r)+std::abs(a.b.g-b.b.g)+std::abs(a.b.b-b.b.b)+std::abs(a.c.r-b.c.r)+std::abs(a.c.g-b.c.g)+std::abs(a.c.b-b.c.b);}
static void valid(CandyFrame f){for(auto col:{f.palette.a,f.palette.b,f.palette.c})for(float v:{col.r,col.g,col.b})assert(std::isfinite(v)&&v>=0.f&&v<=1.f);assert(std::isfinite(f.drift)&&std::abs(f.drift)<=1.f);assert(f.pulse>=0.f&&f.pulse<=1.f);assert(f.bloom>=0.f&&f.bloom<=1.f);}
int main(){Chameleon c;auto start=c.advance(0,false,0);assert(distance(start.palette,pagePalette(0))==0);for(int p=0;p<6;++p){c.setPage(p);for(int i=0;i<180;++i)valid(c.advance(1.f/60,false,0));assert(distance(c.advance(0,false,0).palette,pagePalette(p))<.001f);for(int m=0;m<16;++m){c.trigger(static_cast<Mood>(m));auto before=c.advance(0,false,0);auto first=c.advance(1.f/60,false,0);assert(distance(before.palette,first.palette)<.1f);for(int i=0;i<45;++i)valid(c.advance(1.f/60,true,float(i)/45));auto active=c.advance(0,true,0);assert(active.bloom>.95f&&active.pulse==1.f);for(int i=0;i<240;++i)valid(c.advance(1.f/60,false,0));auto settled=c.advance(0,false,0);assert(settled.bloom==0&&settled.pulse==0);assert(distance(settled.palette,pagePalette(p))<.001f);}}
 c.setMotion(false);c.trigger(Mood::Drive);c.setPage(2);auto calm=c.advance(.2f,true,0);assert(!calm.motion&&calm.drift==0&&calm.pulse==0&&calm.bloom==0&&distance(calm.palette,pagePalette(2))==0);c.setMotion(true);valid(c.advance(std::numeric_limits<float>::quiet_NaN(),true,std::numeric_limits<float>::quiet_NaN()));valid(c.advance(100.f,true,-.5f));std::cout<<"96 page/action transitions, easing, return to page, transport pulse, finite colors and calm mode passed.\n";}
