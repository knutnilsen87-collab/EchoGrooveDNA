#include "Plugin.h"
#include "Chameleon.h"
#include "NoirLayout.h"
#include "ui/NeonRenderer.h"
#include <memory>
#include <functional>
#include <vector>
namespace {
const juce::Colour bg(0xff050505), navy(0xff070a0f), gold(0xffd8b56a), cyan(0xff00e5ff),
 pink(0xffff2d8a), violet(0xffa855f7), white(0xffe9edf2), muted(0xff8e98a6);
const char* pages[]={"PLAY","BASS LAB","HARMONY","EVOLUTION","MY DNA","SETTINGS","ADVANCED FX"};
const char* keys[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
// Use installed brand faces where available; native fallbacks keep the VST self-contained.
enum class FontRole { UI, Display, Data };
juce::Font noirFont(float size, FontRole role=FontRole::UI, bool bold=false){
 static const auto names=juce::Font::findAllTypefaceNames();
 static const auto changaStyles=names.contains("Changa",true)?juce::Font::findAllTypefaceStyles("Changa"):juce::StringArray{};
 juce::Font font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain));
 if(role==FontRole::Data){
  const auto name=names.contains("JetBrains Mono",true)?juce::String("JetBrains Mono"):juce::Font::getDefaultMonospacedFontName();
  font=juce::Font(juce::FontOptions(name,size,bold?juce::Font::bold:juce::Font::plain));
 }else if(role==FontRole::Display&&names.contains("Changa",true)){
  if(changaStyles.contains("SemiBold",true))font=juce::Font(juce::FontOptions("Changa","SemiBold",size));
  else if(changaStyles.contains("Semi Bold",true))font=juce::Font(juce::FontOptions("Changa","Semi Bold",size));
  else font=juce::Font(juce::FontOptions("Changa",size,juce::Font::bold));
 }else if(names.contains("Inter",true))font=juce::Font(juce::FontOptions("Inter",size,bold||role==FontRole::Display?juce::Font::bold:juce::Font::plain));
 if(role==FontRole::Display)font.setExtraKerningFactor(.15f);
 return font;
}
juce::Colour candyColour(eg::CandyRGB c){return juce::Colour::fromFloatRGBA(c.r,c.g,c.b,1.f);}
// Smoked crystal. Colour lives in the reflections, not large saturated surfaces.
void glass(juce::Graphics& g,juce::Rectangle<float> r,juce::Colour accent,const eg::CandyFrame& fx,float radius=14.f,bool bright=false){
 if(r.isEmpty())return;
 auto a=candyColour(fx.palette.a), b=candyColour(fx.palette.b), c=candyColour(fx.palette.c);
 g.setColour(juce::Colours::black.withAlpha(.30f));g.fillRoundedRectangle(r.translated(0.f,3.f),radius);
 juce::ColourGradient body(juce::Colour(0x45232b35),r.getTopLeft(),juce::Colour(0x9504070b),r.getBottomRight(),false);
 body.addColour(.38,juce::Colour(0x170b1118));body.addColour(.72,b.withAlpha(bright?.085f:.02f));g.setGradientFill(body);g.fillRoundedRectangle(r,radius);
 juce::Path surface;surface.addRoundedRectangle(r,radius);g.saveState();g.reduceClipRegion(surface);
 juce::Path reflection;reflection.startNewSubPath(r.getX(),r.getY());reflection.lineTo(r.getRight(),r.getY());reflection.lineTo(r.getRight(),r.getY()+r.getHeight()*.10f);reflection.quadraticTo(r.getCentreX(),r.getY()+r.getHeight()*.18f,r.getX(),r.getY()+r.getHeight()*.07f);reflection.closeSubPath();
 juce::ColourGradient coat(white.withAlpha(bright?.16f:.055f),r.getX()+r.getWidth()*(.25f+.10f*fx.drift),r.getY(),white.withAlpha(0.f),r.getCentreX(),r.getY()+r.getHeight()*.22f,false);g.setGradientFill(coat);g.fillPath(reflection);g.restoreState();
 juce::ColourGradient rim(white.withAlpha(bright?.40f:.14f),r.getTopLeft(),accent.withAlpha(bright?.62f:.09f),r.getBottomRight(),false);
 rim.addColour(.38,a.withAlpha(bright?.28f:.035f));rim.addColour(.67,juce::Colours::black.withAlpha(.34f));rim.addColour(.88,c.withAlpha(bright?.28f+.16f*fx.bloom:.035f));g.setGradientFill(rim);g.drawRoundedRectangle(r.reduced(.6f),radius,1.2f);
 if(bright){auto inner=r.reduced(2.5f);g.setColour(white.withAlpha(.085f));g.drawRoundedRectangle(inner,std::max(1.f,radius-2.5f),1.f);}
}
class CrystalLook final:public juce::LookAndFeel_V4{
 eg::CandyFrame fx{eg::pagePalette(0),0.f,0.f,0.f,true};
public:
 void setFrame(const eg::CandyFrame& frame){fx=frame;}
 juce::Font getTextButtonFont(juce::TextButton& b,int height) override {
  if(b.getButtonText()=="GENERATE")return noirFont(24.f,FontRole::Display,true);
  if(b.getComponentID()=="noir-tab")return noirFont(13.f,FontRole::Display,true);
  return noirFont(juce::jlimit(12.f,14.f,height*.36f),FontRole::UI,true);
 }
 juce::Font getLabelFont(juce::Label& l) override{return noirFont(l.getFont().getHeight());}
 juce::Font getComboBoxFont(juce::ComboBox&) override{return noirFont(14.f);}
 juce::Font getPopupMenuFont() override{return noirFont(14.f);}
 void drawButtonBackground(juce::Graphics& g,juce::Button& button,const juce::Colour& colour,bool hover,bool down) override{
  auto r=button.getLocalBounds().toFloat().reduced(1.5f);if(down)r=r.reduced(1.f).translated(0.f,1.f);
  const bool primary=button.getButtonText()=="GENERATE", selected=colour.getRed()>120;
  const bool panic=button.getButtonText()=="PANIC";
  if(button.getComponentID()=="noir-settings"){if(hover||selected){g.setColour(white.withAlpha(.06f));g.fillRoundedRectangle(r,7.f);}eg::ui::gear(g,r,selected?gold:muted);return;}
  if(button.getComponentID()=="noir-tab"){
   if(hover||selected){g.setColour(white.withAlpha(selected?.055f:.035f));g.fillRoundedRectangle(r,7.f);}
   if(selected){g.setColour(gold);g.fillRoundedRectangle(r.getCentreX()-r.getWidth()*.24f,r.getBottom()-2.f,r.getWidth()*.48f,2.f,1.f);}return;
  }
  if(primary){
   const auto edge=gold.interpolatedWith(candyColour(fx.palette.a),.14f*fx.bloom);
   for(int i=4;i>0;--i){g.setColour(edge.withAlpha((hover?.035f:.018f)*(5-i)));g.fillRoundedRectangle(r.expanded(float(i)*1.5f),17.f);}
   juce::ColourGradient metal(eg::ui::goldLight,r.getX(),r.getY(),eg::ui::goldShadow,r.getX(),r.getBottom(),false);
   metal.addColour(.30,hover?juce::Colour(0xffe0c07b):edge);metal.addColour(.84,eg::ui::goldShadow);
   g.setGradientFill(metal);g.fillRoundedRectangle(r,13.f);g.setColour(white.withAlpha(.52f));g.drawRoundedRectangle(r.reduced(.7f),12.5f,1.f);
   g.setColour(juce::Colours::white.withAlpha(.42f));g.drawLine(r.getX()+18,r.getY()+2.f,r.getRight()-18,r.getY()+2.f,1.f);return;
  }
  const auto accent=panic?juce::Colour(0xffe15a67):selected?gold:candyColour(fx.palette.a);
  glass(g,r,accent,fx,8.f,selected||hover);
  if(selected||hover){g.setColour(accent.withAlpha(selected?.065f:.035f));g.fillRoundedRectangle(r.reduced(2.f),6.f);}
 }
};
// Native OS drag source. Clicking the tile invokes the regular save dialog.
class MidiDragTile final:public juce::Component{
 bool dragged=false;
public:
 std::function<void()> onSave,onDrag;
 MidiDragTile(){setMouseCursor(juce::MouseCursor::DraggingHandCursor);setWantsKeyboardFocus(true);setTitle("Drag MIDI to Reason");setDescription("Drag the four-bar MIDI file into a compatible host. Click or press Enter to save a copy.");}
 void paint(juce::Graphics& g)override{
  auto r=getLocalBounds().toFloat().reduced(1.5f);const bool active=isEnabled();const auto accent=active?cyan:muted;
  juce::ColourGradient fill(accent.withAlpha(isMouseOver()?.18f:.105f),r.getTopLeft(),navy.withAlpha(.9f),r.getBottomRight(),false);g.setGradientFill(fill);g.fillRoundedRectangle(r,11.f);
  g.setColour(accent.withAlpha(active?.76f:.25f));g.drawRoundedRectangle(r.reduced(.6f),11.f,1.3f);
  auto icon=r.removeFromLeft(57.f).reduced(13.f,12.f);g.setColour(accent);g.drawRoundedRectangle(icon,3.f,1.4f);for(int i=0;i<3;++i)g.fillRoundedRectangle(icon.getX()+4,icon.getY()+6.f+i*7.f,icon.getWidth()-8.f-float(i)*3.f,3.f,1.f);
  g.setColour(active?white:muted);g.setFont(noirFont(15.f,FontRole::Display,true));g.drawText("DRAG MIDI TO REASON",r.removeFromTop(30.f).reduced(3.f,0.f),juce::Justification::bottomLeft,true);
  g.setColour(muted);g.setFont(noirFont(11.5f));g.drawText("4 bars / Click to save / Preview off after import",r.reduced(3.f,0.f),juce::Justification::centredLeft,true);
  if(hasKeyboardFocus(false)){g.setColour(white.withAlpha(.6f));g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(3.f),9.f,1.f);}
 }
 void mouseEnter(const juce::MouseEvent&)override{repaint();}void mouseExit(const juce::MouseEvent&)override{repaint();}
 void mouseDown(const juce::MouseEvent&)override{dragged=false;}
 void mouseDrag(const juce::MouseEvent& e)override{if(isEnabled()&&!dragged&&e.getDistanceFromDragStart()>6){dragged=true;if(onDrag)onDrag();}}
 void mouseUp(const juce::MouseEvent& e)override{if(isEnabled()&&!dragged&&getLocalBounds().contains(e.getPosition())&&onSave)onSave();}
 bool keyPressed(const juce::KeyPress& k)override{if(isEnabled()&&(k==juce::KeyPress::returnKey||k==juce::KeyPress::spaceKey)){if(onSave)onSave();return true;}return false;}
};
class DNAEditor final:public juce::AudioProcessorEditor,private juce::Timer{
 DNAProcessor& p;int page=0;bool refreshing=false;CrystalLook lf;juce::Rectangle<int> body;
 eg::Chameleon chameleon;eg::CandyFrame fx{eg::pagePalette(0),0.f,0.f,0.f,true};
 juce::TextButton motionButton{"FX: FULL"};MidiDragTile midiDrag;eg::ui::ChassisGrain grain;eg::ui::RecessedScreen screen;unsigned frameCounter=0;double lastFrame=juce::Time::getMillisecondCounterHiRes();juce::String feedback;
 juce::OwnedArray<juce::TextButton> nav,buttons;juce::OwnedArray<juce::Slider> sliders;juce::OwnedArray<juce::ComboBox> combos;juce::OwnedArray<juce::Label> labels;
 struct Snapshot{eg::Config config;eg::Pattern pattern;juce::String title;};std::vector<Snapshot> history;int current=0,kept=0;std::unique_ptr<juce::FileChooser> chooser;
 void box(juce::Graphics& g,juce::Rectangle<float> r,juce::Colour accent=violet){glass(g,r,accent,fx);}
 void title(juce::Graphics& g,juce::String s,juce::Rectangle<int> r,float size=18){g.setColour(white);g.setFont(noirFont(size,FontRole::Display,true));g.drawText(s,r,juce::Justification::centredLeft,true);}
 void addButton(juce::String text,juce::Rectangle<int> r,std::function<void()> cb,bool active=false){auto* b=buttons.add(new juce::TextButton(text));addAndMakeVisible(b);b->setBounds(r);b->setColour(juce::TextButton::buttonColourId,active?gold.withAlpha(.25f):juce::Colour(0x99151a21));if(text=="GENERATE")b->setColour(juce::TextButton::textColourOffId,juce::Colour(0xff171107));b->onClick=std::move(cb);}
 void label(juce::String text,juce::Rectangle<int> r){auto* l=labels.add(new juce::Label({},text));l->setColour(juce::Label::textColourId,muted);l->setFont(noirFont(13.f));l->setJustificationType(juce::Justification::centredLeft);addAndMakeVisible(l);l->setBounds(r);}
 void slider(juce::String name,int eg::Config::*field,int lo,int hi,juce::Rectangle<int> r){label(name,r.removeFromLeft(125));auto* s=sliders.add(new juce::Slider(juce::Slider::LinearHorizontal,juce::Slider::TextBoxRight));s->setRange(lo,hi,1);s->setValue(p.getConfig().*field,juce::dontSendNotification);s->setTextBoxStyle(juce::Slider::TextBoxRight,false,44,22);s->setColour(juce::Slider::trackColourId,gold);addAndMakeVisible(s);s->setBounds(r);s->onValueChange=[this,s,field]{if(refreshing)return;auto c=p.getConfig();c.*field=(int)s->getValue();p.update(c);chameleon.trigger(eg::Mood::Edit);};}
 void choice(juce::String name,int eg::Config::*field,std::initializer_list<const char*> values,juce::Rectangle<int> r){label(name,r.removeFromLeft(field==&eg::Config::style?65:100));auto* c=combos.add(new juce::ComboBox());int i=1;if(field==&eg::Config::prog){for(int j=0;j<eg::PROGRESSION_COUNT;++j)c->addItem(eg::progression(p.getConfig().style,j).name,i++);}else for(auto v:values)c->addItem(v,i++);c->setSelectedId(p.getConfig().*field+1,juce::dontSendNotification);addAndMakeVisible(c);c->setBounds(r);c->onChange=[this,c,field]{auto cfg=p.getConfig();if(c->getSelectedId()<1)return;if(field==&eg::Config::style)cfg=eg::selectGenre(cfg,c->getSelectedId()-1);else cfg.*field=c->getSelectedId()-1;record(cfg,"Edit "+c->getText());};}
 void toggle(juce::String name,bool eg::Config::*field,juce::Rectangle<int> r){auto c=p.getConfig();addButton(name+((c.*field)?"  ON":"  OFF"),r,[this,field]{auto cfg=p.getConfig();cfg.*field=!(cfg.*field);p.update(cfg);chameleon.trigger(eg::Mood::Edit);refreshLater();},c.*field);}
 void refreshLater(){juce::Component::SafePointer<DNAEditor> safe(this);juce::MessageManager::callAsync([safe]{if(safe)safe->rebuild();});}
 void record(eg::Config c,juce::String name,eg::Mood mood=eg::Mood::Edit){feedback.clear();chameleon.trigger(mood);p.update(c);history.push_back({p.getConfig(),p.getPattern(),name});if(history.size()>64)history.erase(history.begin());current=(int)history.size()-1;refreshLater();}
 void mutate(eg::Mutation m,juce::String name){
  static constexpr eg::Mood moods[]={eg::Mood::Darker,eg::Mood::Bounce,eg::Mood::Soul,eg::Mood::Space,eg::Mood::Swing,eg::Mood::Tension,eg::Mood::Strip,eg::Mood::Drive,eg::Mood::Generate};
  record(eg::mutate(p.getConfig(),m),name,name=="Evolve"?eg::Mood::Evolve:moods[static_cast<int>(m)]);
 }
 void quickStart(){auto c=eg::quickStart(p.getConfig(),(uint32_t)juce::Random::getSystemRandom().nextInt());record(c,"Generate",eg::Mood::QuickStart);p.setPreview(true);}

