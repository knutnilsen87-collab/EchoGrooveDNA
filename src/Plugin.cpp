#include "Plugin.h"
#include "LiveSync.h"
DNAProcessor::DNAProcessor():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)){}
bool DNAProcessor::isBusesLayoutSupported(const BusesLayout& l)const{return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo()||l.getMainOutputChannelSet()==juce::AudioChannelSet::mono();}
void DNAProcessor::prepareToPlay(double sr,int){rate=sr;wasPlaying=false;lastToken=0;playing=false;hostPlaying=false;hostOK=false;lastCallbackMs=0;visualClock.publish({});bridge.flush();}
void DNAProcessor::releaseResources(){playing=false;hostPlaying=false;hostOK=false;lastCallbackMs=0;visualClock.publish({});wasPlaying=false;bridge.flush();}
void DNAProcessor::processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi){
 juce::ScopedNoDenormals noDenormals;audio.clear();midi.clear();
 const double clock=juce::Time::getMillisecondCounterHiRes();lastCallbackMs=clock;
 const int samples=audio.getNumSamples();bool valid=false,transport=false;double start=0,tempo=bpm.load();
 if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
  transport=pos->getIsPlaying();
  if(auto ppq=pos->getPpqPosition())if(auto b=pos->getBpm()){
   start=*ppq*eg::PPQ;tempo=*b;valid=std::isfinite(start)&&std::abs(start)<1e12&&std::isfinite(tempo)&&tempo>0&&tempo<1000;
   if(auto ts=pos->getTimeSignature())valid=valid&&ts->numerator==4&&ts->denominator==4;
  }
 }
 hostOK=valid;hostPlaying=transport;
 if(valid){bpm=tempo;phase=eg::loopTick(start)/eg::LOOP;}
 visualClock.publish({start,tempo,clock,valid});
 const bool go=valid&&transport&&runEnabled.load()&&bridge.isArmed()&&bridge.isConnected()&&!isNonRealtime()&&samples>0&&std::isfinite(rate)&&rate>0;
 if(!go){playing=false;if(wasPlaying)bridge.flush();wasPlaying=false;std::unique_lock<std::mutex> l(modelMutex,std::try_to_lock);if(l.owns_lock()&&applied!=revision){active=desired;applied=revision;pending=false;}return;}
 const double step=tempo*eg::PPQ/(60*rate),end=start+step*samples;
 if(!std::isfinite(end)||end-start>eg::LOOP*4){playing=false;wasPlaying=false;bridge.flush();return;}
 const bool restart=eg::transportJump(wasPlaying,start,lastEnd,step)||lastToken!=bridge.token();
 if(restart)bridge.flush();
 wasPlaying=true;lastEnd=end;bridge.pulse();const unsigned token=bridge.token();lastToken=token;bool ok=true;
 const auto mix=getLaneMix();const auto changed=eg::changedLanes(eg::LaneMix::unpack(appliedMix.load()),mix);
 auto emit=[&](eg::Event e,int off){if(ok&&eg::mixEvent(e,mix))ok=bridge.enqueue(clock+off*1000/rate,token,e.ch,e.pitch,e.vel);};
 auto render=[&](double from,double to){eg::liveWindow(active,from,to,start,step,samples,emit);};
 auto chase=[&](double t,unsigned lanes=7u){int off=eg::liveOffset(t,start,step,samples);eg::chaseHeld(active,t,[&](eg::Event e){if(e.ch>=1&&e.ch<=3&&(lanes&(1u<<(e.ch-1))))emit(e,off);});};
 // A mix change is a block-boundary performance operation, not a new groove.
 // Retire only held notes on changed lanes and chase their new register.
 auto changeMix=[&]{if(!changed)return;for(int ch=1;ch<=3;++ch)if(ok&&(changed&(1u<<(ch-1))))ok=bridge.enqueue(clock,token,ch,0,0,2);chase(start,changed);};
 const double bar=eg::nextBarTick(start);
 if(restart){
  // Starting, seeking, looping or reopening the output: follow the host's absolute position.
  std::unique_lock<std::mutex> l(modelMutex,std::try_to_lock);
  if(l.owns_lock()&&applied!=revision){active=desired;applied=revision;pending=false;}
  if(l.owns_lock())l.unlock();
  chase(start);render(start,end);
 }else if(bar<end-eg::syncEpsilon){
  std::unique_lock<std::mutex> l(modelMutex,std::try_to_lock);
  if(l.owns_lock()&&applied!=revision){
   const double boundary=std::max(start,bar);if(boundary>start+eg::syncEpsilon){changeMix();render(start,boundary);}
   if(ok)ok=bridge.enqueue(clock+eg::liveOffset(boundary,start,step,samples)*1000/rate,token,1,0,0,1);
   active=desired;applied=revision;pending=false;l.unlock();
   chase(boundary);render(boundary,end);
  }else{if(l.owns_lock())l.unlock();changeMix();render(start,end);}
 }else{changeMix();render(start,end);}
 appliedMix.store(mix.pack());playing=ok;
}
void DNAProcessor::getStateInformation(juce::MemoryBlock& data){std::lock_guard<std::mutex> l(modelMutex);juce::XmlElement x("EchoGrooveDNA");x.setAttribute("version",3);x.setAttribute("port",bridge.port());x.setAttribute("laneMix",int(requestedMix.load()));
#define SAVE(k) x.setAttribute(#k,config.k)
 SAVE(key);SAVE(style);SAVE(prog);SAVE(voicing);SAVE(rhythm);SAVE(swing);SAVE(energy);SAVE(sync);SAVE(length);SAVE(velocity);SAVE(movement);SAVE(clearance);SAVE(human);SAVE(kickAware);SAVE(lockBass);SAVE(lockRhythm);SAVE(lockChords);SAVE(kickOut);x.setAttribute("seed",juce::String((juce::int64)config.seed));
#undef SAVE
 for(int i=0;i<4;++i){x.setAttribute("r"+juce::String(i),desired.roots[i]);x.setAttribute("q"+juce::String(i),desired.qualities[i]);}for(int i=0;i<desired.n;++i){auto n=desired.notes[i];auto* a=x.createNewChildElement("n");a->setAttribute("t",n.tick);a->setAttribute("d",n.dur);a->setAttribute("p",n.pitch);a->setAttribute("v",n.vel);a->setAttribute("c",n.ch);}copyXmlToBinary(x,data);}
