#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "OverdriveFeedback.h"
#include "BlackDrive.h"
#include "ActiveTone.h"
namespace uhg::trident {
constexpr double studioPi=3.14159265358979323846;
inline double studioDb(double db){return std::pow(10.,db/20.);}
struct PedalSettings {bool enabled=false,open=false;double drive=.15,tone=.5,level=.75;bool black=false;BlackMode blackMode=BlackMode::Stock;};
// Port of guitaroverdrive SD-1 feedback/compensated op-amp model.
// Open combines the source plugin's larger feedback capacitor and asymmetric
// two-silicon/LED clipping option; a circuit-inspired modification, not a named clone.
struct SuperDrive {
 double low=0.,bandwidth=0.,slew=0.,toneState=0.,hp=0.,lp=0.,op=0.,feedbackGain=1.,feedbackStrength=5.2,level=.75,outputDc=0.,outputPole=0.,rate=48000.,mix=0.;
 bool enabled=false,open=false,first=true;
 PedalSettings previous{};BlackDrive blackDrive,oldBlack; double modeFade=0.; jj::pedals::ActiveTone activeTone; double blackMix=0.;
 // Same supply scaling as Guitar Overdrive: half the extra supply voltage
 // on each rail; silicon/LED forward voltages and drive network stay fixed.
 double positiveRail=4.1,negativeRail=3.9;
 // Existing tone recovery output -> C7 -> R10 -> VR2 -> unity buffer.
 // R10 is reduced from 4k7 to 470R and C7 increased from 1uF to
 // 2.2uF, retaining bass response with the lower total resistance.
 // Linear 10k pot into high-impedance buffer; no new gain stage.
 double outputSeriesR=470.,outputPotR=10000.,outputCapF=2.2e-6,outputDivider=10000./10470.;
 void prepare(double sr){*this=SuperDrive{};rate=sr;}
 static double current(double v,bool open){
  const bool pos=v>=0.;const double mag=std::abs(v);
  const double vf=open?(pos?.65:1.65):.65,thermal=open&&!pos?.090:.055,series=open&&!pos?.13:.065;
  const double n=open?(pos?2.:1.):(pos?1.:2.);
  const double vt=thermal*n,ex=std::max(0.,mag-.62*vf*n);
  const double nl=vt*std::expm1(std::min(12.,ex/std::max(.005,vt)));
  return std::copysign(nl/(1.+series*nl)+ex*ex/(1.+ex)*.25,v);
 }
 static double solve(double x,bool open,double strength){
  const double knee=.62*(open?(x>=0?1.3:1.65):(x>=0?.65:1.3));
  if(std::abs(x)<=knee)return x; // exact zero diode current, no iteration.
  double lo=std::min(0.,x),hi=std::max(0.,x);
  for(int i=0;i<22;++i){const double v=.5*(lo+hi);if(v+strength*current(v,open)>x)hi=v;else lo=v;}
  return .5*(lo+hi);
 }
 void set(const PedalSettings& s){
  if(!first&&s.blackMode==previous.blackMode&&s.black==previous.black&&s.enabled==previous.enabled&&s.open==previous.open&&s.drive==previous.drive&&s.tone==previous.tone&&s.level==previous.level)return;
  if(s.blackMode!=blackDrive.mode){
   oldBlack=blackDrive;
   modeFade=(!first&&blackMix>0.&&mix>0.)?1.:0.;
   blackDrive.mode=s.blackMode;
  }
  blackDrive.set(rate,s.tone);if(first||(!enabled&&mix==0.))blackMix=s.black?1.:0.;
  previous=s;enabled=s.enabled;open=s.open;positiveRail=open?7.6:4.1;negativeRail=open?7.4:3.9;const double rf=jj::overdrive::feedbackResistance(true,std::clamp(s.drive,0.,1.));feedbackGain=jj::overdrive::feedbackGain(rf);feedbackStrength=jj::overdrive::diodeStrength(true,rf);level=std::clamp(s.level,0.,1.);
  auto pole=[&](double f){return std::exp(-2*studioPi*std::clamp(f,1.,rate*.45)/rate);};
  hp=pole(open?480.:720.);lp=pole(850.*std::pow(12.,s.tone));op=pole(std::clamp(3e6/feedbackGain,40.,rate*.45));
  outputDivider=outputPotR/(outputSeriesR+outputPotR);
  outputPole=std::exp(-1./(rate*(outputSeriesR+outputPotR)*outputCapF));
  if(first){mix=enabled?1.:0.;first=false;}
 }
 double tick(double input){
  if(!enabled&&mix==0.)return input;
  mix=std::clamp(mix+(enabled?1.:-1.)/(.005*rate),0.,1.);
  // Both projects use the same -14 dBFS peak / 0dBu voltage convention.
  constexpr double volts=5.492;
  const double x=input*volts;
  blackMix=std::clamp(blackMix+(previous.black?1.:-1.)/(.005*rate),0.,1.);
  double black=blackMix>0.?blackDrive.tick(x,previous.drive,rate)*level/volts:0.;
  if(modeFade>0.){
   if(blackMix>0.)black+=modeFade*(oldBlack.tick(x,previous.drive,rate)*level/volts-black);
   modeFade=std::max(0.,modeFade-1./(.005*rate));
  }
  if(blackMix==1.)return input+(black-input)*mix;
  low=hp*low+(1.-hp)*x;
  const double target=x+solve((x-low)*(feedbackGain-1.),open,feedbackStrength);
  const double slewed=slew+std::clamp(target-slew,-1e6/rate,1e6/rate);
  bandwidth=op*bandwidth+(1.-op)*slewed;
  const double rail=bandwidth>=0.?positiveRail:negativeRail,knee=.85*rail,mag=std::abs(bandwidth);
  slew=std::copysign(mag<=knee?mag:knee+(rail-knee)*std::tanh((mag-knee)/(rail-knee)),bandwidth);
  bandwidth=std::clamp(bandwidth,-negativeRail,positiveRail);
  toneState=std::clamp(activeTone.tick(slew,previous.tone,true,rate),-negativeRail,positiveRail);
  // Active tone-stage output, AC-coupled into the
  // passive level divider. No arbitrary post-circuit gain or normalization.
  outputDc=outputPole*outputDc+(1.-outputPole)*toneState;
  const double wet=(toneState-outputDc)*outputDivider*level/volts;
  return input+(wet+(black-wet)*blackMix-input)*mix;
 }
};
struct ConsoleSettings {bool eq=false,iron=false;double lowDb=0.,midDb=0.,highDb=0.,driveDb=0.;int lowFreq=1,midFreq=2,hp=0;};
// Bilinear, analogue-inspired broad shelves and bell. This is a response
// model, not a component-level tapped-inductor or class-A EQ simulation.
struct ConsoleFilter {
 double b0=1.,b1=0.,b2=0.,a1=0.,a2=0.,z1=0.,z2=0.;
 enum Kind { Low, Bell, High, HP };
 void set(Kind k,double sr,double f,double db){
  if(k!=HP&&db==0.){b0=1.;b1=b2=a1=a2=z1=z2=0.;return;}
  double A=std::pow(10.,db/40.),w=2*studioPi*std::min(f,sr*.45)/sr,c=std::cos(w),s=std::sin(w);
  double alpha=s/(2*.7071067811865476),t=2*std::sqrt(A)*alpha, a0;
  if(k==Bell){alpha=s/(2*.8);b0=1+alpha*A;b1=-2*c;b2=1-alpha*A;a0=1+alpha/A;a1=-2*c;a2=1-alpha/A;}
  else if(k==HP){b0=(1+c)*.5;b1=-(1+c);b2=b0;a0=1+alpha;a1=-2*c;a2=1-alpha;}
  else if(k==Low){b0=A*((A+1)-(A-1)*c+t);b1=2*A*((A-1)-(A+1)*c);b2=A*((A+1)-(A-1)*c-t);a0=(A+1)+(A-1)*c+t;a1=-2*((A-1)+(A+1)*c);a2=(A+1)+(A-1)*c-t;}
  else{b0=A*((A+1)+(A-1)*c+t);b1=-2*A*((A-1)+(A+1)*c);b2=A*((A+1)+(A-1)*c-t);a0=(A+1)-(A-1)*c+t;a1=2*((A-1)-(A+1)*c);a2=(A+1)-(A-1)*c-t;}
  b0/=a0;b1/=a0;b2/=a0;a1/=a0;a2/=a0;
 }
 double tick(double x){double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;}
};
struct OutputIron {
 double coreLow=0.,coreHigh=0.,flux=0.;
 // Saturator LO1166 output equipment-stage model (model index 2),
 // fixed character .5, normal supply, no fault bias. No new magnetic solver.
 double tick(double x,double drive,double lo,double hi,double leak){
  constexpr double character=.5,asym=.085,ampDrive=.9,magnetDrive=1.1;
  coreLow=lo*coreLow+(1-lo)*x;coreHigh=hi*coreHigh+(1-hi)*x;
  flux=leak*flux+(1-leak)*(x-coreLow)*(140./12.);
  double u=flux*magnetDrive*drive*.22;
  const double coreDist=(std::tanh(u)-u)*(.04+.15*character);
  const double gain=drive*(.65+ampDrive*character);
  const double ampY=(std::tanh(x*gain+asym)-std::tanh(asym))/std::max(.1,gain);
  const double blend=.14+.36*character;
  return (1-blend)*x+blend*ampY+coreDist-(x-coreHigh)*(.015+.065*character);
 }
};
struct ConsoleBus {
 struct Channel{std::array<ConsoleFilter,4> filters;OutputIron iron;};
 std::array<Channel,2> channels{};double rate=48000.,drive=1.,lo=0.,hi=0.,leak=0.;ConsoleSettings active{};bool ready=false;
 void prepare(double sr){*this=ConsoleBus{};rate=sr;auto pole=[&](double f){return std::exp(-2*studioPi*f/rate);};lo=pole(12.);hi=pole(17500.);leak=pole(6.6);}
 void set(const ConsoleSettings& s){
  if(ready&&s.eq==active.eq&&s.iron==active.iron&&s.lowDb==active.lowDb&&s.midDb==active.midDb&&s.highDb==active.highDb&&s.driveDb==active.driveDb&&s.lowFreq==active.lowFreq&&s.midFreq==active.midFreq&&s.hp==active.hp)return;
  const double low[]={60.,110.,220.},mid[]={360.,700.,1600.,3200.,4800.},hp[]={0.,50.,80.,120.};
  drive=studioDb(s.driveDb);for(auto& c:channels){
   if(!s.eq||!active.eq)c.filters={};
   if(!s.iron||!active.iron)c.iron={};
   c.filters[0].set(ConsoleFilter::Low,rate,low[std::clamp(s.lowFreq,0,2)],s.lowDb);
   c.filters[1].set(ConsoleFilter::Bell,rate,mid[std::clamp(s.midFreq,0,4)],s.midDb);
   c.filters[2].set(ConsoleFilter::High,rate,12000.,s.highDb);
   if(s.hp)c.filters[3].set(ConsoleFilter::HP,rate,hp[std::clamp(s.hp,0,3)],0.);else c.filters[3]={};
  }active=s;ready=true;
 }
 double tick(double x,int ch){if(!active.eq&&!active.iron)return x;auto& c=channels[ch];if(active.eq){if(active.hp)x=c.filters[3].tick(x);if(active.lowDb!=0.)x=c.filters[0].tick(x);if(active.midDb!=0.)x=c.filters[1].tick(x);if(active.highDb!=0.)x=c.filters[2].tick(x);}if(active.iron)x=c.iron.tick(x,drive,lo,hi,leak);return x;}
};
}