 void restore(int index){if(index<0||index>=(int)history.size())return;current=index;feedback.clear();chameleon.trigger(eg::Mood::Restore);p.restore(history[index].config,history[index].pattern);refreshLater();}
 void exportFile(){chooser=std::make_unique<juce::FileChooser>("Export four-bar MIDI",juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Echo Groove DNA.mid"),"*.mid");juce::Component::SafePointer<DNAEditor> safe(this);chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles|juce::FileBrowserComponent::warnAboutOverwriting,[safe](const juce::FileChooser& f){if(safe&&f.getResult()!=juce::File()){if(safe->p.exportMidi(f.getResult().withFileExtension("mid"))){safe->chameleon.trigger(eg::Mood::Commit);safe->feedback="MIDI EXPORTED";}else safe->feedback="MIDI EXPORT FAILED";}});}
 void keepGroove(){feedback="GROOVE KEPT";chameleon.trigger(eg::Mood::Keep);++kept;history.push_back({p.getConfig(),p.getPattern(),"Kept"});if(history.size()>64)history.erase(history.begin());current=(int)history.size()-1;refreshLater();}
 void beginMidiDrag(){
  auto dir=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("EchoGrooveDNA");
  if(dir.createDirectory().failed()){feedback="MIDI TEMP FOLDER UNAVAILABLE - CLICK TO SAVE";return;}
  auto file=dir.getNonexistentChildFile("Echo Groove DNA", ".mid");
  if(!p.exportMidi(file)||file.getSize()==0){file.deleteFile();feedback="MIDI EXPORT FAILED";return;}
  juce::StringArray files;files.add(file.getFullPathName());
  if(juce::DragAndDropContainer::performExternalDragDropOfFiles(files,false,&midiDrag)){
   chameleon.trigger(eg::Mood::Commit);feedback="MIDI DRAG STARTED / Switch preview off after import";
  }else{feedback="DRAG UNAVAILABLE - CLICK TO SAVE";}
  // Retain the temp MIDI: hosts may read it asynchronously after the drop.
 }
 void rebuild(){refreshing=true;buttons.clear();sliders.clear();combos.clear();labels.clear();auto r=body.reduced(18);int w=r.getWidth(),x=r.getX(),y=r.getY(),h=r.getHeight();auto at=[&](int X,int Y,int W,int H){return juce::Rectangle<int>(x+X,y+Y,W,H);};int side=juce::jlimit(185,260,w/4),right=w-side;
 if(page==0){
  const auto l=eg::noirLayout(w,h);auto place=[&](eg::NoirRect r){return at(r.x,r.y,r.w,r.h);};
  choice("GENRE",&eg::Config::style,{"Tech House","Deep House","Melodic Techno"},place(l.genre));
  choice("KEY",&eg::Config::key,{"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"},place(l.key));
  addButton(p.previewEnabled()?"PREVIEW: ON":"PREVIEW: OFF",place(l.live),[this]{p.setPreview(!p.previewEnabled());chameleon.trigger(eg::Mood::Connect);refreshLater();},p.previewEnabled());
  addButton("GENERATE",place(l.generate),[this]{quickStart();},true);
  addButton("ADVANCED FX  >",place(l.advanced),[this]{page=6;resized();});
  addButton("KEEP",place(l.keep),[this]{keepGroove();});
  midiDrag.setBounds(place(l.drag));midiDrag.setEnabled(p.getPattern().n>0);
 }
 else if(page==1){choice("GENRE",&eg::Config::style,{"Tech House","Deep House","Melodic Techno"},at(0,55,side,34));toggle("Kick aware",&eg::Config::kickAware,at(0,98,side,36));toggle("Bass lock",&eg::Config::lockBass,at(0,142,side,36));toggle("Rhythm lock",&eg::Config::lockRhythm,at(0,186,side,36));toggle("Kick MIDI out",&eg::Config::kickOut,at(0,230,side,36));const char* names[]={"Swing","Syncopation","Note length","Velocity","Movement","Kick clearance"};int eg::Config::*fields[]={&eg::Config::swing,&eg::Config::sync,&eg::Config::length,&eg::Config::velocity,&eg::Config::movement,&eg::Config::clearance};for(int i=0;i<6;i++)slider(names[i],fields[i],i==0?50:0,i==0?75:100,at(right,55+i*44,side,37));addButton("MORE BOUNCE",at(0,h-52,side,40),[this]{mutate(eg::Bounce,"Bounce");});addButton("AWAY FROM KICK",at(right,h-52,side,40),[this]{mutate(eg::Space,"Kick space");});}
 else if(page==2){choice("GENRE",&eg::Config::style,{"Tech House","Deep House","Melodic Techno"},at(0,55,side+30,34));choice("Progression",&eg::Config::prog,{},at(0,98,side+30,34));choice("Voicing",&eg::Config::voicing,{"Close","Wide","Rootless","Open"},at(0,141,side+30,34));choice("Rhythm",&eg::Config::rhythm,{"Offbeat","Syncopated","Sustained"},at(0,184,side+30,34));toggle("Chord lock",&eg::Config::lockChords,at(0,230,side,40));addButton("OPEN VOICING",at(0,280,side,40),[this]{mutate(eg::Soul,"Voicing");});addButton("MORE TENSION",at(0,330,side,40),[this]{mutate(eg::Tension,"Tension");});}
 else if(page==3){addButton("PREVIOUS",at(0,45,side,38),[this]{restore(current-1);});addButton("NEXT",at(side+10,45,side,38),[this]{restore(current+1);});int first=std::max(0,(int)history.size()-12);int cw=(w-30)/4;for(int i=first;i<(int)history.size();i++){int n=i-first;addButton(juce::String(i+1)+" · "+history[i].title,at((n%4)*(cw+10),105+(n/4)*55,cw,44),[this,i]{restore(i);},i==current);}}
 else if(page==4){label("Session keeps: "+juce::String(kept),at(0,55,w,34));label("Captured variants: "+juce::String((int)history.size()),at(0,96,w,34));label("Preference training and MIDI import are not implemented in this build.",at(0,148,w,34));label("Keep saves a session snapshot; project state saves the current pattern.",at(0,190,w,34));}
 else if(page==5){label("External output · select an existing loopMIDI port",at(0,50,w,32));auto* c=combos.add(new juce::ComboBox());auto ports=juce::MidiOutput::getAvailableDevices();int id=1;int selected=0;for(auto d:ports){c->addItem(d.name,id);if(d.name==p.bridge.port())selected=id;id++;}if(!selected){c->addItem(p.bridge.port()+" (not detected)",id);selected=id;}c->setSelectedId(selected,juce::dontSendNotification);addAndMakeVisible(c);c->setBounds(at(0,88,w/2,40));c->onChange=[this,c,ports]{int n=c->getSelectedId()-1;if(n>=0&&n<ports.size())p.bridge.setPort(ports[n].name);};addButton("RESCAN PORTS",at(w/2+10,88,side,40),[this]{refreshLater();});addButton(p.previewEnabled()?"DISARM OUTPUT":"ARM OUTPUT",at(0,145,side,42),[this]{p.setPreview(!p.previewEnabled());chameleon.trigger(eg::Mood::Connect);refreshLater();},p.bridge.isArmed());addButton("TEST MIDI (CH 1)",at(side+12,145,side,42),[this]{if(!p.hostPlaying.load()||!p.hostRecent())p.bridge.testNote();});addButton("PANIC",at(2*(side+12),145,side,42),[this]{p.setPreview(false);refreshLater();});label("Reason External Control Bus A → EGL Notes",at(0,210,w,30));label("CH 1 · Chords     CH 2 · Bass     CH 3 · Optional kick",at(0,247,w,30));label("Sync: host transport / PPQ · 4/4 only. Start Reason to hear the loop.",at(0,284,w,30));label("Do not route the output back to this plugin. EGL Clock is reserved.",at(0,318,w,30));addButton("EXPORT MIDI",at(0,h-55,side,42),[this]{exportFile();});}
 else if(page==6){
  const int half=(w-24)/2;
  slider("Energy",&eg::Config::energy,0,100,at(0,58,half,38));
  slider("Movement",&eg::Config::movement,0,100,at(half+24,58,half,38));
  label("Shape the current idea",at(0,110,w,22));
  const char* names[]={"DARKER","BOUNCE","SOUL","KICK SPACE","SWING","TENSION","STRIP DOWN","DRIVE"};
  const char* desc[]={"Mood","Syncopation","Voicing","Bass spacing","Timing","Harmony","Density","Energy"};
  int pw=(w-30)/4;for(int i=0;i<8;++i){int px=(i%4)*(pw+10),py=144+(i/4)*91;
   addButton(names[i],at(px,py,pw,52),[this,i,n=juce::String(names[i])]{mutate((eg::Mutation)i,n);});
   label(desc[i],at(px+8,py+52,pw-16,22));
  }
  addButton("BACK TO PLAY",at(0,h-58,side,42),[this]{page=0;resized();});
  addButton("EVOLVE",at(w/2-side/2,h-58,side,42),[this]{mutate(eg::Bounce,"Evolve");});
  addButton("KEEP",at(right,h-58,side,42),[this]{keepGroove();});
 }
 midiDrag.setVisible(page==0);

 refreshing=false;repaint();}
 void drawGrid(juce::Graphics& g,juce::Rectangle<float> r,eg::Pattern pat){box(g,r,cyan);r.reduce(14,20);for(int i=0;i<=64;i++){float xx=r.getX()+r.getWidth()*i/64;g.setColour(white.withAlpha(i%16==0?.36f:i%4==0?.17f:.06f));g.drawVerticalLine((int)xx,r.getY(),r.getBottom());}for(int i=0;i<16;i++){g.setColour(pink.withAlpha(.65f));g.fillRoundedRectangle(r.getX()+r.getWidth()*i/16,r.getY()+12,6,22,2);}for(int i=0;i<pat.n;i++){auto n=pat.notes[i];if(n.ch!=2)continue;float yy=r.getBottom()-15-(n.pitch-24)*3.0f;g.setColour(cyan.withAlpha(.85f));g.fillRoundedRectangle(r.getX()+r.getWidth()*n.tick/eg::LOOP,juce::jlimit(r.getY()+45,r.getBottom()-12,yy),juce::jmax(3.0f,r.getWidth()*n.dur/eg::LOOP),9,2);}if(p.isPreviewLive()){g.setColour(white);g.drawVerticalLine((int)(r.getX()+r.getWidth()*p.phase.load()),r.getY(),r.getBottom());}}
 void drawStudioSequence(juce::Graphics& g,juce::Rectangle<float> r,const eg::Pattern& pat){
  screen.draw(g,r);
  auto a=r.reduced(14.f,10.f);
  auto header=a.removeFromTop(22.f);g.setFont(noirFont(11.5f,FontRole::Display,true));g.setColour(muted);g.drawText("MIDI PREVIEW",header.removeFromLeft(170.f),juce::Justification::centredLeft);
  const bool live=p.isPreviewLive();
  const auto stamp=p.visualClock.read();
  const double now=stamp.valid?eg::visualTick(stamp,juce::Time::getMillisecondCounterHiRes(),live):double(p.phase.load())*eg::LOOP;
  const float ph=juce::jlimit(0.f,.99999f,float(now/eg::LOOP));
  const bool queued=p.pending.load()&&live;
  g.setFont(noirFont(11.f,FontRole::Data));g.setColour(queued?gold:live?cyan:muted);
  g.drawText(queued?"LIVE / NEXT GROOVE QUEUED":live?"LIVE WITH REASON / 4 BARS":"4 BARS / 4-4",header,juce::Justification::centredRight);
  auto labelSpace=a.removeFromLeft(84.f);auto bars=a.removeFromTop(24.f);labelSpace.removeFromTop(24.f);
  const float cw=a.getWidth()/4.f;
  for(int b=0;b<4;++b){auto tile=bars.withX(bars.getX()+b*cw).withWidth(cw).reduced(4.f,1.f);const bool playingBar=live&&int(ph*4.f)==b;
   if(playingBar){g.setColour(gold.withAlpha(.10f));g.fillRoundedRectangle(tile,4.f);}
   g.setFont(noirFont(12.f,FontRole::Data,true));g.setColour(playingBar?gold:white.withAlpha(.85f));g.drawText(juce::String(b+1)+"   "+eg::chordName(pat.roots[b])+eg::qualityName(pat.qualities[b]),tile.reduced(6.f,0.f),juce::Justification::centredLeft,true);
  }
  auto chords=a.removeFromTop(a.getHeight()*.56f);auto bass=a.removeFromTop(a.getHeight()*.72f);auto kick=a;
  const std::array<juce::Rectangle<float>,3> lanes={chords,bass,kick};const std::array<juce::Colour,3> colours={gold,cyan,juce::Colour(0xff8293a4)};
  bool kickPresent=false;for(int i=0;i<pat.n;++i)kickPresent|=pat.notes[i].ch==3;
  const char* labels[]={"CHORDS","BASS",kickPresent?"KICK":"KICK GUIDE"};
  for(int i=0;i<3;++i){const auto lane=lanes[i];g.setColour(colours[i]);g.setFont(noirFont(i==2?10.f:11.f,FontRole::UI,true));g.drawText(labels[i],labelSpace.withY(lane.getY()).withHeight(lane.getHeight()),juce::Justification::centredLeft,true);
   g.setColour(white.withAlpha(i%2?.028f:.014f));g.fillRect(lane);g.setColour(white.withAlpha(.08f));g.drawHorizontalLine(int(lane.getBottom()),lane.getX(),lane.getRight());
   if(i<2)for(int p=1;p<4;++p){g.setColour(white.withAlpha(.035f));g.drawHorizontalLine(int(lane.getY()+lane.getHeight()*p/4.f),lane.getX(),lane.getRight());}
  }
  for(int i=0;i<=64;++i){float x=chords.getX()+chords.getWidth()*i/64.f;g.setColour(white.withAlpha(i%16==0?.22f:i%4==0?.085f:.028f));g.drawVerticalLine(int(x),chords.getY(),kick.getBottom());}
  int lo[3]={81,47,36},hi[3]={52,16,36};for(int i=0;i<pat.n;++i){auto n=pat.notes[i];if(n.ch<1||n.ch>3)continue;int c=n.ch-1;lo[c]=std::min(lo[c],n.pitch);hi[c]=std::max(hi[c],n.pitch);}
  for(int i=0;i<2;++i){if(hi[i]-lo[i]<8){lo[i]-=4;hi[i]+=4;}}
  const auto cfg=p.getConfig();
  g.saveState();g.reduceClipRegion(juce::Rectangle<float>(chords.getX(),chords.getY(),chords.getWidth(),kick.getBottom()-chords.getY()).getSmallestIntegerContainer());
  for(int i=0;i<pat.n;++i){const auto n=pat.notes[i];if(n.ch<1||n.ch>3)continue;const int c=n.ch-1;const auto lane=lanes[c].reduced(0.f,3.f);
   const float start=eg::noteTime(n.tick,eg::LOOP),end=eg::noteTime(n.tick+n.dur,eg::LOOP);
   const float nh=c==2?juce::jmin(6.f,lane.getHeight()):juce::jlimit(2.f,7.f,lane.getHeight()/float(std::max(8,hi[c]-lo[c]+1)));
   const float yy=c==2?lane.getCentreY()-nh*.5f:lane.getY()+eg::notePitch(n.pitch,lo[c],hi[c])*std::max(0.f,lane.getHeight()-nh);
   const auto light=eg::noteLight(n,now,p.bpm.load(),live,fx.motion,cfg.energy);
   auto note=juce::Rectangle<float>(lane.getX()+start*lane.getWidth(),yy,std::max(1.5f,(end-start)*lane.getWidth()-.9f),nh);
   const auto core=c==0?juce::Colour(0xfffce8b3):c==1?eg::ui::cyanCore:colours[c];
   eg::ui::lightTube(g,note,colours[c],core,light,n.vel,fx.motion);
  }
  if(!kickPresent){g.setColour(colours[2].withAlpha(.30f));for(int i=0;i<16;++i)g.fillRoundedRectangle(kick.getX()+kick.getWidth()*i/16.f+1.f,kick.getCentreY()-2.f,5.f,4.f,1.f);}
  if(live)eg::ui::radar(g,{chords.getX(),chords.getY(),chords.getWidth(),kick.getBottom()-chords.getY()},ph,fx.motion);g.restoreState();
 }

public:
 explicit DNAEditor(DNAProcessor& proc):AudioProcessorEditor(proc),p(proc){setLookAndFeel(&lf);lf.setColour(juce::TextButton::textColourOffId,white);lf.setColour(juce::TextButton::textColourOnId,white);lf.setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xc9131820));lf.setColour(juce::ComboBox::textColourId,white);lf.setColour(juce::ComboBox::outlineColourId,white.withAlpha(.16f));lf.setColour(juce::PopupMenu::backgroundColourId,navy);lf.setColour(juce::PopupMenu::textColourId,white);lf.setColour(juce::PopupMenu::highlightedBackgroundColourId,juce::Colour(0xff303541));lf.setColour(juce::Slider::textBoxTextColourId,white);lf.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);history.push_back({p.getConfig(),p.getPattern(),"Origin"});for(int i=0;i<6;i++){auto* b=nav.add(new juce::TextButton(pages[i]));addAndMakeVisible(b);b->setComponentID(i==5?"noir-settings":"noir-tab");if(i==5){b->setButtonText("");b->setTitle("Settings");b->setTooltip("Settings / MIDI routing and motion");}b->onClick=[this,i]{page=i;resized();};}addAndMakeVisible(motionButton);addChildComponent(midiDrag);midiDrag.onSave=[this]{exportFile();};midiDrag.onDrag=[this]{beginMidiDrag();};motionButton.setColour(juce::TextButton::buttonColourId,juce::Colour(0x99151a21));
 motionButton.setTooltip("Full candy motion / Calm static palette");motionButton.onClick=[this]{chameleon.setMotion(!chameleon.isMotion());motionButton.setButtonText(chameleon.isMotion()?"FX: FULL":"FX: CALM");lastFrame=juce::Time::getMillisecondCounterHiRes();startTimerHz(chameleon.isMotion()?60:15);timerCallback();};
 setResizable(true,true);setResizeLimits(1040,650,1920,1200);setSize(1180,720);startTimerHz(60);}
 ~DNAEditor()override{stopTimer();setLookAndFeel(nullptr);}
 void resized()override{
  auto r=getLocalBounds().reduced(18);auto top=r.removeFromTop(54);top.removeFromLeft(234);
  const int tw=std::min(138,(top.getWidth()-48)/5);
  for(int i=0;i<6;++i){const bool selected=i==page||(page==6&&i==0);nav[i]->setBounds(top.removeFromLeft(i==5?48:tw).reduced(3,9));nav[i]->setColour(juce::TextButton::buttonColourId,selected?gold:juce::Colour(0xff151a21));nav[i]->setColour(juce::TextButton::textColourOffId,selected?gold:muted);}
  chameleon.setPage(page==6?0:page);r.removeFromBottom(36);body=r;
  motionButton.setVisible(page==5);motionButton.setBounds(body.getRight()-190,body.getBottom()-72,172,42);rebuild();
 }

 void timerCallback()override{
  const double now=juce::Time::getMillisecondCounterHiRes();const float dt=float((now-lastFrame)/1000.0);lastFrame=now;
  fx=chameleon.advance(dt,p.isPreviewLive(),float(p.phase.load()));lf.setFrame(fx);
  if(fx.motion&&(++frameCounter%2u)){if(page==0&&p.isPreviewLive()){auto a=body.reduced(18);auto l=eg::noirLayout(a.getWidth(),a.getHeight()).sequence;repaint(juce::Rectangle<int>(a.getX()+l.x,a.getY()+l.y,l.w,l.h).expanded(2));}return;}
  const auto tint=gold.interpolatedWith(candyColour(fx.palette.a),.35f*fx.bloom);
  for(auto* s:sliders)if(s->findColour(juce::Slider::trackColourId)!=tint)s->setColour(juce::Slider::trackColourId,tint);
  for(auto* c:combos){const auto edge=white.interpolatedWith(tint,.18f*fx.bloom).withAlpha(.18f);if(c->findColour(juce::ComboBox::outlineColourId)!=edge)c->setColour(juce::ComboBox::outlineColourId,edge);}
  repaint();for(auto* b:nav)b->repaint();for(auto* b:buttons)b->repaint();motionButton.repaint();if(page==0)midiDrag.repaint();
 }
 void paint(juce::Graphics& g)override{
  auto r=getLocalBounds().toFloat();g.fillAll(bg);
  juce::ColourGradient base(navy,r.getTopLeft(),bg,r.getBottomRight(),false);g.setGradientFill(base);g.fillRect(r);grain.draw(g,r);
  // Low-energy candy reflections only, so controls remain the visual priority.
  const auto ca=candyColour(fx.palette.a),cb=candyColour(fx.palette.b),cc=candyColour(fx.palette.c);
  juce::ColourGradient a1(cb.withAlpha(.055f+.04f*fx.bloom),r.getWidth()*.18f,r.getHeight()*.15f,cb.withAlpha(0.f),r.getCentreX(),r.getCentreY(),true);g.setGradientFill(a1);g.fillRect(r);
  juce::ColourGradient a2(ca.withAlpha(.055f+.018f*fx.pulse),r.getRight()-40.f,r.getBottom(),ca.withAlpha(0.f),r.getCentreX(),r.getCentreY(),true);g.setGradientFill(a2);g.fillRect(r);
  juce::ColourGradient a3(cc.withAlpha(.018f+.035f*fx.bloom),r.getWidth()*(.65f-.07f*fx.drift),r.getHeight()*.25f,cc.withAlpha(0.f),r.getWidth()*.35f,r.getHeight()*.85f,true);g.setGradientFill(a3);g.fillRect(r);
  g.setColour(white.withAlpha(.10f));g.drawHorizontalLine(72,18.f,r.getRight()-18.f);
  g.setColour(gold);g.setFont(noirFont(21.f,FontRole::Display,true));g.drawText("ECHO GROOVE",juce::Rectangle<int>(33,23,190,28),juce::Justification::centredLeft,true);
  g.setColour(muted);g.setFont(noirFont(10.5f,FontRole::Data));g.drawText("DNA / NEON REACTIVE",juce::Rectangle<int>(34,48,200,16),juce::Justification::centredLeft,true);
  auto a=body.reduced(18).toFloat();auto pat=p.getPreviewPattern();int w=(int)a.getWidth(),side=juce::jlimit(185,260,w/4);
  if(page==0){
   const auto l=eg::noirLayout(w,int(a.getHeight()));auto place=[&](eg::NoirRect v){return juce::Rectangle<float>(a.getX()+v.x,a.getY()+v.y,float(v.w),float(v.h));};
   title(g,"CREATE A GROOVE",place(l.heading).toNearestInt().withWidth(w/2),22.f);
   g.setFont(noirFont(13.f,FontRole::Data));g.setColour(muted);
   g.drawText(juce::String(keys[pat.roots[0]])+" minor  /  "+juce::String(p.bpm.load(),1)+" BPM",place(l.heading),juce::Justification::centredRight);
   g.setFont(noirFont(12.f));g.setColour(muted);g.drawText("Generate, listen in Reason, then drag the MIDI",place(l.hint),juce::Justification::centred);
   drawStudioSequence(g,place(l.sequence),pat);
  }else{title(g,pages[page],body.reduced(18).withHeight(38),25.f);}
 if(page==1)drawGrid(g,{a.getX()+side+12,a.getY()+55,a.getWidth()-side*2-24,a.getHeight()-125},pat);if(page==2){auto area=juce::Rectangle<float>(a.getX()+side+55,a.getY()+65,a.getWidth()-side-70,155);float cw=(area.getWidth()-30)/4;for(int i=0;i<4;i++){auto tile=juce::Rectangle<float>(area.getX()+i*(cw+10),area.getY(),cw,145);box(g,tile,pink);title(g,"BAR "+juce::String(i+1),tile.toNearestInt().reduced(12).withHeight(25),14);title(g,juce::String(eg::chordName(pat.roots[i]))+eg::qualityName(pat.qualities[i]),tile.toNearestInt().reduced(12).translated(0,39).withHeight(46),25);}}if(page==5){g.setColour(p.bridge.isConnected()?cyan:pink);g.setFont(17.f);g.drawText(p.bridge.isConnected()?"MIDI PORT OPEN":"OUTPUT NOT CONNECTED",a.toNearestInt().withTrimmedTop(365).withHeight(28),juce::Justification::centredLeft);g.setColour(white);g.drawText("Sent: "+juce::String((juce::int64)p.bridge.count())+"   Dropped: "+juce::String((juce::int64)p.bridge.lost()),a.toNearestInt().withTrimmedTop(396).withHeight(25),juce::Justification::centredLeft);}
  juce::String status;
  if(page==5)status=juce::String(p.bridge.isConnected()?"MIDI CONNECTED":"MIDI OFFLINE")+"   /   "+(p.hostOK?"HOST SYNC":"WAITING FOR HOST")+"   /   "+(p.playing?"PLAYING":"STOPPED")+(p.pending?"   /   CHANGE QUEUED":"");
  else if(!p.previewEnabled())status="Preview off / Click GENERATE or PREVIEW to audition";
  else if(!p.bridge.isConnected())status="Waiting for MIDI port: "+p.bridge.port()+" / Settings";
  else if(!p.hostRecent())status="Waiting for Reason audio processing / Start transport";
  else if(!p.hostOK.load())status="Waiting for host tempo / PPQ (4/4 required)";
  else if(p.isPreviewLive()&&p.pending.load())status="Current groove playing / Next groove at the next bar";
  else if(p.isPreviewLive())status="Live with Reason / CH 1 Chords / CH 2 Bass";
  else status="Preview ready / Press Play in Reason";
  if(feedback.isNotEmpty())status+="   /   "+feedback;
  g.setColour(muted);g.setFont(noirFont(11.5f,FontRole::Data));g.drawText(status,getLocalBounds().reduced(25).removeFromBottom(26),juce::Justification::centredLeft,true);
 }
};
}
juce::AudioProcessorEditor* DNAProcessor::createEditor(){return new DNAEditor(*this);}