void DNAProcessor::setStateInformation(const void* data,int size){if(auto x=getXmlFromBinary(data,size)){if(!x->hasTagName("EchoGrooveDNA"))return;eg::Config c;
#define LOAD(k) c.k=x->getIntAttribute(#k,c.k)
 LOAD(key);LOAD(style);LOAD(prog);LOAD(voicing);LOAD(rhythm);LOAD(swing);LOAD(energy);LOAD(sync);LOAD(length);LOAD(velocity);LOAD(movement);LOAD(clearance);LOAD(human);LOAD(kickAware);LOAD(lockBass);LOAD(lockRhythm);LOAD(lockChords);LOAD(kickOut);
#undef LOAD
 c.seed=(uint32_t)x->getStringAttribute("seed","20261204").getLargeIntValue();c=eg::sanitize(c);eg::Pattern p;for(int i=0;i<4;++i){p.roots[i]=std::clamp(x->getIntAttribute("r"+juce::String(i),c.key),0,11);p.qualities[i]=std::clamp(x->getIntAttribute("q"+juce::String(i),0),0,int(eg::QUALITY_COUNT)-1);}for(auto* n:x->getChildIterator()){if(n->hasTagName("n")){int ch=n->getIntAttribute("c");if(ch>=1&&ch<=3)eg::append(p,n->getIntAttribute("t"),n->getIntAttribute("d"),n->getIntAttribute("p"),n->getIntAttribute("v"),ch);}}if(p.n==0)p=eg::generate(c);else eg::finish(p);setPreview(false);setLaneMix(eg::LaneMix::unpack(unsigned(x->getIntAttribute("laneMix",int(eg::LaneMix{}.pack())))));bridge.setPort(x->getStringAttribute("port","EGL Notes"));restore(c,p);}}
bool DNAProcessor::exportMidi(const juce::File& f){
 auto pattern=getPreviewPattern();const auto mix=getPreviewMix();if(!eg::hasMixedNotes(pattern,mix))return false;
 juce::MidiFile mf;mf.setTicksPerQuarterNote(eg::PPQ);
 auto stamp=[](juce::MidiMessage m,double tick){m.setTimeStamp(tick);return m;};
 juce::MidiMessageSequence tempo;
 tempo.addEvent(stamp(juce::MidiMessage::textMetaEvent(3,"Echo Groove DNA - Tempo"),0));
 tempo.addEvent(stamp(juce::MidiMessage::tempoMetaEvent(int(60000000/std::clamp(bpm.load(),30.0,300.0))),0));
 tempo.addEvent(stamp(juce::MidiMessage::timeSignatureMetaEvent(4,4),0));
 tempo.addEvent(stamp(juce::MidiMessage::endOfTrack(),eg::LOOP));mf.addTrack(tempo);
 const char* names[]={"DNA Chords","DNA Bass","DNA Kick"};
 for(int ch=1;ch<=3;++ch){
  juce::MidiMessageSequence seq;
  for(int i=0;i<pattern.count;++i){auto e=pattern.events[i];if(e.ch!=ch||!eg::mixEvent(e,mix))continue;
   seq.addEvent(stamp(e.vel?juce::MidiMessage::noteOn(ch,e.pitch,(juce::uint8)e.vel):juce::MidiMessage::noteOff(ch,e.pitch),e.tick));}
  if(seq.getNumEvents()==0)continue;
  seq.addEvent(stamp(juce::MidiMessage::textMetaEvent(3,names[ch-1]),0));
  seq.updateMatchedPairs();seq.addEvent(stamp(juce::MidiMessage::endOfTrack(),eg::LOOP));mf.addTrack(seq);
 }
 juce::FileOutputStream out(f);if(!out.openedOk())return false;
 if(!out.setPosition(0)||out.truncate().failed())return false;
 const bool ok=mf.writeTo(out,1);out.flush();return ok&&out.getStatus().wasOk();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new DNAProcessor();}
