#include "RackStyle.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "TridentDSP.h"
#ifdef TRIDENT_UNIFORM_FACTOR
#include "UniformRack.h"
#endif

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
#ifdef TRIDENT_UNIFORM_FACTOR
constexpr int uniformFactor=TRIDENT_UNIFORM_FACTOR;
#ifdef TRIDENT_UNIFORM_IIR
constexpr auto uniformFilter=uhg::processing::RateFilter::Allpass;
constexpr const char* uniformLabel="IIR";
#else
constexpr auto uniformFilter=uhg::processing::RateFilter::ShortFIR;
constexpr const char* uniformLabel="FIR";
#endif
#endif
const char* names[count]={"AMERICAN DIAMOND","VELOCIRAPTOR","EMERALD"};

const Colour colours[count]={Colour(0xffff8173),Colour(0xffe9b56d),Colour(0xff6dd6b1)};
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
 struct Lane {
#ifndef TRIDENT_UNIFORM_FACTOR
  AmpLane engine;
#endif
  Post post;MixRamp mix;IR ir;
 };
 std::array<Lane,count> lanes;
 AudioBuffer<float> dry,scratch;
#ifdef TRIDENT_UNIFORM_FACTOR
 #ifdef TRIDENT_SELECTABLE_OS
 std::array<UniformBank,5> banks;
 int activeBank=0,fadeRemaining=0;float lastOut[2]{},fadeFrom[2]{};
 std::atomic<float>* osFactorParam=nullptr;std::atomic<float>* osFilterParam=nullptr;
 int requestedBank()const{return uniformBankIndex(1<<juce::jlimit(0,2,int(osFactorParam->load())),osFilterParam->load()>.5f);}
 #else
 UniformBank fixedBank;
 #endif
 LaneWorkers laneWorkers;
 std::array<AudioBuffer<float>,count> laneScratch;
 std::atomic<float>* parallelOn=nullptr;
#endif
 int capacity=0;
 using Raw=std::atomic<float>*;
 struct Parameters {Raw gain,bass,mid,treble,master,presence,enabled,solo,polarity,bypassCab,input,level,pan,hp,lp,delay,boost,resonance,emeraldBoutique,emeraldFeedback,pedalOn,pedalOpen,pedalDrive,pedalTone,pedalLevel,pedalType,blackMode;};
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
   knob("Gain",.65f);knob("Bass",.5f);knob("Mid",.5f);knob("Treble",.5f);knob("Master",.35f);number(id(i,"Presence"),name("Presence"),0,1,.5f);if(i==2){knob("Resonance",.5f);p.add(std::make_unique<AudioParameterChoice>(ParameterID{id(i,"Boutique voice"),1},name("Mode"),StringArray{"Modern","Classic"},0));p.add(std::make_unique<AudioParameterChoice>(ParameterID{id(i,"Feedback"),1},name("Feedback"),StringArray{"Tight","Loose"},0));}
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
  for(int i=0;i<count;++i)p.add(std::make_unique<AudioParameterChoice>(ParameterID{id(i,"Black mode"),1},String(names[i])+" Black Drive mode",StringArray{"Stock 9V","Open 12V","Fat Blue 12V"},0));
#ifdef TRIDENT_UNIFORM_FACTOR
  p.add(std::make_unique<AudioParameterBool>(ParameterID{"Parallel amps",1},"Parallel amps",false));
 #ifdef TRIDENT_SELECTABLE_OS
  p.add(std::make_unique<AudioParameterChoice>(ParameterID{"Oversampling",1},"Oversampling",StringArray{"1x","2x","4x"},1));
  p.add(std::make_unique<AudioParameterChoice>(ParameterID{"OS filter",1},"OS filter",StringArray{"Short FIR","HIIR"},0));
 #endif
