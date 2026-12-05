#pragma once
#include "Groove.h"
namespace eg {
// Performance controls are independent of generation, locks and host tempo.
struct LaneMix {
 bool chords=true,bass=true;
 int chordOct=0,bassOct=0;
 bool enabled(int ch)const noexcept{return ch==1?chords:ch==2?bass:ch==3?chords&&bass:false;}
 int octave(int ch)const noexcept{return ch==1?std::clamp(chordOct,-2,2):ch==2?std::clamp(bassOct,-2,2):0;}
 void toggle(int ch)noexcept{if(ch==1)chords=!chords;else if(ch==2)bass=!bass;}
 void shift(int ch,int delta)noexcept{if(ch==1)chordOct=std::clamp(octave(ch)+delta,-2,2);else if(ch==2)bassOct=std::clamp(octave(ch)+delta,-2,2);}
 unsigned pack()const noexcept{return unsigned(chords)|(unsigned(bass)<<1)|(unsigned(octave(1)+2)<<2)|(unsigned(octave(2)+2)<<5);}
 static LaneMix unpack(unsigned v)noexcept{return {bool(v&1u),bool(v&2u),std::clamp(int((v>>2)&7u)-2,-2,2),std::clamp(int((v>>5)&7u)-2,-2,2)};}
};
inline int mixedPitch(int pitch,int ch,LaneMix m)noexcept{int n=pitch+12*m.octave(ch);return n>=0&&n<=127?n:-1;}
inline bool mixEvent(Event& e,LaneMix m)noexcept{if(!m.enabled(e.ch))return false;int n=mixedPitch(e.pitch,e.ch,m);if(n<0)return false;e.pitch=n;return true;}
inline unsigned changedLanes(LaneMix old,LaneMix next)noexcept{
 unsigned mask=0;for(int ch=1;ch<=3;++ch)if(old.enabled(ch)!=next.enabled(ch)||(next.enabled(ch)&&old.octave(ch)!=next.octave(ch)))mask|=1u<<(ch-1);return mask;
}
inline bool hasMixedNotes(const Pattern& p,LaneMix m)noexcept{
 for(int i=0;i<p.n;++i){auto n=p.notes[i];if(m.enabled(n.ch)&&mixedPitch(n.pitch,n.ch,m)>=0)return true;}return false;
}
}
