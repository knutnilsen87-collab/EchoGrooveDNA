
const PPQ=480, SIX=PPQ/4, BAR=PPQ*4, BARS=4, LOOP=BAR*BARS;
const Q={m9:[0,3,7,10,14],maj9:[0,4,7,11,14],'69':[0,4,7,9,14],'13':[0,4,7,10,14,21]};
const PROGS=[
 {name:'Soulful 001',chords:[{r:6,q:'m9',n:'F#m9'},{r:2,q:'maj9',n:'Dmaj9'},{r:9,q:'maj9',n:'Amaj9'},{r:4,q:'69',n:'E6/9'}]},
 {name:'Deep Two',chords:[{r:0,q:'m9',n:'Cm9'},{r:0,q:'m9',n:'Cm9'},{r:5,q:'m9',n:'Fm9'},{r:5,q:'m9',n:'Fm9'}]},
 {name:'Gospel Turn',chords:[{r:3,q:'m9',n:'Ebm9'},{r:8,q:'13',n:'Ab13'},{r:1,q:'maj9',n:'Dbmaj9'},{r:10,q:'m9',n:'Bbm9'}]},
];
function parts(q){const iv=Q[q];return{t:iv.find(x=>x===3||x===4),s:iv.find(x=>x===9||x===10||x===11),n:iv.includes(14)?14:null,th:iv.includes(21)};}
function placeRoot(pc,lo){return lo+(((pc-lo)%12)+12)%12;}
const srt=a=>a.slice().sort((x,y)=>x-y);
const mean=x=>x.reduce((p,c)=>p+c,0)/x.length;
function dist(a,b){
  const A=a.filter(n=>n>=48);
  if(!b)return Math.abs(mean(A)-62);
  const B=b.filter(n=>n>=48);
  if(A.length===B.length){let d=0;for(let i=0;i<A.length;i++)d+=Math.abs(A[i]-B[i]);return d;}
  return Math.abs(mean(A)-mean(B))*A.length;
}
const VOICINGS=[
 // Parallel shape (classic house chord memory): same shape moved with the root, regardless of chord quality
 {id:'memory',name:'Chord Memory',fn:(pc)=>{const b=placeRoot(pc,50);return [0,7,10,14,15].map(s=>b+s);}},
 // Root + fifth low, 7-9-3 spread on top (+13 on dominants)
 {id:'gospel',name:'Gospel Spread',fn:(pc,q)=>{const p=parts(q),L=placeRoot(pc,36);const v=[L,L+7,L+p.s+12,L+(p.n?p.n+12:24),L+p.t+24];if(p.th)v.push(L+33);return srt(v);}},
 // Bill Evans A/B forms, picked for least movement from the previous chord
 {id:'rootless',name:'Rootless Jazz',fn:(pc,q,prev)=>{const p=parts(q),f=p.th?9:7,n=p.n||12;const forms=[[p.t,f,p.s,n],[p.s,n,p.t+12,f+12]];let best=null,bd=1e9;
   for(const fm of forms)for(let k=1;k<=8;k++){const v=srt(fm.map(x=>pc+12*k+x));if(v[0]<50||v[0]>62)continue;const d=dist(v,prev);if(d<bd){bd=d;best=v;}}return best;}},
 // Root low + closed four-voice upper structure with minimal voice movement
 {id:'smooth',name:'Smooth',fn:(pc,q,prev)=>{const p=parts(q),L=placeRoot(pc,36);const pcs=[p.t,7,p.s,p.n||0].map(x=>(pc+x)%12);let best=null,bd=1e9;
   for(let lo=55;lo<=66;lo++){if(!pcs.includes(lo%12))continue;const v=[lo];for(const x of pcs){if(x===lo%12)continue;v.push(lo+(((x-lo)%12)+12)%12);}const s=srt(v);const d=dist(s,prev);if(d<bd){bd=d;best=s;}}
   return [L,...best];}},
];
function computeVoicings(prog,vi){const fn=VOICINGS[vi].fn,out=[];let prev=null;
  // two passes so the loop point (bar 4 -> bar 1) is voice-led too
  for(let pass=0;pass<2;pass++)for(let i=0;i<4;i++){const c=prog.chords[i];const v=fn(c.r,c.q,prev);if(pass)out[i]=v;prev=v;}
  return out;}