#endif
  return p;
 }
 Settings get(int i) const {
  const auto& p=params[i];Settings s;
  s.gain=*p.gain;s.bass=*p.bass;s.mid=*p.mid;s.treble=*p.treble;s.master=*p.master;s.presence=*p.presence;
  s.enabled=*p.enabled>.5f;s.solo=*p.solo>.5f;s.polarity=*p.polarity>.5f;s.bypassCab=*p.bypassCab>.5f;s.boost=p.boost&&p.boost->load()>.5f;s.resonance=p.resonance?p.resonance->load():.5;s.emeraldBoutique=p.emeraldBoutique&&p.emeraldBoutique->load()>.5f;s.emeraldLoose=p.emeraldFeedback&&p.emeraldFeedback->load()>.5f;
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
#ifdef TRIDENT_UNIFORM_FACTOR
 #ifdef TRIDENT_SELECTABLE_OS
  auto& bank=banks[activeBank];
 #else
  auto& bank=fixedBank;
 #endif
  auto& sharedInput=bank.input;auto& uniform=bank.amps;
  sharedInput.process(dry.getReadPointer(0),dry.getReadPointer(stereoIn?1:0),n,stereoIn);
  std::array<UniformAmp*,count> jobs{};
  std::array<const double*,count> source{};
  std::array<float*,count> dest{};
  for(int i=0;i<count;i++){
   auto& lane=lanes[i];const auto& s=settings[i];
   lane.ir.accept();lane.mix.set(s.enabled&&(!solo||s.solo)?pan(s.pan,s.level,stereoOut):std::array<float,2>{});
   if(!lane.mix.audible())continue;
   uniform[i].set(i,s);lane.post.set(s);jobs[i]=&uniform[i];source[i]=sharedInput.get(s.input,stereoIn);dest[i]=laneScratch[i].getWritePointer(0);
  }
  auto processLane=[&](int i){
   ScopedNoDenormals guard;
   auto& lane=lanes[i];auto* w=dest[i];
   jobs[i]->process(w,source[i],n);
   if(!settings[i].bypassCab)lane.ir.process(laneScratch[i],n);
   const float polarity=settings[i].polarity?-1.f:1.f;
   for(int j=0;j<n;j++)w[j]=lane.post.tick(w[j])*polarity;
  };
  laneWorkers.dispatch(jobs,parallelOn->load()>.5f,processLane);
  // Preserve summation order and keep writes to the output on the callback.
  for(int i=0;i<count;i++)if(jobs[i]){
   float unused=0;
   for(int j=0;j<n;j++)lanes[i].mix.mix(dest[i][j],left[j],right?right[j]:unused);
  }
#else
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
#endif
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
   params[i]={r("Gain"),r("Bass"),r("Mid"),r("Treble"),r("Master"),r("Presence"),r("On"),r("Solo"),r("Invert"),r("Cab bypass"),r("Input"),r("Level"),r("Pan"),r("HP"),r("LP"),r("Delay"),i==1?r("Boost"):nullptr,i==2?r("Resonance"):nullptr,i==2?r("Boutique voice"):nullptr,i==2?r("Feedback"):nullptr,r("Pedal on"),r("Pedal open"),r("Pedal drive"),r("Pedal tone"),r("Pedal level"),r("Pedal type"),r("Black mode")};
  }
#ifdef TRIDENT_UNIFORM_FACTOR
  parallelOn=state.getRawParameterValue("Parallel amps");
 #ifdef TRIDENT_SELECTABLE_OS
  osFactorParam=state.getRawParameterValue("Oversampling");osFilterParam=state.getRawParameterValue("OS filter");
 #endif
#endif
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
#ifdef TRIDENT_UNIFORM_FACTOR
  laneWorkers.stop();std::array<Settings,count> startSettings;for(int i=0;i<count;++i)startSettings[i]=get(i);
 #ifdef TRIDENT_SELECTABLE_OS
  for(int i=0;i<5;++i)banks[i].prepare(rate,capacity,startSettings,uniformBankFactor(i),uniformBankFilter(i));
  activeBank=requestedBank();fadeRemaining=0;lastOut[0]=lastOut[1]=0;
 #else
  fixedBank.prepare(rate,capacity,startSettings,uniformFactor,uniformFilter);
 #endif
  for(int i=0;i<count;++i){auto& lane=lanes[i];laneScratch[i].setSize(1,capacity);lane.post.prepare(rate);lane.mix.prepare(rate);lane.ir.prepare(rate,capacity);}
  laneWorkers.start();
