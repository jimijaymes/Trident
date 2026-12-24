#pragma once
#include "core/MixedRate.h"
#include "StudioStages.h"

namespace uhg::trident {
enum class Input { Mono, Left, Right };
inline double route(Input input,float l,float r,bool stereo) {
 if(!stereo)return l;
 return input==Input::Left?l:input==Input::Right?r:.5*(l+r);
}
inline std::array<float,2> pan(float p,float db,bool stereo) {
 const float gain=db<=-60.f?0.f:std::pow(10.f,db*.05f);
 if(!stereo)return {gain,0};
 p=std::clamp(p,-1.f,1.f);
 if(p==-1.f)return {gain,0};
 if(p==1.f)return {0,gain};
 const float angle=(p+1.f)*.7853981633974483f;
 return {gain*std::cos(angle),gain*std::sin(angle)};
}
struct Settings {
 double gain=.65,bass=.5,mid=.5,treble=.5,master=.35,presence=.5,resonance=.5;
 bool enabled=true,solo=false,polarity=false,bypassCab=false,boost=false,emeraldBoutique=false,emeraldLoose=false;
 PedalSettings pedal;
 Input input=Input::Mono;
 float level=-9.f,pan=0.f,hp=70.f,lp=10000.f,delayMs=0.f;
};
inline double boutiqueMidResistance(double mid){return std::max(100.,20000.*std::clamp(mid,0.,1.));}
inline Controls ampControls(int id,const Settings& s,bool iron=true) {
 Controls c;
 c.light=true;c.feedbackPredictor=true;c.reactiveLoad=ReactiveLoad::I;c.gain=s.gain;c.bass=s.bass;c.mid=s.mid;c.treble=s.treble;c.master=s.master;c.presence=s.presence;
 if(id==0){c.preamp=PreampModel::AmericanDiamond;c.rectoVoice=AmericanDiamondVoice::EarlyRed;}
 else if(id==1){c.preamp=PreampModel::BritishGold;c.joseArchitecture=BritishGoldArchitecture::Velociraptor;c.velociraptor={s.boost,false,VelociraptorVoicing::Modded80s,false,false};c.marshallModern=true;c.joseEra=JoseEra::Open;c.kongTight=false;}
 else {c.preamp=PreampModel::Emerald;c.emeraldVoice=s.emeraldBoutique?EmeraldVoice::Boutique:EmeraldVoice::HighGain;c.resonance=s.resonance;
  // Two switched physical feedback resistors; presence/resonance stay independent.
  c.diamondFeedbackR=s.emeraldLoose?200000.:80000.;c.diamondPresenceC=330e-9;c.diamondResonanceC=4.7e-9;}
 // Match UHG Power-edition iron families. Keep legacy supply and bias.
 if(iron){c.transformerTrial=true;c.ironProfileOverride=id==2?3:5;c.ironParasitics=true;c.ironLeakageH=id==2?.0065:.00797;}
 return c;
}
// One mono amp path per lane. No worker threads, duplicated stereo amp paths,
// or per-callback allocations. Fixed UHG Low (1x/1x) or Medium (2x/1x) build.
// The split 1x and 2x handoffs with no unused buffered-job/worker storage.
// Preserve the same UHG solvers, AA mode, FIR, and output DC filter.
struct AmpLane {
 LightEngine pre,power;SuperDrive pedal;
 processing::Resampler up,mid;
 int lane=0,factor=1; double dc=0,alpha=0;
 bool iron=true;
 struct AAScope {int previous=aaTrial;AAScope(){aaTrial=1;}~AAScope(){aaTrial=previous;}};
 void set(int id,const Settings& s){lane=id;pre.controls=power.controls=ampControls(id,s,iron);pedal.set(s.pedal);
  // The handoff engine never runs its power stage.
  pre.controls.transformerTrial=false;pre.controls.ironProfileOverride=0;
  pre.controls.ironParasitics=false;pre.controls.ironLeakageH=-1.;
 }
 void prepare(double rate,int id,const Settings& s,int preFactor=1,bool useIron=true){
  iron=useIron;factor=preFactor==2?2:1;pedal.prepare(rate*factor);set(id,s);
  up=processing::Resampler{};mid=processing::Resampler{};
  pre.prepare(rate*factor);power.prepare(rate);dc=0;alpha=1-std::exp(-2*processing::pi*8/rate);
  AAScope aa;for(int i=0;i<int(rate*.025);++i)tickScoped(0.);
 }
 double tickScoped(double x){
  realtimeOptTrial=15u;stageOptTrial=7u;
  double v=0;
  if(factor==1)v=pre.step(pedal.tick(x),false,true);
  else{
   double u[2]{};int j=0;
   up.up(x,[&](double a){u[j++]=pre.step(pedal.tick(a),false,true);});
   mid.down(u[0],u[1],[&](double a){v=a;});
  }
  const double y=power.step(v,true);dc+=alpha*(y-dc);
  return std::isfinite(y-dc)?y-dc:0.;
 }
 double tick(double x){AAScope aa;return tickScoped(x);}
 void process(float* out,const float* l,const float* r,int n,Input input,bool stereo){
  AAScope aa;
  if(!stereo||input==Input::Left){for(int j=0;j<n;++j)out[j]=float(tickScoped(l[j]));}
  else if(input==Input::Right){for(int j=0;j<n;++j)out[j]=float(tickScoped(r[j]));}
  else {for(int j=0;j<n;++j)out[j]=float(tickScoped(.5*(l[j]+r[j])));}
 }
};
// Post-cab two-pole cascaded one-pole filters and manual phase/time alignment.
// Native Boutique EQ now lives entirely in the amp circuit, not here.
struct Post {
 double rate=48000,hpa=0,lpa=0,h1=0,h2=0,l1=0,l2=0;
 float previousHP=-1,previousLP=-1;
 std::vector<float> delay;size_t pos=0;
 double delaySamples=0,targetDelay=0,delayRamp=0;bool first=true;
 void prepare(double sr){
  rate=sr;delay.assign(size_t(std::ceil(.020*sr))+2,0.f);pos=0;first=true;
  h1=h2=l1=l2=0;previousHP=previousLP=-1;
  delayRamp=1-std::exp(-1./(.020*sr));
 }
 void set(const Settings& s){
  if(s.hp!=previousHP){previousHP=s.hp;hpa=1-std::exp(-2*processing::pi*std::clamp(double(s.hp),20.,rate*.45)/rate);}
  if(s.lp!=previousLP){previousLP=s.lp;lpa=1-std::exp(-2*processing::pi*std::clamp(double(s.lp),1000.,rate*.45)/rate);}
  targetDelay=std::clamp(double(s.delayMs),0.,20.)*.001*rate;
  if(first){delaySamples=targetDelay;first=false;}
 }
 float tick(float input){
  double x=input;
  h1+=hpa*(x-h1);x-=h1;h2+=hpa*(x-h2);x-=h2;
  l1+=lpa*(x-l1);l2+=lpa*(l1-l2);x=l2;
  if(delay.empty())return float(x);
  delay[pos]=float(x);
  if(delaySamples!=targetDelay){delaySamples+=delayRamp*(targetDelay-delaySamples);if(std::abs(delaySamples-targetDelay)<1e-8)delaySamples=targetDelay;}
  const auto n=size_t(delaySamples);const double f=delaySamples-n;
  size_t a=pos>=n?pos-n:pos+delay.size()-n;
  const size_t b=a?a-1:delay.size()-1;
  const float y=delaySamples==0.?float(x):float(delay[a]*(1.-f)+delay[b]*f);
  if(++pos==delay.size())pos=0;
  return y;
 }
};
struct MixRamp {
 std::array<float,2> current{},target{},step{};int frames=0,ramp=1;bool first=true;
 void prepare(double rate){ramp=std::max(1,int(rate*.02));first=true;frames=0;}
 void set(std::array<float,2> next){
  if(first){current=target=next;first=false;frames=0;return;}
  if(next==target)return;
  target=next;frames=ramp;for(int c=0;c<2;++c)step[c]=(target[c]-current[c])/ramp;
 }
 bool audible() const{return frames>0||current[0]!=0.f||current[1]!=0.f;}
 void mix(float x,float& l,float& r){
  if(frames>0){if(--frames==0)current=target;else for(int c=0;c<2;++c)current[c]+=step[c];}
  l+=x*current[0];r+=x*current[1];
 }
};
}
