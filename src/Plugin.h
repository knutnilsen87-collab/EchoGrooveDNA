#pragma once
#include <JuceHeader.h>
#include "Groove.h"
#include "Bridge.h"
#include "NeonVisual.h"
#include "LaneMix.h"
#include <mutex>
class DNAProcessor final: public juce::AudioProcessor {
 std::mutex modelMutex;eg::Config config{};eg::Pattern desired=eg::generate(config),active=desired;unsigned revision=1,applied=0;
 double rate=44100,lastEnd=0;unsigned lastToken=0;bool wasPlaying=false;std::atomic<bool> runEnabled{false};
 std::atomic<unsigned> requestedMix{eg::LaneMix{}.pack()},appliedMix{eg::LaneMix{}.pack()};
public:
 eg::Bridge bridge;eg::VisualClock visualClock;std::atomic<bool> playing{false},hostOK{false},hostPlaying{false},pending{false};std::atomic<double> bpm{125},phase{0},lastCallbackMs{0};
 DNAProcessor();~DNAProcessor() override=default;
 const juce::String getName() const override{return "Echo Groove DNA";}
 void prepareToPlay(double,int) override;void releaseResources() override;
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override;bool hasEditor() const override{return true;}
 bool acceptsMidi() const override{return true;}bool producesMidi() const override{return false;}bool isMidiEffect() const override{return false;}
 double getTailLengthSeconds() const override{return 0;}
 int getNumPrograms() override{return 1;}int getCurrentProgram() override{return 0;}void setCurrentProgram(int) override{}const juce::String getProgramName(int) override{return "Default";}void changeProgramName(int,const juce::String&) override{}
 void getStateInformation(juce::MemoryBlock&) override;void setStateInformation(const void*,int) override;
 eg::Config getConfig(){std::lock_guard<std::mutex> l(modelMutex);return config;}
 eg::Pattern getPattern(){std::lock_guard<std::mutex> l(modelMutex);return desired;}
 bool hostRecent()const{const auto last=lastCallbackMs.load();return last>0.0&&juce::Time::getMillisecondCounterHiRes()-last<1000.0;}
 bool isPreviewLive()const{return playing.load()&&hostRecent()&&runEnabled.load()&&bridge.isArmed()&&bridge.isConnected();}
 eg::Pattern getPreviewPattern(){std::lock_guard<std::mutex> l(modelMutex);return isPreviewLive()?active:desired;}
 eg::LaneMix getLaneMix()const noexcept{return eg::LaneMix::unpack(requestedMix.load());}
 eg::LaneMix getPreviewMix()const{return isPreviewLive()?eg::LaneMix::unpack(appliedMix.load()):getLaneMix();}
 void setLaneMix(eg::LaneMix mix)noexcept{requestedMix.store(mix.pack());}
 void update(eg::Config c){std::lock_guard<std::mutex> l(modelMutex);config=eg::sanitize(c);desired=eg::generate(config,&desired);++revision;pending=true;}
 void restore(eg::Config c,eg::Pattern p){std::lock_guard<std::mutex> l(modelMutex);config=eg::sanitize(c);desired=p;++revision;pending=true;}
 void setRun(bool b){runEnabled=b;if(!b)bridge.flush();}bool getRun()const{return runEnabled.load();}
 void setPreview(bool b){if(b){if(!bridge.isArmed())bridge.arm(true);setRun(true);}else{setRun(false);bridge.arm(false);}}
 bool previewEnabled()const{return getRun()&&bridge.isArmed();}
 bool exportMidi(const juce::File&);
};