// hits: [step(16th), length(16ths), velocity, anticipates-next-chord]
const RHY=[
 {id:'offbeat',name:'Offbeat stabs',hits:[[2,1.5,104],[6,1.5,98],[10,1.5,104],[14,1.5,96]],ghost:[[5,.5,42],[9,.5,38],[13,.5,44]]},
 {id:'push',name:'Chicago push',hits:[[3,1,90],[6,2,108],[10,1,96],[14,2,112,1]],ghost:[[8,.5,40],[12,.5,36]]},
 {id:'pad',name:'Pad + ghost',hits:[[0,11.5,84]],ghost:[[12,.5,46],[14,.5,40],[15,.5,34]]},
];
function mulberry32(a){return function(){a|=0;a=a+0x6D2B79F5|0;let t=Math.imul(a^a>>>15,1|a);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296;}}
function fixOverlaps(ev){
  ev.sort((a,b)=>a.tick-b.tick||a.note-b.note);
  const last={},keep=[];
  for(const e of ev){
    const p=last[e.note];
    if(p&&p.tick===e.tick)continue;
    if(p&&p.tick+p.dur>=e.tick)p.dur=Math.max(1,e.tick-p.tick-1);
    if(e.tick+e.dur>=LOOP)e.dur=Math.max(1,LOOP-e.tick-1);
    last[e.note]=e;keep.push(e);
  }
  ev.length=0;ev.push(...keep);
}
function renderGroove(st){
  const prog=PROGS[st.prog],rh=RHY[st.rhythm],voic=computeVoicings(prog,st.voicing),rng=mulberry32(st.seed),ev=[];
  const sw=(2*st.swing/100-1)*SIX;
  for(let b=0;b<BARS;b++){
    const hits=rh.hits.map(h=>({s:h[0],l:h[1],v:h[2],nx:!!h[3],g:false}));
    if(st.ghost)rh.ghost.forEach(h=>hits.push({s:h[0],l:h[1],v:h[2],nx:false,g:true}));
    for(const h of hits){
      const ci=(b+(h.nx?1:0))%4;let notes=voic[ci];if(h.g)notes=notes.slice(-3);
      let t=b*BAR+h.s*SIX+(h.s%2===1?Math.round(sw):0);
      if(st.human)t+=Math.round((rng()*2-1)*st.human);
      t=Math.max(0,t);
      const dur=Math.max(30,Math.round(h.l*SIX*0.92));
      notes.forEach((n,i)=>{let v=h.v+(st.human?Math.round((rng()*2-1)*6):0)+(i===notes.length-1?4:0);ev.push({tick:t,dur,note:n,vel:Math.min(127,Math.max(1,v))});});
    }
  }
  fixOverlaps(ev);
  return{events:ev,voicings:voic};
}
function renderTiming(){const ev=[];for(let i=0;i<BARS*16;i++)ev.push({tick:i*SIX,dur:60,note:60,vel:i%4===0?112:90});return{events:ev,voicings:null};}
// --- Standard MIDI File, Type 1, 480 PPQ, everything in ticks ---
function vlq(n){const b=[n&0x7f];while(n>127){n>>>=7;b.unshift((n&0x7f)|0x80);}return b;}
function u32(n){return[(n>>>24)&255,(n>>>16)&255,(n>>>8)&255,n&255];}
function meta(type,data){return[0xFF,type,...vlq(data.length),...data];}
function txt(s){return[...new TextEncoder().encode(s)];}
function track(list,endTick){const b=[];let last=0;for(const e of list){b.push(...vlq(e.tick-last),...e.data);last=e.tick;}b.push(...vlq(Math.max(0,endTick-last)),0xFF,0x2F,0);return[0x4D,0x54,0x72,0x6B,...u32(b.length),...b];}

