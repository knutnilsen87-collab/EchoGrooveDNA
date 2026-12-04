#include "Plugin.h"
#include "Chameleon.h"
#include <memory>
#include <functional>
#include <vector>
namespace {
const juce::Colour bg(0xff07080e), pink(0xffff2d8a), cyan(0xff00e5ff), violet(0xffa855f7), white(0xfff4eaff);
const char* pages[]={"PLAY","BASS LAB","HARMONY","EVOLUTION","MY DNA","CONNECT"};
const char* keys[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
// All animated colors are editor-local; the MIDI/audio processing path is untouched.
juce::Colour candyColour(eg::CandyRGB c){return juce::Colour::fromFloatRGBA(c.r,c.g,c.b,1.f);}
// Layered optical crystal, simulated with transparent gradients and specular highlights.
void glass(juce::Graphics& g,juce::Rectangle<float> r,juce::Colour accent,const eg::CandyFrame& fx,float radius=16.f,bool bright=false){
 if(r.isEmpty())return;
 const auto white=juce::Colours::white;
 const auto a=candyColour(fx.palette.a).interpolatedWith(accent,.05f), b=candyColour(fx.palette.b), c=candyColour(fx.palette.c);
 const float glow=bright?.07f*fx.bloom+.035f*fx.pulse:0.f;
 for(int i=4;i>=1;--i){g.setColour(juce::Colours::black.withAlpha(.035f));g.fillRoundedRectangle(r.expanded(float(i)*1.2f).translated(0,3.f),radius+float(i));}
 // Tinted clearcoat over a dark metallic ground; leave the scene visible through the middle.
 juce::ColourGradient body(b.withAlpha(bright?.23f:.12f),r.getTopLeft(),juce::Colour(0x8503060b),r.getBottomRight(),false);
 body.addColour(.27,a.withAlpha(bright?.16f:.06f));body.addColour(.52,juce::Colour(0x1202070c));body.addColour(.78,c.withAlpha(bright?.23f:.09f));g.setGradientFill(body);g.fillRoundedRectangle(r,radius);
 // A broad, gently curved reflection, clipped to the clearcoat surface.
 juce::Path surface;surface.addRoundedRectangle(r,radius);g.saveState();g.reduceClipRegion(surface);
 juce::Path reflection;reflection.startNewSubPath(r.getX(),r.getY());reflection.lineTo(r.getRight(),r.getY());reflection.lineTo(r.getRight(),r.getY()+r.getHeight()*.15f);reflection.quadraticTo(r.getCentreX(),r.getY()+r.getHeight()*.32f,r.getX(),r.getY()+r.getHeight()*.12f);reflection.closeSubPath();
 juce::ColourGradient coat(juce::Colour(0xffd9e3ef).withAlpha(bright?.24f:.095f),r.getX()+r.getWidth()*(.25f+.12f*fx.drift),r.getY(),white.withAlpha(0.f),r.getCentreX(),r.getY()+r.getHeight()*.36f,false);g.setGradientFill(coat);g.fillPath(reflection);g.restoreState();
 juce::ColourGradient rim(a.withAlpha(bright?.79f+glow:.32f),r.getTopLeft(),c.withAlpha(bright?.61f+glow:.23f),r.getBottomRight(),false);
 rim.addColour(.18,juce::Colour(0xffcbd9e6).withAlpha(bright?.70f:.37f));rim.addColour(.42,b.withAlpha(.20f));rim.addColour(.73,c.withAlpha(.35f+glow));rim.addColour(.92,white.withAlpha(bright?.50f:.20f));g.setGradientFill(rim);g.drawRoundedRectangle(r.reduced(.65f),radius,1.3f);
 auto inset=r.reduced(2.4f);if(inset.getWidth()>5&&inset.getHeight()>5){g.setColour(white.withAlpha(.06f));g.drawRoundedRectangle(inset,radius-2,1.f);}
 juce::ColourGradient specular(white.withAlpha(bright?.32f:.18f),r.getX()+r.getWidth()*.18f,r.getY()+1.f,white.withAlpha(0.f),r.getRight()-8,r.getY()+r.getHeight()*.22f,false);
 g.setGradientFill(specular);g.drawLine(r.getX()+radius,r.getY()+1.4f,r.getRight()-radius,r.getY()+1.4f,1.2f);
 // A restrained traveling interference highlight along the inside edge.
 const float glint=r.getX()+r.getWidth()*(.50f+.24f*fx.drift);
 juce::ColourGradient sweep(a.interpolatedWith(white,.55f).withAlpha(bright?.32f+glow:.09f),glint,r.getY()+2.f,a.withAlpha(0.f),glint+r.getWidth()*.23f,r.getY()+r.getHeight()*.18f,true);
 g.setGradientFill(sweep);g.drawRoundedRectangle(r.reduced(2.f),radius-1.f,1.1f);
}
class CrystalLook final:public juce::LookAndFeel_V4{
 eg::CandyFrame fx{eg::pagePalette(0),0.f,0.f,0.f,true};
public:
 void setFrame(const eg::CandyFrame& frame){fx=frame;}
 juce::Font getTextButtonFont(juce::TextButton& b,int height) override {return juce::Font(juce::FontOptions(juce::jlimit(12.f,16.f,height*.36f),b.getButtonText()=="QUICK START"?juce::Font::bold:juce::Font::plain));}
 void drawButtonBackground(juce::Graphics& g,juce::Button& button,const juce::Colour& colour,bool hover,bool down) override{
  auto r=button.getLocalBounds().toFloat().reduced(1.5f);if(down)r=r.reduced(1.f);
  const bool primary=button.getButtonText()=="QUICK START";const bool selected=primary||colour.getRed()>120;
  const bool panic=button.getButtonText()=="PANIC";
  auto accent=panic?juce::Colour(0xffef536e):candyColour(primary?fx.palette.a:selected?fx.palette.c:fx.palette.b);
  if(selected||hover){for(int i=3;i>0;--i){g.setColour(accent.withAlpha((primary?.045f:.022f)*(4-i)));g.fillRoundedRectangle(r.expanded(float(i)*.5f),11.f);}}
  glass(g,r,accent,fx,10.f,primary||hover||selected);
  // Curved automotive candy lacquer: highlight, saturated midtone and deep shade.
  const auto clear=accent.interpolatedWith(juce::Colour(0xffd7e0ec),.28f);
  juce::ColourGradient tint(clear.withAlpha(primary?.40f:selected?.25f:hover?.18f:.065f),r.getX(),r.getY(),accent.darker(.8f).withAlpha(down?.32f:.11f),r.getX(),r.getBottom(),false);
  tint.addColour(.28,accent.withAlpha(primary?.44f:selected?.29f:hover?.19f:.08f));tint.addColour(.62,juce::Colour(0x4403060b));tint.addColour(.88,accent.withAlpha(primary?.29f:selected?.20f:.065f));
  g.setGradientFill(tint);g.fillRoundedRectangle(r.reduced(2.f),8.f);
  g.setColour(juce::Colours::white.withAlpha(hover?.30f:.09f));g.drawLine(r.getX()+12,r.getY()+3,r.getRight()-12,r.getY()+3,1.f);
 }
};
class DNAEditor final:public juce::AudioProcessorEditor,private juce::Timer{
 DNAProcessor& p;int page=0;bool refreshing=false;CrystalLook lf;juce::Rectangle<int> body;
 eg::Chameleon chameleon;eg::CandyFrame fx{eg::pagePalette(0),0.f,0.f,0.f,true};
 juce::TextButton motionButton{"FX: FULL"};double lastFrame=juce::Time::getMillisecondCounterHiRes();juce::String feedback;
 juce::OwnedArray<juce::TextButton> nav,buttons;juce::OwnedArray<juce::Slider> sliders;juce::OwnedArray<juce::ComboBox> combos;juce::OwnedArray<juce::Label> labels;
 struct Snapshot{eg::Config config;eg::Pattern pattern;juce::String title;};std::vector<Snapshot> history;int current=0,kept=0;std::unique_ptr<juce::FileChooser> chooser;
 void box(juce::Graphics& g,juce::Rectangle<float> r,juce::Colour accent=violet){glass(g,r,accent,fx);}
 void title(juce::Graphics& g,juce::String s,juce::Rectangle<int> r,float size=18){g.setColour(white);g.setFont(juce::Font(juce::FontOptions(size,juce::Font::bold)));g.drawText(s,r,juce::Justification::centredLeft,true);}
 void addButton(juce::String text,juce::Rectangle<int> r,std::function<void()> cb,bool active=false){auto* b=buttons.add(new juce::TextButton(text));addAndMakeVisible(b);b->setBounds(r);b->setColour(juce::TextButton::buttonColourId,active?pink.withAlpha(.25f):juce::Colour(0x99231a39));b->onClick=std::move(cb);}
 void label(juce::String text,juce::Rectangle<int> r){auto* l=labels.add(new juce::Label({},text));l->setColour(juce::Label::textColourId,white.withAlpha(.77f));l->setJustificationType(juce::Justification::centredLeft);addAndMakeVisible(l);l->setBounds(r);}
 void slider(juce::String name,int eg::Config::*field,int lo,int hi,juce::Rectangle<int> r){label(name,r.removeFromLeft(125));auto* s=sliders.add(new juce::Slider(juce::Slider::LinearHorizontal,juce::Slider::TextBoxRight));s->setRange(lo,hi,1);s->setValue(p.getConfig().*field,juce::dontSendNotification);s->setTextBoxStyle(juce::Slider::TextBoxRight,false,44,22);s->setColour(juce::Slider::trackColourId,candyColour(fx.palette.a));addAndMakeVisible(s);s->setBounds(r);s->onValueChange=[this,s,field]{if(refreshing)return;auto c=p.getConfig();c.*field=(int)s->getValue();p.update(c);chameleon.trigger(eg::Mood::Edit);};}
 void choice(juce::String name,int eg::Config::*field,std::initializer_list<const char*> values,juce::Rectangle<int> r){label(name,r.removeFromLeft(field==&eg::Config::style?65:100));auto* c=combos.add(new juce::ComboBox());int i=1;if(field==&eg::Config::prog){for(int j=0;j<eg::PROGRESSION_COUNT;++j)c->addItem(eg::progression(p.getConfig().style,j).name,i++);}else for(auto v:values)c->addItem(v,i++);c->setSelectedId(p.getConfig().*field+1,juce::dontSendNotification);addAndMakeVisible(c);c->setBounds(r);c->onChange=[this,c,field]{auto cfg=p.getConfig();if(c->getSelectedId()<1)return;if(field==&eg::Config::style)cfg=eg::selectGenre(cfg,c->getSelectedId()-1);else cfg.*field=c->getSelectedId()-1;record(cfg,"Edit "+c->getText());};}
 void toggle(juce::String name,bool eg::Config::*field,juce::Rectangle<int> r){auto c=p.getConfig();addButton(name+((c.*field)?"  ON":"  OFF"),r,[this,field]{auto cfg=p.getConfig();cfg.*field=!(cfg.*field);p.update(cfg);chameleon.trigger(eg::Mood::Edit);refreshLater();},c.*field);}
 void refreshLater(){juce::Component::SafePointer<DNAEditor> safe(this);juce::MessageManager::callAsync([safe]{if(safe)safe->rebuild();});}
 void record(eg::Config c,juce::String name,eg::Mood mood=eg::Mood::Edit){feedback.clear();chameleon.trigger(mood);p.update(c);history.push_back({p.getConfig(),p.getPattern(),name});if(history.size()>64)history.erase(history.begin());current=(int)history.size()-1;refreshLater();}
 void mutate(eg::Mutation m,juce::String name){
  static constexpr eg::Mood moods[]={eg::Mood::Darker,eg::Mood::Bounce,eg::Mood::Soul,eg::Mood::Space,eg::Mood::Swing,eg::Mood::Tension,eg::Mood::Strip,eg::Mood::Drive,eg::Mood::Generate};
  record(eg::mutate(p.getConfig(),m),name,name=="Evolve"?eg::Mood::Evolve:moods[static_cast<int>(m)]);
 }
 void quickStart(){auto c=eg::quickStart(p.getConfig(),(uint32_t)juce::Random::getSystemRandom().nextInt());record(c,"Quick Start",eg::Mood::QuickStart);p.setRun(true);}

 void restore(int index){if(index<0||index>=(int)history.size())return;current=index;feedback.clear();chameleon.trigger(eg::Mood::Restore);p.restore(history[index].config,history[index].pattern);refreshLater();}
 void exportFile(){chooser=std::make_unique<juce::FileChooser>("Export four-bar MIDI",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Echo Groove DNA.mid"),"*.mid");juce::Component::SafePointer<DNAEditor> safe(this);chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,[safe](const juce::FileChooser& f){if(safe&&f.getResult()!=juce::File()){if(safe->p.exportMidi(f.getResult().withFileExtension("mid"))){safe->chameleon.trigger(eg::Mood::Commit);safe->feedback="MIDI EXPORTED";}else safe->feedback="MIDI EXPORT FAILED";}});}
 void rebuild(){refreshing=true;buttons.clear();sliders.clear();combos.clear();labels.clear();auto r=body.reduced(18);int w=r.getWidth(),x=r.getX(),y=r.getY(),h=r.getHeight();auto at=[&](int X,int Y,int W,int H){return juce::Rectangle<int>(x+X,y+Y,W,H);};int side=juce::jlimit(185,260,w/4),right=w-side;
 if(page==0){choice("KEY",&eg::Config::key,{"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"},at(0,55,side,33));choice("GENRE",&eg::Config::style,{"Tech House","Deep House","Melodic Techno"},at(0,96,side,33));label(eg::genreHint(p.getConfig().style),at(0,130,side,20));slider("Energy",&eg::Config::energy,0,100,at(0,158,side,34));slider("Movement",&eg::Config::movement,0,100,at(0,198,side,34));addButton("QUICK START",at(right,48,side,50),[this]{quickStart();},true);addButton(p.getRun()?"PAUSE OUTPUT":"PLAY WITH HOST",at(right,108,side,42),[this]{p.setRun(!p.getRun());chameleon.trigger(eg::Mood::Edit);refreshLater();},p.getRun());addButton("GENERATE",at(right,158,side,42),[this]{mutate(eg::Generate,"Generate");},true);addButton("EVOLVE",at(right,208,side,42),[this]{mutate(eg::Bounce,"Evolve");});addButton("KEEP",at(right,258,side,42),[this]{feedback.clear();chameleon.trigger(eg::Mood::Keep);++kept;history.push_back({p.getConfig(),p.getPattern(),"Kept"});if(history.size()>64)history.erase(history.begin());current=(int)history.size()-1;refreshLater();});addButton("COMMIT / MIDI",at(right,308,side,42),[this]{exportFile();});addButton("SETUP MIDI",at(0,240,side,38),[this]{page=5;resized();});const char* names[]={"DARKER","BOUNCE","SOUL","KICK SPACE","SWING","TENSION","STRIP DOWN","DRIVE"};int pw=(w-30)/4;for(int i=0;i<8;++i)addButton(names[i],at((i%4)*(pw+10),h-112+(i/4)*57,pw,48),[this,i,n=juce::String(names[i])]{mutate((eg::Mutation)i,n);});}
 else if(page==1){choice("GENRE",&eg::Config::style,{"Tech House","Deep House","Melodic Techno"},at(0,55,side,34));toggle("Kick aware",&eg::Config::kickAware,at(0,98,side,36));toggle("Bass lock",&eg::Config::lockBass,at(0,142,side,36));toggle("Rhythm lock",&eg::Config::lockRhythm,at(0,186,side,36));toggle("Kick MIDI out",&eg::Config::kickOut,at(0,230,side,36));const char* names[]={"Swing","Syncopation","Note length","Velocity","Movement","Kick clearance"};int eg::Config::*fields[]={&eg::Config::swing,&eg::Config::sync,&eg::Config::length,&eg::Config::velocity,&eg::Config::movement,&eg::Config::clearance};for(int i=0;i<6;i++)slider(names[i],fields[i],i==0?50:0,i==0?75:100,at(right,55+i*44,side,37));addButton("MORE BOUNCE",at(0,h-52,side,40),[this]{mutate(eg::Bounce,"Bounce");});addButton("AWAY FROM KICK",at(right,h-52,side,40),[this]{mutate(eg::Space,"Kick space");});}
 else if(page==2){choice("GENRE",&eg::Config::style,{"Tech House","Deep House","Melodic Techno"},at(0,55,side+30,34));choice("Progression",&eg::Config::prog,{},at(0,98,side+30,34));choice("Voicing",&eg::Config::voicing,{"Close","Wide","Rootless","Open"},at(0,141,side+30,34));choice("Rhythm",&eg::Config::rhythm,{"Offbeat","Syncopated","Sustained"},at(0,184,side+30,34));toggle("Chord lock",&eg::Config::lockChords,at(0,230,side,40));addButton("OPEN VOICING",at(0,280,side,40),[this]{mutate(eg::Soul,"Voicing");});addButton("MORE TENSION",at(0,330,side,40),[this]{mutate(eg::Tension,"Tension");});}
 else if(page==3){addButton("PREVIOUS",at(0,45,side,38),[this]{restore(current-1);});addButton("NEXT",at(side+10,45,side,38),[this]{restore(current+1);});int first=std::max(0,(int)history.size()-12);int cw=(w-30)/4;for(int i=first;i<(int)history.size();i++){int n=i-first;addButton(juce::String(i+1)+" · "+history[i].title,at((n%4)*(cw+10),105+(n/4)*55,cw,44),[this,i]{restore(i);},i==current);}}
 else if(page==4){label("Session keeps: "+juce::String(kept),at(0,55,w,34));label("Captured variants: "+juce::String((int)history.size()),at(0,96,w,34));label("Preference training and MIDI import are not implemented in this build.",at(0,148,w,34));label("Keep saves a session snapshot; project state saves the current pattern.",at(0,190,w,34));}
 else {label("External output · select an existing loopMIDI port",at(0,50,w,32));auto* c=combos.add(new juce::ComboBox());auto ports=juce::MidiOutput::getAvailableDevices();int id=1;int selected=0;for(auto d:ports){c->addItem(d.name,id);if(d.name==p.bridge.port())selected=id;id++;}if(!selected){c->addItem(p.bridge.port()+" (not detected)",id);selected=id;}c->setSelectedId(selected,juce::dontSendNotification);addAndMakeVisible(c);c->setBounds(at(0,88,w/2,40));c->onChange=[this,c,ports]{int n=c->getSelectedId()-1;if(n>=0&&n<ports.size())p.bridge.setPort(ports[n].name);};addButton("RESCAN PORTS",at(w/2+10,88,side,40),[this]{refreshLater();});addButton(p.bridge.isArmed()?"DISARM OUTPUT":"ARM OUTPUT",at(0,145,side,42),[this]{p.bridge.arm(!p.bridge.isArmed());chameleon.trigger(eg::Mood::Connect);refreshLater();},p.bridge.isArmed());addButton("TEST MIDI (CH 1)",at(side+12,145,side,42),[this]{if(!p.playing.load())p.bridge.testNote();});addButton("PANIC",at(2*(side+12),145,side,42),[this]{p.setRun(false);p.bridge.arm(false);refreshLater();});label("Reason External Control Bus A → EGL Notes",at(0,210,w,30));label("CH 1 · Chords     CH 2 · Bass     CH 3 · Optional kick",at(0,247,w,30));label("Sync: host transport / PPQ · 4/4 only. Start Reason to hear the loop.",at(0,284,w,30));label("Do not route the output back to this plugin. EGL Clock is reserved.",at(0,318,w,30));addButton("EXPORT MIDI",at(0,h-55,side,42),[this]{exportFile();});}
 refreshing=false;repaint();}
 void drawGrid(juce::Graphics& g,juce::Rectangle<float> r,eg::Pattern pat){box(g,r,cyan);r.reduce(14,20);for(int i=0;i<=64;i++){float xx=r.getX()+r.getWidth()*i/64;g.setColour(white.withAlpha(i%16==0?.36f:i%4==0?.17f:.06f));g.drawVerticalLine((int)xx,r.getY(),r.getBottom());}for(int i=0;i<16;i++){g.setColour(pink.withAlpha(.65f));g.fillRoundedRectangle(r.getX()+r.getWidth()*i/16,r.getY()+12,6,22,2);}for(int i=0;i<pat.n;i++){auto n=pat.notes[i];if(n.ch!=2)continue;float yy=r.getBottom()-15-(n.pitch-24)*3.0f;g.setColour(cyan.withAlpha(.85f));g.fillRoundedRectangle(r.getX()+r.getWidth()*n.tick/eg::LOOP,juce::jlimit(r.getY()+45,r.getBottom()-12,yy),juce::jmax(3.0f,r.getWidth()*n.dur/eg::LOOP),9,2);}if(p.playing){g.setColour(white);g.drawVerticalLine((int)(r.getX()+r.getWidth()*p.phase.load()),r.getY(),r.getBottom());}}
 void drawOrb(juce::Graphics& g,juce::Rectangle<float> a,int side,const eg::Pattern& pat){
  const float cx=a.getCentreX(),cy=a.getY()+a.getHeight()*.34f,rad=juce::jmin(151.f,juce::jmin((a.getWidth()-2*side-40)/2,a.getHeight()*.225f));if(rad<20)return;
  const float phase=(float)p.phase.load()*juce::MathConstants<float>::twoPi;const bool live=p.playing.load();
  const float spin=fx.motion?(live?phase:fx.drift*.8f):0.f;
  const auto ca=candyColour(fx.palette.a),cb=candyColour(fx.palette.b),cc=candyColour(fx.palette.c);
  auto disc=[&](float r){return juce::Rectangle<float>(cx-r,cy-r,r*2,r*2);};
  auto sphere=disc(rad);
  for(int i=7;i>0;--i){g.setColour(ca.withAlpha(.007f+.006f*fx.pulse+.004f*fx.bloom));g.fillEllipse(disc(rad+float(i)*5.f));}
  // Contact shadow and orbital lens, then the transmissive sphere.
  g.setColour(juce::Colours::black.withAlpha(.42f));g.fillEllipse(cx-rad*.95f,cy+rad*.81f,rad*1.9f,rad*.35f);
  juce::ColourGradient depth(cb.interpolatedWith(white,.18f).withAlpha(.54f),cx-rad*.35f,cy-rad*.5f,juce::Colour(0x2403030a),cx+rad,cy+rad*.7f,true);depth.addColour(.31,cb.withAlpha(.33f));depth.addColour(.64,ca.withAlpha(.14f));depth.addColour(.83,juce::Colour(0x5904070d));g.setGradientFill(depth);g.fillEllipse(sphere);
  juce::ColourGradient bounce(ca.withAlpha(.19f+.035f*fx.pulse),cx+rad*(.85f+.1f*fx.drift),cy+rad*.5f,ca.withAlpha(0.f),cx-rad*.45f,cy-rad*.3f,true);g.setGradientFill(bounce);g.fillEllipse(sphere);
  // Stereo-colored helix with depth-dependent shading and rung brightness.
  const int count=84;auto point=[&](int n,float offset){float t=float(n)/count;float y=(t-.5f)*rad*1.58f;float envelope=std::sqrt(juce::jmax(0.f,1.f-(y/rad)*(y/rad)));float angle=t*juce::MathConstants<float>::twoPi*1.7f+offset+spin;return juce::Point<float>(cx+std::sin(angle)*rad*.55f*envelope,cy+y);};
  for(int i=3;i<count;i+=7){auto a1=point(i,0.f),b1=point(i,juce::MathConstants<float>::pi);g.setColour(white.withAlpha(.24f));g.drawLine(a1.x,a1.y,b1.x,b1.y,1.2f);}
  for(int lane=0;lane<2;++lane){float offset=lane*juce::MathConstants<float>::pi;auto col=lane?cc:ca;for(int i=1;i<=count;++i){auto u=point(i-1,offset),v=point(i,offset);float z=(std::cos(float(i)/count*juce::MathConstants<float>::twoPi*1.7f+offset+spin)+1.f)*.5f;g.setColour(col.withAlpha(.08f+z*.08f));g.drawLine(u.x,u.y,v.x,v.y,7.f+z*4.f);g.setColour(col.withAlpha(.35f+z*.6f));g.drawLine(u.x,u.y,v.x,v.y,2.f+z*3.f);g.setColour(white.withAlpha(z*.58f));g.drawLine(u.x,u.y,v.x,v.y,1.f);}}
  // Reflected crystal rim: a bright rim on one side, dark falloff on the other.
  juce::ColourGradient rim(white.withAlpha(.83f),cx-rad*.7f,cy-rad*.9f,ca.withAlpha(.7f),cx+rad*.7f,cy+rad*.9f,false);rim.addColour(.16,juce::Colour(0xffcedceb).withAlpha(.86f));rim.addColour(.32,cc.withAlpha(.82f));rim.addColour(.53,cb.withAlpha(.20f));rim.addColour(.83,ca.withAlpha(.82f));rim.addColour(.94,white.withAlpha(.74f));g.setGradientFill(rim);g.drawEllipse(sphere.reduced(1.f),2.4f);
  g.setColour(white.withAlpha(.12f));g.drawEllipse(sphere.reduced(5.f),1.f);
  juce::Path arc;arc.addCentredArc(cx,cy,rad*.91f,rad*.91f,0.f,-.84f,.60f,true);g.setColour(white.withAlpha(.25f));g.strokePath(arc,juce::PathStrokeType(2.f));
  // Orbit and optical reflection; separate from the moving helix.
  juce::Path orbit;orbit.addEllipse(cx-rad*1.15f,cy-rad*.30f,rad*2.30f,rad*.60f);orbit.applyTransform(juce::AffineTransform::rotation(-.32f+fx.drift*.055f,cx,cy));g.setColour(ca.withAlpha(.24f));g.strokePath(orbit,juce::PathStrokeType(1.f));
  auto highlight=juce::Rectangle<float>(cx-rad*(.66f-.14f*fx.drift),cy-rad*.72f,rad*.7f,rad*.18f);juce::ColourGradient shine(white.withAlpha(.52f),highlight.getCentre(),white.withAlpha(0.f),highlight.getBottomRight(),true);g.setGradientFill(shine);g.fillEllipse(highlight);
  // Two restrained studio-light reflections emphasize the clearcoat curvature.
  juce::Path reflected;reflected.addCentredArc(cx,cy,rad*.94f,rad*.94f,0.f,-1.12f,-.28f,true);g.setColour(juce::Colour(0xffdfe9f5).withAlpha(.62f));g.strokePath(reflected,juce::PathStrokeType(2.5f));
  juce::Path reflectedLow;reflectedLow.addCentredArc(cx,cy,rad*.86f,rad*.86f,0.f,1.93f,2.58f,true);g.setColour(ca.interpolatedWith(white,.48f).withAlpha(.38f));g.strokePath(reflectedLow,juce::PathStrokeType(1.6f));
  const auto cfg=p.getConfig();g.setColour(white);g.setFont(juce::Font(juce::FontOptions(15.f,juce::Font::bold)));juce::String status=!p.bridge.isConnected()?"CONNECT MIDI":live?"LIVE GROOVE":p.getRun()?"PRESS PLAY IN REASON":"OUTPUT PAUSED";
  const float labelY=cy+rad+12.f;g.drawText(status,juce::Rectangle<float>(cx-rad-15.f,labelY,(rad+15.f)*2.f,20.f),juce::Justification::centred,true);
  g.setFont(13.f);g.setColour(white.withAlpha(.68f));g.drawText(juce::String(keys[cfg.key])+" minor  /  "+juce::String(p.bpm.load(),1)+" BPM",juce::Rectangle<float>(cx-rad-15.f,labelY+21.f,(rad+15.f)*2.f,18.f),juce::Justification::centred);
  // A readable immediate answer to what the random generator actually made.
  const float total=juce::jmin(390.f,a.getWidth()-2*side-28.f),cw=(total-18.f)/4.f;float x=cx-total/2.f,y=a.getBottom()-155.f;
  for(int i=0;i<4;++i){juce::Rectangle<float> tile(x+i*(cw+6),y,cw,34.f);glass(g,tile,pink,fx,8.f,live&&int(p.phase.load()*4)==i);g.setColour(white);g.setFont(14.f);g.drawText(juce::String(eg::chordName(pat.roots[i]))+eg::qualityName(pat.qualities[i]),tile.reduced(3.f),juce::Justification::centred,true);}
 }
public:
 explicit DNAEditor(DNAProcessor& proc):AudioProcessorEditor(proc),p(proc){setLookAndFeel(&lf);lf.setColour(juce::TextButton::textColourOffId,white);lf.setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xcc191027));lf.setColour(juce::ComboBox::textColourId,white);lf.setColour(juce::ComboBox::outlineColourId,violet.withAlpha(.5f));lf.setColour(juce::Slider::textBoxTextColourId,white);lf.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);history.push_back({p.getConfig(),p.getPattern(),"Origin"});for(int i=0;i<6;i++){auto* b=nav.add(new juce::TextButton(pages[i]));addAndMakeVisible(b);b->onClick=[this,i]{page=i;resized();};}addAndMakeVisible(motionButton);motionButton.setColour(juce::TextButton::buttonColourId,juce::Colour(0x99231a39));
 motionButton.setTooltip("Full candy motion / Calm static palette");motionButton.onClick=[this]{chameleon.setMotion(!chameleon.isMotion());motionButton.setButtonText(chameleon.isMotion()?"FX: FULL":"FX: CALM");lastFrame=juce::Time::getMillisecondCounterHiRes();startTimerHz(chameleon.isMotion()?30:15);timerCallback();};
 setResizable(true,true);setResizeLimits(1040,650,1920,1200);setSize(1180,720);startTimerHz(30);}
 ~DNAEditor()override{stopTimer();setLookAndFeel(nullptr);}
 void resized()override{auto r=getLocalBounds().reduced(18);auto top=r.removeFromTop(54);top.removeFromLeft(222);for(int i=0;i<6;i++){nav[i]->setBounds(top.removeFromLeft(112).reduced(3,9));nav[i]->setColour(juce::TextButton::buttonColourId,i==page?pink.withAlpha(.32f):juce::Colour(0xaa1c122b));}motionButton.setBounds(top.removeFromRight(100).reduced(3,9));chameleon.setPage(page);r.removeFromBottom(36);body=r;rebuild();}
 void timerCallback()override{
  const double now=juce::Time::getMillisecondCounterHiRes();const float dt=float((now-lastFrame)/1000.0);lastFrame=now;
  fx=chameleon.advance(dt,p.playing.load(),float(p.phase.load()));lf.setFrame(fx);
  const auto tint=candyColour(fx.palette.a);
  for(auto* s:sliders)if(s->findColour(juce::Slider::trackColourId)!=tint)s->setColour(juce::Slider::trackColourId,tint);
  for(auto* c:combos){const auto edge=tint.withAlpha(.44f);if(c->findColour(juce::ComboBox::outlineColourId)!=edge)c->setColour(juce::ComboBox::outlineColourId,edge);}
  repaint();for(auto* b:nav)b->repaint();for(auto* b:buttons)b->repaint();motionButton.repaint();
 }
 void paint(juce::Graphics& g)override{
  auto r=getLocalBounds().toFloat();g.fillAll(bg);
  // Ambient optical layers seen through the smoked crystal, not a flat blue fill.
  const auto ca=candyColour(fx.palette.a),cb=candyColour(fx.palette.b),cc=candyColour(fx.palette.c);
  juce::ColourGradient a1(cb.withAlpha(.17f+.045f*fx.bloom),r.getX()+r.getWidth()*(.13f+.06f*fx.drift),r.getY()+r.getHeight()*.10f,cb.withAlpha(0.f),r.getCentreX(),r.getCentreY(),true);g.setGradientFill(a1);g.fillRect(r);
  juce::ColourGradient a2(ca.withAlpha(.12f+.025f*fx.pulse),r.getRight()-20.f-r.getWidth()*.045f*fx.drift,r.getBottom(),ca.withAlpha(0.f),r.getCentreX(),r.getCentreY(),true);g.setGradientFill(a2);g.fillRect(r);
  juce::ColourGradient a3(cc.withAlpha(.065f+.045f*fx.bloom),r.getWidth()*(.60f-.10f*fx.drift),r.getHeight()*.2f,cc.withAlpha(0.f),r.getWidth()*.30f,r.getHeight()*.85f,true);g.setGradientFill(a3);g.fillRect(r);
  for(int i=0;i<4;++i){juce::Path ribbon;ribbon.startNewSubPath(-60.f,r.getBottom()-r.getHeight()*.17f-i*12.f);ribbon.cubicTo(r.getWidth()*.2f,r.getHeight()*.25f-i*18.f+fx.drift*10.f,r.getWidth()*.78f,r.getHeight()*1.07f+i*9.f-fx.drift*8.f,r.getRight()+40.f,r.getHeight()*.24f+i*13.f);auto col=i%2?cc:ca;g.setColour(col.withAlpha(.035f));g.strokePath(ribbon,juce::PathStrokeType(23.f));g.setColour(col.withAlpha(.07f+.025f*fx.bloom));g.strokePath(ribbon,juce::PathStrokeType(5.f));g.setColour(col.withAlpha(.11f));g.strokePath(ribbon,juce::PathStrokeType(.7f));}
  box(g,juce::Rectangle<float>(18,18,r.getWidth()-36,54));title(g,"ECHO GROOVE DNA",{33,24,216,40},21);box(g,body.toFloat());title(g,pages[page],body.reduced(18).withHeight(38),28);
  auto a=body.reduced(18).toFloat();auto pat=p.getPattern();int w=(int)a.getWidth(),side=juce::jlimit(185,260,w/4);
  if(page==0){drawOrb(g,a,side,pat);g.setColour(white.withAlpha(.50f));g.setFont(12.f);g.drawText("Genre-aware / same key",juce::Rectangle<float>(a.getRight()-side,a.getY()+32.f,(float)side,16.f),juce::Justification::centred,true);}
 if(page==1)drawGrid(g,{a.getX()+side+12,a.getY()+55,a.getWidth()-side*2-24,a.getHeight()-125},pat);if(page==2){auto area=juce::Rectangle<float>(a.getX()+side+55,a.getY()+65,a.getWidth()-side-70,155);float cw=(area.getWidth()-30)/4;for(int i=0;i<4;i++){auto tile=juce::Rectangle<float>(area.getX()+i*(cw+10),area.getY(),cw,145);box(g,tile,pink);title(g,"BAR "+juce::String(i+1),tile.toNearestInt().reduced(12).withHeight(25),14);title(g,juce::String(eg::chordName(pat.roots[i]))+eg::qualityName(pat.qualities[i]),tile.toNearestInt().reduced(12).translated(0,39).withHeight(46),25);}}if(page==5){g.setColour(p.bridge.isConnected()?cyan:pink);g.setFont(17.f);g.drawText(p.bridge.isConnected()?"MIDI PORT OPEN":"OUTPUT NOT CONNECTED",a.toNearestInt().withTrimmedTop(365).withHeight(28),juce::Justification::centredLeft);g.setColour(white);g.drawText("Sent: "+juce::String((juce::int64)p.bridge.count())+"   Dropped: "+juce::String((juce::int64)p.bridge.lost()),a.toNearestInt().withTrimmedTop(396).withHeight(25),juce::Justification::centredLeft);}
 g.setColour(p.bridge.isConnected()?cyan:white.withAlpha(.7f));g.setFont(13.f);g.drawText(juce::String(p.bridge.isConnected()?"MIDI CONNECTED":"MIDI OFFLINE")+"   /   "+(p.hostOK?"HOST SYNC":"WAITING FOR HOST")+"   /   "+(p.playing?"PLAYING":"STOPPED")+(p.pending?"   /   CHANGE QUEUED":"")+(feedback.isNotEmpty()?"   /   "+feedback:juce::String()),getLocalBounds().reduced(25).removeFromBottom(26),juce::Justification::centredLeft,true);}
};
}
juce::AudioProcessorEditor* DNAProcessor::createEditor(){return new DNAEditor(*this);}
