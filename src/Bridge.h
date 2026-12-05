#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <thread>
#include <mutex>
#include <chrono>
#include <array>
namespace eg {
// Only the worker touches OS MIDI handles. The audio thread writes a bounded SPSC queue.
class Bridge {
 struct Packet {double due=0;unsigned epoch=0;int ch=1,kind=0,pitch=0,vel=0;};
 static constexpr unsigned capacity=4096;
 std::array<Packet,capacity> queue{};std::atomic<unsigned> read{0},write{0},epoch{1};
 std::atomic<bool> quit{false},armed{false},connected{false},test{false};
 std::atomic<uint64_t> sent{0},drops{0};std::atomic<double> heartbeat{0};
 std::mutex portMutex;juce::String requested="EGL Notes";std::atomic<unsigned> portVersion{1};
 std::thread worker;
 static double now(){return juce::Time::getMillisecondCounterHiRes();}
 void run(){std::unique_ptr<juce::MidiOutput> out;unsigned lastEpoch=0,lastPort=0;double retry=0,testOff=0;bool testOn=false;
  std::array<std::array<bool,128>,3> notes{};
  auto panic=[&]{if(out){for(int ch=1;ch<=3;++ch){for(int n=0;n<128;++n)if(notes[ch-1][n])out->sendMessageNow(juce::MidiMessage::noteOff(ch,n));out->sendMessageNow(juce::MidiMessage::allNotesOff(ch));out->sendMessageNow(juce::MidiMessage::allSoundOff(ch));}}for(auto& n:notes)n.fill(false);testOn=false;};
  auto releaseLane=[&](int ch){if(ch<1||ch>3)return;auto& held=notes[ch-1];if(out)for(int n=0;n<128;++n)if(held[n]){out->sendMessageNow(juce::MidiMessage::noteOff(ch,n));++sent;}held.fill(false);if(ch==1)testOn=false;};
  auto send=[&](const Packet& p){if(!out)return;if(p.kind==1){panic();return;}if(p.kind==2){releaseLane(p.ch);return;}if(p.ch<1||p.ch>3||p.pitch<0||p.pitch>127)return;out->sendMessageNow(p.vel?juce::MidiMessage::noteOn(p.ch,p.pitch,(juce::uint8)p.vel):juce::MidiMessage::noteOff(p.ch,p.pitch));notes[p.ch-1][p.pitch]=p.vel!=0;++sent;};
  while(!quit.load()){
   double t=now();unsigned e=epoch.load(std::memory_order_acquire),pv=portVersion.load();
   if(e!=lastEpoch){if(out)panic();lastEpoch=e;}
   if(pv!=lastPort||!armed.load()){if(out){panic();out.reset();}connected=false;lastPort=pv;retry=0;}
   if(armed.load()&&!out&&t>=retry){retry=t+1500;juce::String name;{std::lock_guard<std::mutex> l(portMutex);name=requested;}for(const auto& d:juce::MidiOutput::getAvailableDevices())if(d.name==name){out=juce::MidiOutput::openDevice(d.identifier);break;}if(pv!=portVersion.load()||!armed.load()){out.reset();connected=false;}else if(out){epoch.fetch_add(1,std::memory_order_acq_rel);connected=true;}}
   e=epoch.load(std::memory_order_acquire);if(e!=lastEpoch){if(out)panic();lastEpoch=e;}
   if(test.exchange(false)&&out&&armed.load()){send({t,e,1,0,60,75});testOn=true;testOff=t+180;}
   if(testOn&&t>=testOff){send({t,e,1,0,60,0});testOn=false;}
   if(!testOn&&t-heartbeat.load()>300){bool any=false;for(auto& ch:notes)for(bool n:ch)any|=n;if(any)panic();}
   for(;;){unsigned r=read.load(std::memory_order_relaxed);if(r==write.load(std::memory_order_acquire))break;auto p=queue[r];if(p.epoch==epoch.load()&&p.epoch!=lastEpoch)break; // New epoch: reset before consuming its packets.
    if(p.epoch==lastEpoch&&p.epoch==epoch.load()&&out&&armed.load()&&p.due>t)break;read.store((r+1)%capacity,std::memory_order_release);if(p.epoch==lastEpoch&&p.epoch==epoch.load()&&out&&armed.load()&&lastPort==portVersion.load()){if(t-p.due>100){++drops;panic();}else send(p);}}
   std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }panic();connected=false;
 }
public:
 Bridge(){worker=std::thread([this]{run();});}
 ~Bridge(){quit=true;if(worker.joinable())worker.join();}
 Bridge(const Bridge&)=delete;Bridge& operator=(const Bridge&)=delete;
 void flush() noexcept{epoch.fetch_add(1,std::memory_order_acq_rel);}
 void arm(bool b){if(armed.exchange(b)!=b)flush();}
 bool isArmed()const{return armed.load();}bool isConnected()const{return connected.load();}
 void setPort(juce::String p){{std::lock_guard<std::mutex> l(portMutex);requested=p;}portVersion.fetch_add(1);connected=false;flush();}
 juce::String port(){std::lock_guard<std::mutex> l(portMutex);return requested;}
 void testNote(){if(isArmed())test=true;}
 uint64_t count()const{return sent.load();}uint64_t lost()const{return drops.load();}
 void pulse() noexcept{heartbeat.store(now(),std::memory_order_relaxed);}
 unsigned token() const noexcept{return epoch.load(std::memory_order_acquire);}
 bool enqueue(double due,unsigned e,int ch,int pitch,int vel,int kind=0) noexcept{if(!armed.load()||!connected.load())return true;unsigned w=write.load(std::memory_order_relaxed),n=(w+1)%capacity;if(n==read.load(std::memory_order_acquire)){++drops;flush();return false;}queue[w]={due,e,ch,kind,pitch,vel};write.store(n,std::memory_order_release);return true;}
};
}
