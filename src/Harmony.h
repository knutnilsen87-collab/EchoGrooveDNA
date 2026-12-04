#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <initializer_list>
namespace eg {
// The first four IDs are stable for saved v0.3.x projects.
enum Quality { Min9, Maj9, SixNine, Dom13, Min7, Minor, Major, MinAdd9, MajAdd9, Sus2, Dom7, Min11, Maj7, Sus4, QUALITY_COUNT };
struct ChordShape { const char* suffix; std::array<int,6> tones; int count; bool rootless; };
// Essential colour tones first, optional fifths last. All pitches are semitones.
inline constexpr ChordShape shapes[QUALITY_COUNT]={
 {"m9",{0,3,10,14,7,0},5,true}, {"maj9",{0,4,11,14,7,0},5,true},
 {"6/9",{0,4,9,14,7,0},5,false}, {"13",{0,4,10,21,14,7},6,true},
 {"m7",{0,3,10,7,0,0},4,true}, {"m",{0,3,7,0,0,0},3,false},
 {"",{0,4,7,0,0,0},3,false}, {"m(add9)",{0,3,7,14,0,0},4,false},
 {"add9",{0,4,7,14,0,0},4,false}, {"sus2",{0,2,7,0,0,0},3,false},
 {"7",{0,4,10,7,0,0},4,true}, {"m11",{0,3,10,17,14,7},6,true},
 {"maj7",{0,4,11,7,0,0},4,true}, {"sus4",{0,5,7,0,0,0},3,false}
};
inline const char* qualityName(int q){return shapes[std::clamp(q,0,int(QUALITY_COUNT)-1)].suffix;}
struct Progression { const char* name; std::array<int,4> roots, qualities; };
// Relative to the selected minor tonic. Tech: vamps/stabs; Deep: seventh/ninth
// harmony; Melodic: minor/modal triads/add9. V7 is deliberate harmonic-minor tension.
inline constexpr int PROGRESSION_COUNT=12;
inline constexpr Progression bank[3][PROGRESSION_COUNT]={
 {
  {"Warehouse Vamp",{0,0,0,5},{Min7,Min7,Min7,Min7}},
  {"Midnight Stab",{0,0,0,0},{Min7,Min7,Min7,Min7}},
  {"Dark Bounce",{0,0,10,10},{Minor,Minor,Major,Major}},
  {"Dorian Afterhours",{0,0,5,5},{Min7,Min7,Dom7,Dom7}},
  {"Late Night",{0,0,8,8},{Min7,Min7,Maj7,Maj7}},
  {"Pressure",{0,0,7,7},{Minor,Minor,Dom7,Dom7}},
  {"Underground",{0,5,0,5},{Min7,Min7,Min7,Min7}},
  {"Backroom",{0,10,0,10},{Minor,Major,Minor,Major}},
  {"Suspended Groove",{0,0,3,0},{Min7,Min7,Major,Min7}},
  {"Offbeat Soul",{0,0,5,10},{Min7,Min7,Min7,Major}},
  {"Night Shift",{0,8,0,8},{Minor,Major,Minor,Major}},
  {"Gated Tension",{0,0,10,7},{Minor,Minor,Major,Dom7}}
 },{
  {"Blue Velvet",{0,5,8,10},{Min9,Min9,Maj9,SixNine}},
  {"Minor Soul",{0,0,5,5},{Min9,Min9,Min11,Min11}},
  {"Dorian Lift",{0,5,0,10},{Min9,Dom13,Min9,Maj7}},
  {"Nocturnal Lift",{0,3,8,7},{Min9,Maj9,Maj9,Dom7}},
  {"After Hours",{0,10,8,10},{Min11,SixNine,Maj9,SixNine}},
  {"Soul Resolve",{0,5,8,7},{Min9,Min11,Maj7,Dom7}},
  {"Midnight Steps",{0,8,5,10},{Min9,Maj9,Min9,SixNine}},
  {"Velvet Motion",{0,3,10,5},{Min9,Maj9,SixNine,Min11}},
  {"Dark Orbit",{0,7,8,5},{Min9,Min7,Maj9,Min11}},
  {"Hypnotic Soul",{0,5,0,0},{Min9,Min11,Min9,Min9}},
  {"Blues Resolve",{0,8,10,7},{Min9,Maj9,SixNine,Dom13}},
  {"Late Return",{0,10,5,0},{Min9,SixNine,Min11,Min9}}
 },{
  {"Dark Horizon",{0,8,3,10},{MinAdd9,MajAdd9,Major,Major}},
  {"Hypnotic Pedal",{0,0,0,0},{Minor,Minor,Minor,Minor}},
  {"Rising Tension",{0,5,8,7},{Minor,Minor,Major,Dom7}},
  {"Nightfall",{0,3,8,10},{MinAdd9,Major,MajAdd9,Major}},
  {"Shadow Pulse",{0,10,8,10},{Minor,Major,Major,Sus2}},
  {"Afterlight",{0,5,3,10},{MinAdd9,Minor,MajAdd9,Major}},
  {"Deep Orbit",{0,8,5,10},{Minor,MajAdd9,MinAdd9,Major}},
  {"Gravity",{0,3,10,5},{Minor,Major,Sus2,Minor}},
  {"Eclipse",{0,7,8,5},{MinAdd9,Minor,Major,Minor}},
  {"Still Motion",{0,5,0,10},{Minor,MinAdd9,Minor,Major}},
  {"Terminal Light",{0,8,10,7},{MinAdd9,Major,Major,Dom7}},
  {"Return",{0,10,5,0},{Minor,Major,Minor,MinAdd9}}
 }
};
inline const Progression& progression(int style,int index){return bank[std::clamp(style,0,2)][std::clamp(index,0,PROGRESSION_COUNT-1)];}
inline const char* genreName(int style){static constexpr const char* names[]={"Tech House","Deep House","Melodic Techno"};return names[std::clamp(style,0,2)];}
inline const char* genreHint(int style){static constexpr const char* hints[]={"Sparse stabs / rolling bass","Soulful voicings / deep swing","Long harmonies / hypnotic pulse"};return hints[std::clamp(style,0,2)];}
inline int pc(int n){return (n%12+12)%12;}
inline bool chordContains(int root,int quality,int pitch){const auto& s=shapes[std::clamp(quality,0,int(QUALITY_COUNT)-1)];for(int i=0;i<s.count;++i)if(pc(root+s.tones[i])==pc(pitch))return true;return false;}
struct Voicing { std::array<int,5> notes{}; int n=0; float cost=0; };
struct VoicingSet { std::array<Voicing,16> list{}; int n=0; };
inline float intrinsic(const Voicing& v,int style,int mode){
 float mean=0;for(int i=0;i<v.n;++i)mean+=v.notes[i];mean/=v.n;
 const int span=v.notes[v.n-1]-v.notes[0];
 const float target=style==0?63.f:style==1?66.f:65.f;
 const int idealSpan=mode==1?19:mode==0?9:mode==2?12:15;
 float score=.24f*std::abs(mean-target)+.19f*std::abs(span-idealSpan);
 for(int i=1;i<v.n;++i){int gap=v.notes[i]-v.notes[i-1];if(gap==1)score+=v.notes[i-1]<60?7.f:2.f;if(gap>12)score+=.45f*(gap-12);}
 if(v.notes[0]<55)score+=(55-v.notes[0])*.3f;
 return score;
}
inline void insertCandidate(VoicingSet& out,Voicing v){
 for(int i=0;i<out.n;++i)if(out.list[i].n==v.n&&out.list[i].notes==v.notes)return;
 int at=0;while(at<out.n&&out.list[at].cost<=v.cost)++at;if(at>=int(out.list.size()))return;
 if(out.n<int(out.list.size()))++out.n;
 for(int i=out.n-1;i>at;--i)out.list[i]=out.list[i-1];out.list[at]=v;
}
inline void enumerateVoicings(VoicingSet& out,Voicing& work,const std::array<int,5>& pcs,int i,int n,int style,int mode){
 if(i==n){auto v=work;v.n=n;std::sort(v.notes.begin(),v.notes.begin()+n);v.cost=intrinsic(v,style,mode);insertCandidate(out,v);return;}
 for(int pitch=52;pitch<=81;++pitch)if(pc(pitch)==pcs[i]){work.notes[i]=pitch;enumerateVoicings(out,work,pcs,i+1,n,style,mode);}
}
inline VoicingSet candidates(int root,int quality,int style,int mode){
 const auto& shape=shapes[std::clamp(quality,0,int(QUALITY_COUNT)-1)];
 int start=(mode==2&&shape.rootless)?1:0;
 // Include the characteristic 7th/extension, omit dispensable fifths first.
 int limit=style==1&&(mode==1||mode==3)?5:4;
 int n=std::min(limit,shape.count-start);
 if(style==0&&mode==0&&shape.count==4&&shape.rootless)n=3;
 std::array<int,5> pcs{};for(int i=0;i<n;++i)pcs[i]=pc(root+shape.tones[i+start]);
 Voicing work;VoicingSet out;enumerateVoicings(out,work,pcs,0,n,style,mode);return out;
}
inline float transition(const Voicing& a,const Voicing& b){
 float cost=0;
 if(a.n==b.n){for(int i=0;i<a.n;++i){int d=std::abs(a.notes[i]-b.notes[i]);cost+=float(d)+1.4f*std::max(0,d-5);}}
 else {for(const auto* v:{&a,&b}){auto* other=v==&a?&b:&a;for(int i=0;i<v->n;++i){int d=99;for(int j=0;j<other->n;++j)d=std::min(d,std::abs(v->notes[i]-other->notes[j]));cost+=.6f*d;}}cost+=2.f*std::abs(a.n-b.n);}
 return cost+.45f*std::abs(a.notes[a.n-1]-b.notes[b.n-1]);
}
// Solve all four chords as a loop, including the return from bar 4 to bar 1.
inline std::array<Voicing,4> voiceLoop(const std::array<int,4>& roots,const std::array<int,4>& qualities,int style,int mode){
 std::array<VoicingSet,4> sets{};for(int b=0;b<4;++b)sets[b]=candidates(roots[b],qualities[b],style,mode);
 std::array<Voicing,4> best{};float bestCost=std::numeric_limits<float>::infinity();
 for(int first=0;first<sets[0].n;++first){float dp[4][16];int parent[4][16]{};for(auto& row:dp)for(float& x:row)x=std::numeric_limits<float>::infinity();dp[0][first]=sets[0].list[first].cost;
  for(int b=1;b<4;++b)for(int j=0;j<sets[b].n;++j)for(int i=0;i<sets[b-1].n;++i){float cost=dp[b-1][i]+transition(sets[b-1].list[i],sets[b].list[j])+sets[b].list[j].cost;if(cost<dp[b][j]){dp[b][j]=cost;parent[b][j]=i;}}
  for(int last=0;last<sets[3].n;++last){float cost=dp[3][last]+transition(sets[3].list[last],sets[0].list[first]);if(cost<bestCost){bestCost=cost;int at=last;for(int b=3;b>=0;--b){best[b]=sets[b].list[at];at=parent[b][at];}}}
 }
 return best;
}
}
