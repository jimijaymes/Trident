#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "TridentDSP.h"

namespace {
using namespace juce;
using AP=AudioProcessorValueTreeState;
using namespace uhg::trident;
constexpr int count=3;
#ifdef TRIDENT_PREAMP_2X
constexpr int preFactor=2;
#else
constexpr int preFactor=1;
#endif
const char* names[count]={"AMERICAN DIAMOND","VELOCIRAPTOR","EMERALD"};
const char* voices[count]={"Modern","Modded 80s","Modern 50W power"};
const Colour colours[count]={Colour(0xffbb6260),Colour(0xffdca766),Colour(0xff68b8a7)};
String id(int i,const char* key){return "lane"+String(i+1)+"_"+key;}
class Trident final:public AudioProcessor {
 using Conv=dsp::Convolution;
 struct IR {
  Conv convolution;
  SpinLock pendingLock;
  AudioBuffer<float> pending;
  double rate=48000;
  bool dirty=false,loaded=false;
  MemoryBlock bytes;
  String name;
  bool queue(const MemoryBlock& data,const String& label) {
   AudioBuffer<float> decoded;double sr=48000;
   if(data.getSize()){
    if(data.getSize()>32*1024*1024)return false;
    AudioFormatManager fm;fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> reader(fm.createReaderFor(std::make_unique<MemoryInputStream>(data,false)));
    if(!reader||reader->sampleRate<=0||reader->lengthInSamples<=0||reader->lengthInSamples>262144||reader->lengthInSamples>8.*reader->sampleRate)return false;
    sr=reader->sampleRate;decoded.setSize(1,int(reader->lengthInSamples));
    if(!reader->read(&decoded,0,decoded.getNumSamples(),0,true,false))return false;
   }
   // Loader and state thread own decoding and the serialized bytes.
   const SpinLock::ScopedLockType guard(pendingLock);
   pending=std::move(decoded);rate=sr;dirty=true;bytes=data;name=label;
   return true;
  }
  void accept(){
   const SpinLock::ScopedTryLockType guard(pendingLock);
   if(!guard.isLocked()||!dirty)return;
   dirty=false;loaded=pending.getNumSamples()>0;
   if(loaded)convolution.loadImpulseResponse(std::move(pending),rate,Conv::Stereo::no,Conv::Trim::no,Conv::Normalise::yes);
  }
  void prepare(double sr,int n){accept();convolution.prepare({sr,uint32(n),1});}
  void process(AudioBuffer<float>& scratch,int n){
   if(!loaded)return;
   auto block=dsp::AudioBlock<float>(scratch).getSubBlock(0,size_t(n));
   convolution.process(dsp::ProcessContextReplacing<float>(block));
  }
 };
 struct Lane {AmpLane engine;Post post;MixRamp mix;IR ir;};
 std::array<Lane,count> lanes;
 AudioBuffer<float> dry,scratch;
 int capacity=0;
 using Raw=std::atomic<float>*;
 struct Parameters {Raw gain,bass,mid,treble,master,presence,enabled,solo,polarity,bypassCab,input,level,pan,hp,lp,delay,boost,resonance,emeraldBoutique,pedalOn,pedalOpen,pedalDrive,pedalTone,pedalLevel,pedalType,blackMode;};
 std::array<Parameters,count> params;
 Raw output=nullptr,inputTrim=nullptr;
 SmoothedValue<float> outputGain;
 ConsoleBus console;
 Raw eqOn,ironOn,lowGain,midGain,highGain,ironDrive,lowFreq,midFreq,consoleHP;
 static AP::ParameterLayout layout(){
  AP::ParameterLayout p;
  auto number=[&](String key,String name,float a,float b,float value,float interval=.001f,float skew=1.f){
   p.add(std::make_unique<AudioParameterFloat>(ParameterID{key,1},name,NormalisableRange<float>(a,b,interval,skew),value));};
  number("input","Input",-24,24,0,.1f);number("output","Output",-24,24,0,.1f);
  for(int i=0;i<count;++i){
   auto name=[&](const char* field){return String(names[i])+" "+field;};
   auto knob=[&](const char* field,float value){number(id(i,field),name(field),0,1,value);};
   auto flag=[&](const char* field,bool value){p.add(std::make_unique<AudioParameterBool>(ParameterID{id(i,field),1},name(field),value));};
   knob("Gain",.65f);knob("Bass",.5f);knob("Mid",.5f);knob("Treble",.5f);knob("Master",.35f);number(id(i,"Presence"),name("Presence"),0,1,.5f);if(i==2){knob("Resonance",.5f);p.add(std::make_unique<AudioParameterChoice>(ParameterID{id(i,"Boutique voice"),1},name("Mode"),StringArray{"Modern","Classic"},0));}
   if(i==1)flag("Boost",false);
   flag("On",true);flag("Solo",false);flag("Invert",false);flag("Cab bypass",false);
   p.add(std::make_unique<AudioParameterChoice>(ParameterID{id(i,"Input"),1},name("Input"),StringArray{"Mono","Left","Right"},0));
   number(id(i,"Level"),name("Level"),-60,12,-9,.1f);
   number(id(i,"Pan"),name("Pan"),-1,1,i==0?-.6f:i==1?.6f:0.f);
   number(id(i,"HP"),name("HP"),20,1000,70,1,.4f);
   number(id(i,"LP"),name("LP"),1000,20000,10000,1,.4f);
   number(id(i,"Delay"),name("Delay"),0,20,0,.01f);
  }
  for(int i=0;i<count;++i){
   auto name=[&](const char* field){return String(names[i])+" "+field;};
   for(auto k:{"Pedal on","Pedal open"})p.add(std::make_unique<AudioParameterBool>(ParameterID{id(i,k),1},name(k),false));
   number(id(i,"Pedal drive"),name("Pedal drive"),0,1,.15f);
   number(id(i,"Pedal tone"),name("Pedal tone"),0,1,.5f);
   number(id(i,"Pedal level"),name("Pedal level"),0,1,.75f,.001f);
  }
  for(auto k:{"Console EQ","Console iron"})p.add(std::make_unique<AudioParameterBool>(ParameterID{k,1},k,false));
  for(auto k:{"Console low","Console mid","Console high"})number(k,k,-12,12,0,.1f);
  number("Iron drive","Iron drive",-12,24,0,.1f);
  p.add(std::make_unique<AudioParameterChoice>(ParameterID{"Low freq",1},"Low freq",StringArray{"60 Hz","110 Hz","220 Hz"},1));
  p.add(std::make_unique<AudioParameterChoice>(ParameterID{"Mid freq",1},"Mid freq",StringArray{"360 Hz","700 Hz","1.6 kHz","3.2 kHz","4.8 kHz"},2));
  p.add(std::make_unique<AudioParameterChoice>(ParameterID{"Console HP",1},"Console HP",StringArray{"HP off","50 Hz","80 Hz","120 Hz"},0));
  for(int i=0;i<count;++i)p.add(std::make_unique<AudioParameterChoice>(ParameterID{id(i,"Pedal type"),1},String(names[i])+" Pedal type",StringArray{"Yellow Drive","Black Drive"},0));
  for(int i=0;i<count;++i)p.add(std::make_unique<AudioParameterChoice>(ParameterID{id(i,"Black mode"),1},String(names[i])+" Black Drive mode",StringArray{"Stock 9V","2Si/LED 16V","Fat LED 12V"},0));
  return p;
 }
 Settings get(int i) const {
  const auto& p=params[i];Settings s;
  s.gain=*p.gain;s.bass=*p.bass;s.mid=*p.mid;s.treble=*p.treble;s.master=*p.master;s.presence=*p.presence;
  s.enabled=*p.enabled>.5f;s.solo=*p.solo>.5f;s.polarity=*p.polarity>.5f;s.bypassCab=*p.bypassCab>.5f;s.boost=p.boost&&p.boost->load()>.5f;s.resonance=p.resonance?p.resonance->load():.5;s.emeraldBoutique=p.emeraldBoutique&&p.emeraldBoutique->load()>.5f;
  s.input=static_cast<Input>(int(p.input->load()));s.level=*p.level;s.pan=*p.pan;s.hp=*p.hp;s.lp=*p.lp;s.delayMs=*p.delay;
  s.pedal={*p.pedalOn>.5f,*p.pedalOpen>.5f,*p.pedalDrive,*p.pedalTone,*p.pedalLevel,*p.pedalType>.5f,static_cast<BlackMode>(int(p.blackMode->load()))};
  return s;
 }
 void processChunk(AudioBuffer<float>& b,int offset,int n){
  const bool stereoIn=getTotalNumInputChannels()==2,stereoOut=getTotalNumOutputChannels()==2;
  const float trim=Decibels::decibelsToGain(inputTrim->load());
  for(int c=0;c<(stereoIn?2:1);++c){dry.copyFrom(c,0,b,c,offset,n);dry.applyGain(c,0,n,trim);}
  for(int c=0;c<b.getNumChannels();++c)b.clear(c,offset,n);
  std::array<Settings,count> settings;bool solo=false;
  for(int i=0;i<count;++i){settings[i]=get(i);solo|=settings[i].enabled&&settings[i].solo;}
  auto* left=b.getWritePointer(0,offset);
  auto* right=stereoOut?b.getWritePointer(1,offset):nullptr;
  for(int i=0;i<count;++i){
   auto& lane=lanes[i];const auto& s=settings[i];
   lane.ir.accept();
   lane.mix.set(s.enabled&&(!solo||s.solo)?pan(s.pan,s.level,stereoOut):std::array<float,2>{});
   if(!lane.mix.audible())continue; // disabled/zero-level/unsoloed paths cost no amp or convolution
   lane.engine.set(i,s);lane.post.set(s);
   auto* w=scratch.getWritePointer(0);
   const auto* x=dry.getReadPointer(0);const auto* r=stereoIn?dry.getReadPointer(1):x;
   lane.engine.process(w,x,r,n,s.input,stereoIn);
   if(!s.bypassCab)lane.ir.process(scratch,n);
   for(int j=0;j<n;++j){float v=lane.post.tick(w[j])*(s.polarity?-1.f:1.f);float unused=0;lane.mix.mix(v,left[j],right?right[j]:unused);}
  }
  console.set({*eqOn>.5f,*ironOn>.5f,*lowGain,*midGain,*highGain,*ironDrive,int(lowFreq->load()),int(midFreq->load()),int(consoleHP->load())});
  if(console.active.eq||console.active.iron)for(int j=0;j<n;++j){left[j]=float(console.tick(left[j],0));if(right)right[j]=float(console.tick(right[j],1));}
  outputGain.setTargetValue(Decibels::decibelsToGain(output->load()));
  for(int j=0;j<n;++j){float g=outputGain.getNextValue();left[j]*=g;if(right)right[j]*=g;}
 }
public:
 AP state{*this,nullptr,"TRIDENT",layout()};
 Trident():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){
  for(int i=0;i<count;++i){
   auto r=[&](const char* k){return state.getRawParameterValue(id(i,k));};
   params[i]={r("Gain"),r("Bass"),r("Mid"),r("Treble"),r("Master"),r("Presence"),r("On"),r("Solo"),r("Invert"),r("Cab bypass"),r("Input"),r("Level"),r("Pan"),r("HP"),r("LP"),r("Delay"),i==1?r("Boost"):nullptr,i==2?r("Resonance"):nullptr,i==2?r("Boutique voice"):nullptr,r("Pedal on"),r("Pedal open"),r("Pedal drive"),r("Pedal tone"),r("Pedal level"),r("Pedal type"),r("Black mode")};
  }
  output=state.getRawParameterValue("output");inputTrim=state.getRawParameterValue("input");
  auto r=[&](const char* k){return state.getRawParameterValue(k);};
  eqOn=r("Console EQ");ironOn=r("Console iron");lowGain=r("Console low");midGain=r("Console mid");highGain=r("Console high");ironDrive=r("Iron drive");lowFreq=r("Low freq");midFreq=r("Mid freq");consoleHP=r("Console HP");
 }
 bool isBusesLayoutSupported(const BusesLayout& l) const override{
  auto valid=[](AudioChannelSet s){return s==AudioChannelSet::mono()||s==AudioChannelSet::stereo();};
  return valid(l.getMainInputChannelSet())&&valid(l.getMainOutputChannelSet());
 }
 void prepareToPlay(double rate,int n) override{
  capacity=std::max(1,n);dry.setSize(2,capacity);scratch.setSize(1,capacity);
  for(int i=0;i<count;++i){auto& lane=lanes[i];lane.engine.prepare(rate,i,get(i),preFactor);lane.post.prepare(rate);lane.mix.prepare(rate);lane.ir.prepare(rate,capacity);}
  console.prepare(rate);outputGain.reset(rate,.02);outputGain.setCurrentAndTargetValue(Decibels::decibelsToGain(output->load()));setLatencySamples(preFactor==2?64:0);
 }
 void releaseResources() override{}
 void processBlock(AudioBuffer<float>& b,MidiBuffer&) override{
  ScopedNoDenormals no;if(capacity<=0||getTotalNumOutputChannels()==0){b.clear();return;}
  for(int offset=0;offset<b.getNumSamples();offset+=capacity)processChunk(b,offset,std::min(capacity,b.getNumSamples()-offset));
 }
 bool loadIR(int i,const File& f){MemoryBlock data;return f.getSize()<=32*1024*1024&&f.loadFileAsData(data)&&lanes[i].ir.queue(data,f.getFileName());}
 String irName(int i){auto& ir=lanes[i].ir;const SpinLock::ScopedLockType guard(ir.pendingLock);return ir.name;}
 void getStateInformation(MemoryBlock& b) override{
  auto tree=state.copyState();
  for(int i=0;i<count;++i){auto& ir=lanes[i].ir;const SpinLock::ScopedLockType guard(ir.pendingLock);tree.setProperty(id(i,"IR"),ir.bytes.toBase64Encoding(),nullptr);tree.setProperty(id(i,"IRName"),ir.name,nullptr);}
  if(auto xml=tree.createXml())copyXmlToBinary(*xml,b);
 }
 void setStateInformation(const void* data,int n) override{
  auto xml=getXmlFromBinary(data,n);if(!xml)return;auto tree=ValueTree::fromXml(*xml);if(!tree.hasType(state.state.getType()))return;
  for(int i=0;i<count;++i){MemoryBlock bytes;bytes.fromBase64Encoding(tree.getProperty(id(i,"IR")).toString());if(!lanes[i].ir.queue(bytes,tree.getProperty(id(i,"IRName")).toString()))lanes[i].ir.queue({},{});tree.removeProperty(id(i,"IR"),nullptr);tree.removeProperty(id(i,"IRName"),nullptr);}
  state.replaceState(tree);
 }
 const String getName() const override{return preFactor==2?"TRIDENT 0.1.12 2x":"TRIDENT 0.1.12";}
 bool acceptsMidi()const override{return false;}bool producesMidi()const override{return false;}bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 8.1;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}void changeProgramName(int,const String&)override{}
 bool hasEditor()const override{return true;}
 struct Editor final:AudioProcessorEditor,private Timer {
  using SA=AP::SliderAttachment;using BA=AP::ButtonAttachment;using CA=AP::ComboBoxAttachment;
  Trident& owner;
  struct Dial {Label label;Slider slider;std::unique_ptr<SA> attach;};
  struct Strip {std::array<Dial,6> amps;std::array<Dial,3> pedal;ToggleButton pedalOn{"OD"},pedalOpen{"Open 16V"};std::unique_ptr<BA> pedalOnA,pedalOpenA;Dial resonance;std::array<Dial,5> mix;ToggleButton on{"On"},solo{"Solo"},invert{"Ø"},cabBypass{"Cab bypass"},boost{"Boost"};ComboBox input,emeraldMode,pedalType,blackMode;std::unique_ptr<CA> typeA,blackA;TextButton load{"Load IR"};Label file;std::unique_ptr<BA> onA,soloA,invertA,bypassA,boostA;std::unique_ptr<CA> inputA,emeraldVoiceA;};
  std::array<Strip,count> strips;Dial input,output;
  ToggleButton consoleEQ{"EQ"},consoleIron{"Iron"};std::unique_ptr<BA> eqA,ironA;std::array<Dial,4> consoleDials;
  ComboBox lowSelect,midSelect,hpSelect;std::unique_ptr<CA> lowA,midA,hpA;std::unique_ptr<FileChooser> chooser;
  Editor(Trident& p):AudioProcessorEditor(p),owner(p){
   setSize(1050,958);
   setColour(Slider::textBoxTextColourId,Colour(0xffe3e2dc));
   setColour(Slider::textBoxBackgroundColourId,Colour(0xff161c20));
   setColour(Slider::textBoxOutlineColourId,Colour(0xff49525b));
   auto dial=[&](Dial& d,String key,String label,Colour colour,bool fader=false){
    d.label.setText(label,dontSendNotification);d.label.setJustificationType(Justification::centred);d.label.setColour(Label::textColourId,Colour(0xffe3e2dc));
    d.slider.setSliderStyle(fader?Slider::LinearVertical:Slider::RotaryHorizontalVerticalDrag);d.slider.setTextBoxStyle(Slider::TextBoxBelow,false,64,20);
    d.slider.setColour(Slider::rotarySliderFillColourId,colour);d.slider.setColour(Slider::trackColourId,colour);d.slider.setColour(Slider::thumbColourId,colour);
    d.attach=std::make_unique<SA>(p.state,key,d.slider);addAndMakeVisible(d.label);addAndMakeVisible(d.slider);
   };
   dial(input,"input","Input dB",Colour(0xffa4afb3));dial(output,"output","Output dB",Colour(0xffa4afb3));
   const char* ampFields[]={"Gain","Bass","Mid","Treble","Master","Presence"};
   const char* mixFields[]={"HP","LP","Delay","Pan","Level"};
   const char* mixLabels[]={"HP Hz","LP Hz","Align ms","Pan","Level dB"};
   for(int i=0;i<count;++i){
    auto& s=strips[i];for(int k=0;k<6;++k)dial(s.amps[k],id(i,ampFields[k]),ampFields[k],colours[i]);
    dial(s.pedal[0],id(i,"Pedal drive"),"Drive",colours[i]);dial(s.pedal[1],id(i,"Pedal tone"),"Tone",colours[i]);dial(s.pedal[2],id(i,"Pedal level"),"Level",colours[i]);
    s.pedalOnA=std::make_unique<BA>(p.state,id(i,"Pedal on"),s.pedalOn);s.pedalOpenA=std::make_unique<BA>(p.state,id(i,"Pedal open"),s.pedalOpen);
    s.pedalType.addItemList({"Yellow Drive","Black Drive"},1);
    s.typeA=std::make_unique<CA>(p.state,id(i,"Pedal type"),s.pedalType);
    s.blackMode.addItemList({"Stock 9V","2Si/LED 16V","Fat LED 12V"},1);
    s.blackA=std::make_unique<CA>(p.state,id(i,"Black mode"),s.blackMode);
    addChildComponent(s.blackMode);
    addAndMakeVisible(s.pedalType);
    addAndMakeVisible(s.pedalOn);addAndMakeVisible(s.pedalOpen);
    for(int k=0;k<5;++k)dial(s.mix[k],id(i,mixFields[k]),mixLabels[k],colours[i],k==4);
    s.onA=std::make_unique<BA>(p.state,id(i,"On"),s.on);s.soloA=std::make_unique<BA>(p.state,id(i,"Solo"),s.solo);s.invertA=std::make_unique<BA>(p.state,id(i,"Invert"),s.invert);s.bypassA=std::make_unique<BA>(p.state,id(i,"Cab bypass"),s.cabBypass);
    for(auto* item:{&s.on,&s.solo,&s.invert,&s.cabBypass})addAndMakeVisible(*item);
    if(i==2){dial(s.resonance,id(i,"Resonance"),"Resonance",colours[i]);s.emeraldMode.addItemList(StringArray{"Modern","Classic"},1);s.emeraldVoiceA=std::make_unique<CA>(p.state,id(i,"Boutique voice"),s.emeraldMode);addAndMakeVisible(s.emeraldMode);}
    if(i==1){s.boostA=std::make_unique<BA>(p.state,id(i,"Boost"),s.boost);addAndMakeVisible(s.boost);}
    s.input.addItemList(StringArray{"Mono sum","Left input","Right input"},1);s.inputA=std::make_unique<CA>(p.state,id(i,"Input"),s.input);addAndMakeVisible(s.input);
    s.file.setColour(Label::textColourId,Colour(0xffaab8bb));s.file.setJustificationType(Justification::centredLeft);addAndMakeVisible(s.file);addAndMakeVisible(s.load);
    s.load.onClick=[this,i]{
     chooser=std::make_unique<FileChooser>("Choose cabinet impulse response",File{},"*.wav;*.aiff;*.aif;*.flac");
     Component::SafePointer<Editor> safe(this);
     chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[safe,i](const FileChooser& fc){if(safe){auto f=fc.getResult();if(f.existsAsFile()&&!safe->owner.loadIR(i,f))AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"IR not loaded","Choose a readable audio impulse of at most 262144 samples.");}});
    };
   }
   eqA=std::make_unique<BA>(p.state,"Console EQ",consoleEQ);ironA=std::make_unique<BA>(p.state,"Console iron",consoleIron);addAndMakeVisible(consoleEQ);addAndMakeVisible(consoleIron);
   auto select=[&](ComboBox& b,std::unique_ptr<CA>& a,const char* key,StringArray options){b.addItemList(options,1);a=std::make_unique<CA>(p.state,key,b);addAndMakeVisible(b);};
   select(lowSelect,lowA,"Low freq",{"60 Hz","110 Hz","220 Hz"});select(midSelect,midA,"Mid freq",{"360 Hz","700 Hz","1.6 kHz","3.2 kHz","4.8 kHz"});select(hpSelect,hpA,"Console HP",{"HP off","50 Hz","80 Hz","120 Hz"});
   auto brass=Colour(0xffd3b388);
   dial(consoleDials[0],"Console low","Low dB",brass);dial(consoleDials[1],"Console mid","Mid dB",brass);dial(consoleDials[2],"Console high","12 kHz dB",brass);dial(consoleDials[3],"Iron drive","Drive dB",brass);
   startTimerHz(4);timerCallback();
  }
  void timerCallback()override{for(int i=0;i<count;++i){auto& lane=strips[i];const bool black=lane.pedalType.getSelectedId()==2;
    lane.pedalOpen.setVisible(!black);lane.blackMode.setVisible(black);lane.pedal[1].label.setText(black?"Filter":"Tone",dontSendNotification);auto n=owner.irName(i);strips[i].file.setText(n.isEmpty()?"No IR — amp only":n,dontSendNotification);}}
  void paint(Graphics& g)override{
   g.fillAll(Colour(0xff11161a));g.setColour(Colour(0xffe5dfd2));g.setFont(FontOptions(30.f,Font::bold));g.drawText("TRIDENT",24,10,230,44,Justification::centredLeft);
   g.setFont(FontOptions(13.f));g.setColour(Colour(0xffa7b2b5));g.drawText(preFactor==2?"PARALLEL AMP MIXER / LIGHT / 2X PRE":"PARALLEL AMP MIXER / LIGHT / 1X",25,52,330,20,Justification::centredLeft);
   for(int i=0;i<count;++i){
    int x=18+i*340;auto r=Rectangle<float>(float(x),90,334,740);
    g.setColour(Colour(0xff20282d));g.fillRoundedRectangle(r,8);g.setColour(colours[i].withAlpha(.5f));g.drawRoundedRectangle(r,8,1);
    g.setColour(colours[i]);g.fillRoundedRectangle(Rectangle<float>(float(x+10),100,314,5),2);
    g.setFont(FontOptions(17.f,Font::bold));g.drawText(names[i],x+10,112,314,25,Justification::centred);
    g.setFont(FontOptions(13.f));g.setColour(Colour(0xffaab5b8));g.drawText(voices[i],x+10,138,314,20,Justification::centred);
    g.setColour(Colour(0xff28352c));g.fillRoundedRectangle(Rectangle<float>(float(x+10),190,314,94),6);
    g.setColour(Colour(0xffa7cc9d));g.setFont(FontOptions(12.f,Font::bold));
    g.setColour(Colour(0xff141b20));g.fillRoundedRectangle(Rectangle<float>(float(x+10),529,314,290),6);
    g.setColour(colours[i]);g.setFont(FontOptions(12.f,Font::bold));g.drawText("CABINET / BLEND",x+22,537,200,19,Justification::centredLeft);
   }
   g.setColour(Colour(0xff302a25));g.fillRoundedRectangle(18,838,1014,112,8);
   g.setColour(Colour(0xffd3b388));g.setFont(FontOptions(15.f,Font::bold));g.drawText("CONSOLE BUS",30,847,145,25,Justification::centredLeft);
   g.setFont(FontOptions(12.f));g.drawText("High-pass",556,874,100,18,Justification::centred);
   g.drawText("Output iron",704,847,150,22,Justification::centred);
  }
  void resized()override{
   auto place=[](Dial& d,Rectangle<int> r){d.label.setBounds(r.removeFromTop(20));d.slider.setBounds(r);};
   place(input,{835,3,88,80});place(output,{936,3,88,80});
   for(int i=0;i<count;++i){
    auto& s=strips[i];int x=18+i*340;
    s.on.setBounds(x+15,162,62,24);s.solo.setBounds(x+81,162,64,24);s.input.setBounds(x+152,160,165,28);
    if(i==1){s.input.setBounds(x+212,160,105,28);s.boost.setBounds(x+143,162,68,24);}
    s.pedalType.setBounds(x+12,191,126,23);s.pedalOn.setBounds(x+139,191,54,22);s.pedalOpen.setBounds(x+202,191,115,22);s.blackMode.setBounds(x+194,191,128,23);
    for(int k=0;k<3;++k)place(s.pedal[k],{x+14+k*102,213,100,68});
    for(int k=0;k<6;++k)place(s.amps[k],{x+14+(k%3)*102,290+(k/3)*77,100,76});if(i==2){place(s.resonance,{x+14,444,100,76});s.emeraldMode.setBounds(x+133,469,136,27);}
    s.load.setBounds(x+22,561,78,28);s.file.setBounds(x+108,561,200,28);
    s.cabBypass.setBounds(x+22,593,112,24);s.invert.setBounds(x+142,593,55,24);
    for(int k=0;k<4;++k)place(s.mix[k],{x+21+(k%2)*99,627+(k/2)*89,96,86});
    place(s.mix[4],{x+229,627,81,176});
   }
   consoleEQ.setBounds(32,875,105,24);consoleIron.setBounds(704,875,80,24);
   lowSelect.setBounds(180,846,105,26);midSelect.setBounds(303,846,105,26);hpSelect.setBounds(556,895,100,26);
   place(consoleDials[0],{180,874,105,72});place(consoleDials[1],{303,874,105,72});place(consoleDials[2],{426,874,105,72});place(consoleDials[3],{860,849,120,94});
  }
 };
 AudioProcessorEditor* createEditor()override{return new Editor(*this);}
};
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Trident;}
