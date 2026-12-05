#include "Plugin.h"
DNAProcessor::DNAProcessor():AudioProcessor(BusesProperties().withOutput("Output",juce::AudioChannelSet::stereo(),true)){}
bool DNAProcessor::isBusesLayoutSupported(const BusesLayout& l)const{return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo()||l.getMainOutputChannelSet()==juce::AudioChannelSet::mono();}
void DNAProcessor::prepareToPlay(double sr,int){rate=sr;wasPlaying=false;bridge.flush();}
void DNAProcessor::releaseResources(){playing=false;wasPlaying=false;bridge.flush();}
void DNAProcessor::processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi){
 juce::ScopedNoDenormals noDenormals;audio.clear();midi.clear();int samples=audio.getNumSamples();bool valid=false,go=false;double start=0,tempo=125;
 if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){if(auto ppq=pos->getPpqPosition())if(auto b=pos->getBpm()){start=*ppq*eg::PPQ;tempo=*b;valid=std::isfinite(start)&&std::abs(start)<1e12&&tempo>0&&tempo<1000;go=pos->getIsPlaying();if(auto ts=pos->getTimeSignature())valid=valid&&ts->numerator==4&&ts->denominator==4;}}
 hostOK=valid;bpm=tempo;go=go&&valid&&runEnabled.load()&&!isNonRealtime()&&samples>0&&rate>0;playing=go;
 if(!go){if(wasPlaying)bridge.flush();wasPlaying=false;std::unique_lock<std::mutex> l(modelMutex,std::try_to_lock);if(l.owns_lock()&&applied!=revision){active=desired;applied=revision;pending=false;}return;}
 double step=tempo*eg::PPQ/(60*rate),end=start+step*samples;phase=std::fmod(std::fmod(start,eg::LOOP)+eg::LOOP,eg::LOOP)/eg::LOOP;
 bool restart=!wasPlaying||std::abs(start-lastEnd)>std::max(3.0,step*3);if(restart)bridge.flush();wasPlaying=true;lastEnd=end;bridge.pulse();
 const double clock=juce::Time::getMillisecondCounterHiRes();unsigned token=bridge.token();bool ok=true;
 auto emit=[&](eg::Event e,int off){if(ok)ok=bridge.enqueue(clock+off*1000/rate,token,e.ch,e.pitch,e.vel);};
 auto render=[&](int first,int n){eg::schedule(active,start+step*first,step,n,[&](eg::Event e,int off){emit(e,off+first);});};
 // Publish new versions only at the next bar boundary (or on initial play/seek).
 int cut=-1;double bar=std::ceil((start-1e-7)/eg::BAR)*eg::BAR;if(restart)cut=0;else if(bar<end-1e-7)cut=std::clamp(int(std::ceil((bar-start)/step-1e-8)),0,samples);
 if(cut>=0){std::unique_lock<std::mutex> l(modelMutex,std::try_to_lock);if(l.owns_lock()&&applied!=revision){if(cut>0)render(0,cut);if(ok)ok=bridge.enqueue(clock+cut*1000/rate,token,1,0,0,1);active=desired;applied=revision;pending=false;l.unlock();if(cut<samples)render(cut,samples-cut);return;}}
 render(0,samples);
}
void DNAProcessor::getStateInformation(juce::MemoryBlock& data){std::lock_guard<std::mutex> l(modelMutex);juce::XmlElement x("EchoGrooveDNA");x.setAttribute("version",2);x.setAttribute("port",bridge.port());
#define SAVE(k) x.setAttribute(#k,config.k)
 SAVE(key);SAVE(style);SAVE(prog);SAVE(voicing);SAVE(rhythm);SAVE(swing);SAVE(energy);SAVE(sync);SAVE(length);SAVE(velocity);SAVE(movement);SAVE(clearance);SAVE(human);SAVE(kickAware);SAVE(lockBass);SAVE(lockRhythm);SAVE(lockChords);SAVE(kickOut);x.setAttribute("seed",juce::String((juce::int64)config.seed));
#undef SAVE
 for(int i=0;i<4;++i){x.setAttribute("r"+juce::String(i),desired.roots[i]);x.setAttribute("q"+juce::String(i),desired.qualities[i]);}for(int i=0;i<desired.n;++i){auto n=desired.notes[i];auto* a=x.createNewChildElement("n");a->setAttribute("t",n.tick);a->setAttribute("d",n.dur);a->setAttribute("p",n.pitch);a->setAttribute("v",n.vel);a->setAttribute("c",n.ch);}copyXmlToBinary(x,data);}
void DNAProcessor::setStateInformation(const void* data,int size){if(auto x=getXmlFromBinary(data,size)){if(!x->hasTagName("EchoGrooveDNA"))return;eg::Config c;
#define LOAD(k) c.k=x->getIntAttribute(#k,c.k)
 LOAD(key);LOAD(style);LOAD(prog);LOAD(voicing);LOAD(rhythm);LOAD(swing);LOAD(energy);LOAD(sync);LOAD(length);LOAD(velocity);LOAD(movement);LOAD(clearance);LOAD(human);LOAD(kickAware);LOAD(lockBass);LOAD(lockRhythm);LOAD(lockChords);LOAD(kickOut);
#undef LOAD
 c.seed=(uint32_t)x->getStringAttribute("seed","20261204").getLargeIntValue();c=eg::sanitize(c);eg::Pattern p;for(int i=0;i<4;++i){p.roots[i]=std::clamp(x->getIntAttribute("r"+juce::String(i),c.key),0,11);p.qualities[i]=std::clamp(x->getIntAttribute("q"+juce::String(i),0),0,int(eg::QUALITY_COUNT)-1);}for(auto* n:x->getChildIterator()){if(n->hasTagName("n")){int ch=n->getIntAttribute("c");if(ch>=1&&ch<=3)eg::append(p,n->getIntAttribute("t"),n->getIntAttribute("d"),n->getIntAttribute("p"),n->getIntAttribute("v"),ch);}}if(p.n==0)p=eg::generate(c);else eg::finish(p);bridge.arm(false);bridge.setPort(x->getStringAttribute("port","EGL Notes"));restore(c,p);}}
bool DNAProcessor::exportMidi(const juce::File& f){
 auto pattern=getPattern();if(pattern.n<=0)return false;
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
  for(int i=0;i<pattern.count;++i){auto e=pattern.events[i];if(e.ch!=ch)continue;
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