#else
  for(int i=0;i<count;++i){auto& lane=lanes[i];lane.engine.prepare(rate,i,get(i),preFactor);lane.post.prepare(rate);lane.mix.prepare(rate);lane.ir.prepare(rate,capacity);}
#endif
  console.prepare(rate);outputGain.reset(rate,.02);outputGain.setCurrentAndTargetValue(Decibels::decibelsToGain(output->load()));
#ifdef TRIDENT_UNIFORM_FACTOR
 #ifdef TRIDENT_SELECTABLE_OS
  setLatencySamples(uhg::processing::rateLatency(banks[activeBank].factor,banks[activeBank].filter));
 #else
  setLatencySamples(uhg::processing::rateLatency(uniformFactor,uniformFilter));
 #endif
#else
  setLatencySamples(preFactor==2?64:0);
#endif
 }
 void releaseResources() override{
#ifdef TRIDENT_UNIFORM_FACTOR
  laneWorkers.stop();
#endif
 }
 void processBlock(AudioBuffer<float>& b,MidiBuffer&) override{
  ScopedNoDenormals no;if(capacity<=0||getTotalNumOutputChannels()==0){b.clear();return;}
 #ifdef TRIDENT_SELECTABLE_OS
  const int next=requestedBank();if(next!=activeBank){activeBank=next;fadeRemaining=64;fadeFrom[0]=lastOut[0];fadeFrom[1]=lastOut[1];setLatencySamples(uhg::processing::rateLatency(banks[next].factor,banks[next].filter));}
 #endif
  for(int offset=0;offset<b.getNumSamples();offset+=capacity)processChunk(b,offset,std::min(capacity,b.getNumSamples()-offset));
 #ifdef TRIDENT_SELECTABLE_OS
  // Smooth the immediate discontinuity; use between takes, not as live modulation.
  for(int j=0;j<b.getNumSamples();++j){float t=fadeRemaining?float(64-fadeRemaining)/64.f:1.f;
   for(int c=0;c<std::min(2,b.getNumChannels());++c){float y=b.getSample(c,j);if(fadeRemaining)y=fadeFrom[c]*(1-t)+y*t;b.setSample(c,j,y);lastOut[c]=y;}if(fadeRemaining)--fadeRemaining;}
 #endif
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
 const String getName() const override{
#ifdef TRIDENT_UNIFORM_FACTOR
 #ifdef TRIDENT_SELECTABLE_OS
  return "TRIDENT 0.1.21";
 #else
  return "TRIDENT 0.1.15 Uniform "+String(uniformFactor)+"x "+uniformLabel;
 #endif
#else
  return preFactor==2?"TRIDENT 0.1.14 2x":"TRIDENT 0.1.14";
#endif
 }
 bool acceptsMidi()const override{return false;}bool producesMidi()const override{return false;}bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 8.1;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return {};}void changeProgramName(int,const String&)override{}
 bool hasEditor()const override{return true;}
 struct Editor final:AudioProcessorEditor,private Timer {
  using SA=AP::SliderAttachment;using BA=AP::ButtonAttachment;using CA=AP::ComboBoxAttachment;
  Trident& owner;
  rack::Style style;
  static constexpr int width=1480,height=1120;
  struct Face final:Component {
   Editor& editor;
   explicit Face(Editor& e):editor(e){}
   void paint(Graphics& g)override{editor.drawRack(g);}
  } face{*this};
  struct Dial {Label label;Slider slider;std::unique_ptr<SA> attach;};
  struct Strip {
   std::array<Dial,6> amps;
   std::array<Dial,3> pedal;
   std::array<Dial,5> mix;
   Dial resonance;
   TextButton pedalOn{"OD"},on{"ON"},solo{"SOLO"},invert{"Ø"},cabBypass{"CAB BYPASS"},load{"LOAD IR"};
   ComboBox input,pedalType;
   rack::Bank blackMode,pedalOpen,boost,emeraldMode,emeraldFeedback;
   Label file;
   std::unique_ptr<CA> inputA,typeA;
   std::unique_ptr<BA> pedalOnA,onA,soloA,invertA,bypassA;
  };
  std::array<Strip,count> strips;Dial input,output;
  TextButton consoleEQ{"EQ"},consoleIron{"IRON"};
#ifdef TRIDENT_UNIFORM_FACTOR
  TextButton parallelSwitch{"MULTICORE"};
  std::unique_ptr<BA> parallelA;
 #ifdef TRIDENT_SELECTABLE_OS
  ComboBox osFactorSelect,osFilterSelect;std::unique_ptr<CA> osFA,osTA;
 #endif
#endif
  std::unique_ptr<BA> eqA,ironA;std::array<Dial,4> consoleDials;
  ComboBox lowSelect,midSelect,hpSelect;std::unique_ptr<CA> lowA,midA,hpA;
  std::unique_ptr<FileChooser> chooser;
  ~Editor()override{stopTimer();setLookAndFeel(nullptr);}
  Editor(Trident& p):AudioProcessorEditor(p),owner(p){
   setLookAndFeel(&style);addAndMakeVisible(face);face.setSize(width,height);
   auto toggle=[this](TextButton& b,Colour colour){
    b.setClickingTogglesState(true);b.setColour(TextButton::buttonOnColourId,colour);face.addAndMakeVisible(b);
   };
#ifdef TRIDENT_UNIFORM_FACTOR
   toggle(parallelSwitch,Colour(0xff6dd6b1));parallelA=std::make_unique<BA>(p.state,"Parallel amps",parallelSwitch);
 #ifdef TRIDENT_SELECTABLE_OS
   for(int i=0;i<3;++i)osFactorSelect.addItem(String(1<<i)+"x",i+1);
   osFilterSelect.addItem("Short FIR",1);osFilterSelect.addItem("HIIR",2);
   osFactorSelect.setName("Oversampling");osFilterSelect.setName("Oversampling filter");osFilterSelect.setTooltip("HIIR at 2x/4x; bypass at 1x");
   face.addAndMakeVisible(osFactorSelect);face.addAndMakeVisible(osFilterSelect);
   osFA=std::make_unique<CA>(p.state,"Oversampling",osFactorSelect);osTA=std::make_unique<CA>(p.state,"OS filter",osFilterSelect);
 #endif
#endif
   auto dial=[&](Dial& d,String key,String label,Colour colour,bool fader=false){
    d.slider.setName(p.state.getParameter(key)->getName(100));d.label.setFont(FontOptions(14.f,Font::bold));d.label.setText(label.toUpperCase(),dontSendNotification);d.label.setJustificationType(Justification::centred);d.label.setColour(Label::textColourId,Colour(0xffe3e2dc));
    d.slider.setSliderStyle(fader?Slider::LinearVertical:Slider::RotaryHorizontalVerticalDrag);d.slider.setTextBoxStyle(fader?Slider::TextBoxBelow:Slider::NoTextBox,false,76,20);
    if(!fader)d.slider.setPopupDisplayEnabled(true,true,this);
    else d.slider.setTextValueSuffix(" dB");
    d.slider.setColour(Slider::rotarySliderFillColourId,colour);d.slider.setColour(Slider::trackColourId,colour);d.slider.setColour(Slider::thumbColourId,rack::metal);
    d.slider.setColour(Slider::rotarySliderOutlineColourId,rack::paper);
    d.attach=std::make_unique<SA>(p.state,key,d.slider);face.addAndMakeVisible(d.label);face.addAndMakeVisible(d.slider);
   };
   dial(input,"input","Input dB",Colour(0xffa4afb3));dial(output,"output","Output dB",Colour(0xffa4afb3));
   const char* ampFields[]={"Gain","Bass","Mid","Treble","Master","Presence"};
   const char* mixFields[]={"HP","LP","Delay","Pan","Level"};
   const char* mixLabels[]={"HP Hz","LP Hz","Align ms","Pan","Level dB"};
   for(int i=0;i<count;++i){
    auto& s=strips[i];for(int k=0;k<6;++k)dial(s.amps[k],id(i,ampFields[k]),ampFields[k],colours[i]);
    dial(s.pedal[0],id(i,"Pedal drive"),"Drive",colours[i]);dial(s.pedal[1],id(i,"Pedal tone"),"Tone",colours[i]);dial(s.pedal[2],id(i,"Pedal level"),"Level",colours[i]);
    toggle(s.pedalOn,Colour(0xffff8468));
    s.pedalOn.setName(String(names[i])+" Drive enabled");
    s.pedalOnA=std::make_unique<BA>(p.state,id(i,"Pedal on"),s.pedalOn);
    s.pedalType.addItemList({"Yellow Drive","Black Drive"},1);
    s.typeA=std::make_unique<CA>(p.state,id(i,"Pedal type"),s.pedalType);
    s.blackMode.bind(p.state,id(i,"Black mode"),{"STOCK 9V","OPEN 12V","FAT BLUE 12V"},rack::paper);
    s.pedalOpen.bind(p.state,id(i,"Pedal open"),{"STOCK 9V","OPEN 16V"},rack::paper);
    face.addChildComponent(s.blackMode);face.addChildComponent(s.pedalOpen);
    face.addAndMakeVisible(s.pedalType);
    s.pedalOn.onStateChange=[this,i]{face.repaint(18+484*i,223,155,43);};
    s.pedalType.onChange=[this,i]{refreshPedal(i);};
    refreshPedal(i);
    for(int k=0;k<5;++k)dial(s.mix[k],id(i,mixFields[k]),mixLabels[k],colours[i],k==4);
    for(int k=0;k<4;++k){
     s.mix[k].slider.setPopupDisplayEnabled(false,false,nullptr);
     s.mix[k].slider.setTextBoxStyle(Slider::TextBoxBelow,false,74,20);
    }
    for(auto* b:{&s.on,&s.solo,&s.invert,&s.cabBypass})toggle(*b,colours[i]);
    s.on.onStateChange=[this]{face.repaint(0,0,width,88);};
    s.onA=std::make_unique<BA>(p.state,id(i,"On"),s.on);s.soloA=std::make_unique<BA>(p.state,id(i,"Solo"),s.solo);s.invertA=std::make_unique<BA>(p.state,id(i,"Invert"),s.invert);s.bypassA=std::make_unique<BA>(p.state,id(i,"Cab bypass"),s.cabBypass);
    if(i==2){
     dial(s.resonance,id(i,"Resonance"),"Resonance",colours[i]);
     s.emeraldMode.bind(p.state,id(i,"Boutique voice"),{"MODERN","CLASSIC"},colours[i]);face.addAndMakeVisible(s.emeraldMode);
     s.emeraldFeedback.bind(p.state,id(i,"Feedback"),{"TIGHT","LOOSE"},colours[i]);face.addAndMakeVisible(s.emeraldFeedback);
     s.emeraldFeedback.buttons[0].setTooltip("80 kΩ feedback resistor");s.emeraldFeedback.buttons[1].setTooltip("330 kΩ feedback resistor");
    }
    if(i==1){s.boost.bind(p.state,id(i,"Boost"),{"BOOST OFF","BOOST ON"},colours[i]);face.addAndMakeVisible(s.boost);}
    s.input.addItemList(StringArray{"Mono sum","Left input","Right input"},1);s.inputA=std::make_unique<CA>(p.state,id(i,"Input"),s.input);face.addAndMakeVisible(s.input);
    s.file.setColour(Label::textColourId,Colour(0xffaab8bb));s.file.setJustificationType(Justification::centredLeft);face.addAndMakeVisible(s.file);face.addAndMakeVisible(s.load);
    s.load.onClick=[this,i]{
     chooser=std::make_unique<FileChooser>("Choose cabinet impulse response",File{},"*.wav;*.aiff;*.aif;*.flac");
     Component::SafePointer<Editor> safe(this);
     chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[safe,i](const FileChooser& fc){if(safe){auto f=fc.getResult();if(f.existsAsFile()&&!safe->owner.loadIR(i,f))AlertWindow::showMessageBoxAsync(MessageBoxIconType::WarningIcon,"IR not loaded","Choose a readable audio impulse of at most 262144 samples.");}});
    };
   }
   toggle(consoleEQ,rack::brass);toggle(consoleIron,rack::brass);
   eqA=std::make_unique<BA>(p.state,"Console EQ",consoleEQ);ironA=std::make_unique<BA>(p.state,"Console iron",consoleIron);
   auto select=[&](ComboBox& b,std::unique_ptr<CA>& a,const char* key,StringArray options){b.addItemList(options,1);a=std::make_unique<CA>(p.state,key,b);face.addAndMakeVisible(b);};
   select(lowSelect,lowA,"Low freq",{"60 Hz","110 Hz","220 Hz"});select(midSelect,midA,"Mid freq",{"360 Hz","700 Hz","1.6 kHz","3.2 kHz","4.8 kHz"});select(hpSelect,hpA,"Console HP",{"HP off","50 Hz","80 Hz","120 Hz"});
   auto brass=Colour(0xffd3b388);
   dial(consoleDials[0],"Console low","Low dB",brass);dial(consoleDials[1],"Console mid","Mid dB",brass);dial(consoleDials[2],"Console high","12 kHz dB",brass);dial(consoleDials[3],"Iron drive","Drive dB",brass);
   for(int k=0;k<4;++k)consoleDials[k].slider.setColour(Slider::thumbColourId,Colour(k==3?0xffb34839:0xff56718a));
   setResizable(true,true);setResizeLimits(888,672,2220,1680);
   if(auto* bounds=getConstrainer())bounds->setFixedAspectRatio(double(width)/height);
   auto* display=Desktop::getInstance().getDisplays().getPrimaryDisplay();
   const int units=display?jlimit(6,10,jmin(display->userArea.getWidth()/148,(display->userArea.getHeight()-90)/112)):8;
   setSize(148*units,112*units);
   startTimerHz(4);timerCallback();
  }
  void refreshPedal(int i){
   auto& s=strips[i];bool black=s.pedalType.getSelectedId()==2;
   s.pedalOpen.setVisible(!black);s.blackMode.setVisible(black);
   s.pedal[1].label.setText(black?"FILTER":"TONE",dontSendNotification);
   s.pedal[1].slider.setName(String(names[i])+(black?" Filter":" Tone"));
   for(auto& d:s.pedal){
    auto ink=black?rack::paper:rack::ink;
    d.label.setColour(Label::textColourId,ink);
    d.slider.setColour(Slider::rotarySliderOutlineColourId,ink);
    d.slider.setColour(Slider::rotarySliderFillColourId,rack::paper);
   }
   face.repaint(18+484*i,158,476,165);
  }
  void timerCallback()override{
 #ifdef TRIDENT_SELECTABLE_OS
   const bool useFilter=osFactorSelect.getSelectedId()>1;
   osFilterSelect.setEnabled(useFilter);face.repaint(286,42,216,43);
 #endif
   for(int i=0;i<count;++i){
    auto& s=strips[i];
    if(s.blackMode.isVisible()!=(s.pedalType.getSelectedId()==2))refreshPedal(i);
    auto n=owner.irName(i);s.file.setText(n.isEmpty()?"No IR — amp only":n,dontSendNotification);
   }
  }
  void paint(Graphics& g)override{g.fillAll(rack::ink);}
  void drawRack(Graphics& g){
   using namespace rack;
   auto label=[&](String t,int x,int y,int w,int h,float size,Colour c,bool centre=false){
    g.setColour(c);g.setFont(FontOptions(size,Font::bold));
    g.drawFittedText(t,x,y,w,h,centre?Justification::centred:Justification::centredLeft,1);
   };
   g.fillAll(Colour(0xff0e1012));
   plate(g,{0,0,width,88},Colour(0xff2a2d31),Colour(0xff16181a),0);
   g.setColour(paper);
   for(int i=-1;i<=1;++i){
    float x=52+i*16;
    g.drawLine(x,24,x,44,4);g.drawLine(x,44,52,55,4);
    g.drawLine(x-4,29,x,22,2);g.drawLine(x+4,29,x,22,2);
   }
   g.drawLine(52,44,52,67,4);
   label("TRIDENT",92,11,183,64,39,paper);
   label("PARALLEL AMP MIXER",287,21,215,25,16,paper);
   #ifdef TRIDENT_UNIFORM_FACTOR
    #ifdef TRIDENT_SELECTABLE_OS
   
 #else
   label("LIGHT / "+String(uniformFactor)+"x "+uniformLabel,287,45,215,22,14,Colour(0xffafb4b6));
 #endif
#else
   label(preFactor==2?"LIGHT  /  2× PREAMP":"LIGHT  /  1× PREAMP",287,45,215,22,14,Colour(0xffafb4b6));
#endif
   for(int i=0;i<count;++i){
    auto& lane=strips[i];int x=18+484*i;auto c=colours[i];
    led(g,524+166*i,44,c,lane.on.getToggleState());
    label(i==0?"DIAMOND":names[i],540+i*166,30,149,28,15,c);
    auto panel=[&](int y,int h,Colour a,Colour b){
     plate(g,Rectangle<int>(x,y,476,h).toFloat(),a,b,6);
    };
    panel(101,49,Colour(0xff34373a),Colour(0xff222629));
    g.setColour(c);g.fillRoundedRectangle(float(x+1),103,5,45,2);
    label("0"+String(i+1),x+17,107,44,36,22,c);
    const bool black=lane.pedalType.getSelectedId()==2;
    panel(158,165,Colour(black?0xff3c3f42:0xfff0c555),Colour(black?0xff222325:0xffbd8a2f));
    label("DRIVE",x+17,166,135,24,14,black?paper:ink);
    led(g,x+135,245,Colour(0xffff705b),lane.pedalOn.getToggleState());
    label("PEDAL MOD",x+17,282,98,26,14,black?paper:ink);
    g.setColour(Colours::black.withAlpha(.35f));g.fillRect(x+14,269,448,1);
    panel(339,318,Colour(0xff2d3033),Colour(0xff1e2125));
    plate(g,Rectangle<int>(x,339,476,58).toFloat(),c.interpolatedWith(ink,.48f),c.interpolatedWith(ink,.77f));
    g.setColour(c);g.fillRect(x+4,339,468,2);
    screw(g,x+16,368);screw(g,x+460,368);
    label(names[i],x+30,344,416,46,27,paper,true);
    g.setColour(Colour(0xff131618));g.fillRoundedRectangle(float(x+9),597,458,50,4);
    if(i==0){label("AMP VOICE",x+23,600,165,44,14,paper);label("MODERN",x+310,600,140,44,18,c,true);}
    if(i==1)label("MODDED 80s",x+23,600,190,44,17,c);
    panel(670,246,Colour(0xff282e32),Colour(0xff181d20));
    label("CABINET  /  BLEND",x+17,678,225,30,16,c);
    g.setColour(ink);g.fillRoundedRectangle(float(x+16),717,345,30,4);
    g.setColour(Colour(0xff494e51));g.fillRect(x+333,763,1,136);
   }
   plate(g,{18,931,1444,170},Colour(0xff374757),Colour(0xff202c37),7);
   for(int x:{34,1446})for(int y:{947,1085})screw(g,x,y);
   label("CONSOLE BUS",55,957,195,44,22,paper,true);
   label("HIGH-PASS",866,941,160,26,15,paper,true);
   label("OUTPUT IRON",1100,960,173,44,19,paper,true);
   g.setColour(Colour(0xff52616b));g.fillRect(1068,954,1,123);
  }
  void resized()override{
   const float scale=jmin(getWidth()/float(width),getHeight()/float(height));
   face.setTransform(AffineTransform::scale(scale).translated((getWidth()-scale*width)*.5f,(getHeight()-scale*height)*.5f));
   auto place=[](Dial& d,int cx,int cy,int size,int labelWidth=118){
    d.slider.setBounds(cx-size/2,cy-size/2,size,size);
    d.label.setBounds(cx-labelWidth/2,cy+size/2,labelWidth,16);
   };
#ifdef TRIDENT_UNIFORM_FACTOR
   parallelSwitch.setBounds(969,57,145,25);
 #ifdef TRIDENT_SELECTABLE_OS
   osFactorSelect.setBounds(287,43,74,25);osFilterSelect.setBounds(366,43,136,25);
 #endif
#endif
   input.slider.setBounds(1129,7,74,74);input.label.setBounds(1205,32,88,24);
   output.slider.setBounds(1294,7,74,74);output.label.setBounds(1370,32,96,24);
   for(int i=0;i<count;++i){
    auto& s=strips[i];int x=18+484*i;
    s.input.setBounds(x+65,110,156,30);s.on.setBounds(x+284,111,76,28);s.solo.setBounds(x+366,111,94,28);
    s.pedalType.setBounds(x+16,193,158,30);s.pedalOn.setBounds(x+16,231,96,28);
    s.blackMode.setBounds(x+118,280,342,30);s.pedalOpen.setBounds(x+118,280,342,30);
    for(int k=0;k<3;++k)place(s.pedal[k],x+232+91*k,207,66,87);
    for(int k=0;k<6;++k)place(s.amps[k],x+88+150*(k%3),446+96*(k/3),78);
    if(i==1)s.boost.setBounds(x+230,606,226,32);
    if(i==2){
     s.resonance.slider.setBounds(x+16,598,48,48);s.resonance.label.setBounds(x+62,610,94,24);
     s.emeraldMode.setBounds(x+160,606,148,32);s.emeraldFeedback.setBounds(x+314,606,142,32);
    }
    s.cabBypass.setBounds(x+285,679,116,28);s.invert.setBounds(x+407,679,51,28);
    s.load.setBounds(x+369,718,90,28);s.file.setBounds(x+21,717,335,30);
    for(int k=0;k<4;++k){
     auto& d=s.mix[k];const int cx=x+53+k*80;
     d.label.setBounds(cx-40,765,80,23);
     d.slider.setBounds(cx-39,790,78,103);
    }
    s.mix[4].label.setBounds(x+345,755,120,20);s.mix[4].slider.setBounds(x+359,775,92,124);
   }
   consoleEQ.setBounds(91,1014,122,33);consoleIron.setBounds(1124,1014,122,33);
   lowSelect.setBounds(280,1055,130,30);midSelect.setBounds(485,1055,130,30);
   hpSelect.setBounds(883,993,126,30);
   for(int k=0;k<3;++k){
    consoleDials[k].label.setBounds(265+205*k,941,160,26);
    consoleDials[k].slider.setBounds(305+205*k,969,80,80);
   }
   place(consoleDials[3],1350,1005,92);
  }
 };
 AudioProcessorEditor* createEditor()override{return new Editor(*this);}
};
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Trident;}