// GROOVE DNA v0.2: retain Lab's voicing/rhythm algorithms; add deterministic bass and multi-track export.
const NAMES=['C','C#','D','Eb','E','F','F#','G','Ab','A','Bb','B'];
const clamp=(n,a,b)=>Math.max(a,Math.min(b,n));
const DEFAULT={prog:0,voicing:2,rhythm:0,ghost:false,swing:56,human:4,seed:20261204,bpm:125,key:5,style:'BOUNCE',energy:68,sync:60,length:58,velocity:80,movement:54,clearance:60,kickAware:true,lockBass:false,lockRhythm:false,lockChords:false,mutate:'ORIGINAL',chordLocks:[false,false,false,false],chordOverrides:[null,null,null,null]};
const clone=x=>JSON.parse(JSON.stringify(x));
const chordName=(r,q)=>NAMES[r]+(q==='69'?'6/9':q);
function getProg(st){let p=PROGS[st.prog],delta=st.key-p.chords[0].r;return {name:p.name,chords:p.chords.map((c,i)=>{let o=st.chordOverrides?.[i];let r=o?o.r:(c.r+delta+12)%12,q=o?o.q:c.q;return {r,q,n:chordName(r,q)}})};}
function chordEvents(st,prog){const voic=computeVoicings(prog,st.voicing),rng=mulberry32(st.seed),rh=RHY[st.rhythm],ev=[];const sw=(2*st.swing/100-1)*SIX;for(let b=0;b<BARS;b++){let hits=rh.hits.map(h=>[h[0],h[1],h[2],h[3]||0,0]);if(st.ghost)hits.push(...rh.ghost.map(h=>[...h,0,1]));for(let h of hits){let notes=voic[(b+(h[3]?1:0))%4];if(h[4])notes=notes.slice(-3);let tick=clamp(b*BAR+h[0]*SIX+(h[0]%2?Math.round(sw):0)+Math.round((rng()*2-1)*st.human),0,LOOP-1);for(let n of notes)ev.push({tick,dur:Math.round(h[1]*SIX*.9),note:n,vel:clamp(Math.round(h[2]*(.65+st.energy/200)),1,127)});}}fixOverlaps(ev);return {events:ev,voicings:voic};}
function bassEvents(st,prog){const rng=mulberry32(st.seed^0xA152),ev=[];let masks=st.style==='SOUL'?[[2,6,9,14],[2,5,10,14]]:st.style==='PULSE'?[[0,2,4,6,8,10,12,14],[2,6,10,14]]:[[2,3,6,7,10,11,14,15],[1,3,6,9,10,14]];for(let b=0;b<BARS;b++){let steps=masks[b%2].slice();if(st.sync<30)steps=[2,6,10,14];else if(st.sync>80)steps=Array.from(new Set([...steps,5,13])).sort((a,b)=>a-b);const c=prog.chords[b],root=placeRoot(c.r,29),intervals=Q[c.q];for(let i=0;i<steps.length;i++){let step=steps[i];if(st.kickAware&&st.clearance>=50&&step%4===0)continue;let offset=(step%2?Math.round((st.swing*2/100-1)*SIX):0);let tick=b*BAR+step*SIX+offset;if(st.kickAware&&step%4===1)tick+=Math.round(st.clearance/100*25);let dur=Math.round(SIX*(.42+st.length/100*1.6));let nextKick=b*BAR+(Math.floor(step/4)+1)*4*SIX;if(st.kickAware&&st.clearance>35)dur=Math.min(dur,Math.max(12,nextKick-tick-Math.round(st.clearance*.45)));let interval=(i===0||rng()*100>st.movement)?0:intervals[Math.floor(rng()*Math.min(intervals.length,4))];let note=root+interval%12;if(note>47)note-=12;ev.push({tick,dur,note,vel:clamp(Math.round(45+st.velocity*.65+(rng()-.5)*12),1,127)});}}ev.sort((a,b)=>a.tick-b.tick);for(let i=0;i<ev.length-1;i++)ev[i].dur=Math.min(ev[i].dur,Math.max(1,ev[i+1].tick-ev[i].tick-1));fixOverlaps(ev);return ev;}
function renderDNA(st,previous=null){const p=getProg(st),c=chordEvents(st,p);if(previous&&st.lockChords){c.events=clone(previous.chords);c.voicings=clone(previous.voicings);}let bass=bassEvents(st,p);if(previous&&st.lockBass)bass=clone(previous.bass);else if(previous&&st.lockRhythm){const fresh=bass;bass=previous.bass.map((e,i)=>({...e,note:fresh.length?fresh[i%fresh.length].note:e.note}));fixOverlaps(bass);}let kick=Array.from({length:16},(_,i)=>({tick:i*PPQ,dur:Math.round(PPQ*.3),note:36,vel:108}));return {prog:p,chords:c.events,voicings:c.voicings,bass,kick};}
function mutate(st,type){let n=clone(st);n.mutate=type;n.seed=(n.seed+0x9e3779b9)>>>0;switch(type){case 'DARKER':if(!n.lockChords){n.voicing=2;n.prog=1;}break;case 'BOUNCE':n.sync=clamp(n.sync+15,0,100);n.movement=clamp(n.movement+10,0,100);break;case 'SOUL':if(!n.lockChords)n.voicing=(n.voicing+1)%VOICINGS.length;break;case 'SPACE':n.clearance=clamp(n.clearance+20,0,100);n.length=clamp(n.length-10,0,100);n.kickAware=true;break;case 'SWING':n.swing=clamp(n.swing+4,50,75);break;case 'TENSION':if(!n.lockChords)n.prog=(n.prog+1)%PROGS.length;break;case 'STRIP DOWN':n.sync=clamp(n.sync-25,0,100);if(!n.lockChords)n.rhythm=0;n.ghost=false;break;case 'DRIVE':n.energy=clamp(n.energy+10,0,100);n.length=clamp(n.length+10,0,100);break;case 'GENERATE':if(!n.lockChords){n.prog=(n.prog+1)%PROGS.length;n.voicing=(n.voicing+1)%VOICINGS.length;n.rhythm=(n.rhythm+1)%RHY.length;}n.sync=35+n.seed%50;n.movement=30+(n.seed>>>8)%60;break;}if(n.lockChords){n.prog=st.prog;n.voicing=st.voicing;n.rhythm=st.rhythm;n.chordOverrides=clone(st.chordOverrides);}else{let old=getProg(st);n.chordOverrides=n.chordOverrides.map((o,i)=>n.chordLocks[i]?{r:old.chords[i].r,q:old.chords[i].q}:null);}return n;}
function buildDNAFile(g,bpm,channels=[0,1,9],includeKick=false){const us=Math.round(60000000/bpm),t0=track([{tick:0,data:meta(3,txt('ECHO GROOVE DNA'))},{tick:0,data:meta(0x58,[4,2,24,8])},{tick:0,data:meta(0x51,[(us>>16)&255,(us>>8)&255,us&255])}],LOOP);let tracks=[t0];for(let [name,ev,ch] of [['CHORDS',g.chords,channels[0]],['BASS',g.bass,channels[1]],...(includeKick?[['KICK',g.kick,channels[2]]]:[])]){let l=[{tick:0,o:0,data:meta(3,txt(name))}];for(let e of ev){l.push({tick:e.tick,o:2,data:[0x90|ch,e.note,e.vel]},{tick:e.tick+e.dur,o:1,data:[0x80|ch,e.note,0]});}l.sort((a,b)=>a.tick-b.tick||a.o-b.o);tracks.push(track(l,LOOP));}return new Uint8Array([77,84,104,100,...u32(6),0,1,0,tracks.length,PPQ>>8,PPQ&255,...tracks.flat()]);}
if(typeof module!=='undefined')module.exports={DEFAULT,clone,renderDNA,mutate,buildDNAFile,getProg,LOOP,PPQ,BAR,PROGS,VOICINGS,RHY};
