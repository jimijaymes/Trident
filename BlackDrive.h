#pragma once
#include "CircuitNetworks.h"
namespace uhg::trident {
enum class BlackMode { Stock, SiliconLED16, FatLED12 };
struct BlackDrive {
 BlackMode mode=BlackMode::Stock;
 jj::pedals::RatFeedback feedback;
 double dc=0,upper=0,filtered=0,highPass=0,lowPass=0,filterPole=0,load=1;
 void set(double rate,double tone){
  auto pole=[rate](double f){return std::exp(-2*jj::pedals::pi*std::min(rate*.45,f)/rate);};
  highPass=pole(14.5);lowPass=pole(159154.);
  double r=1500.+100000.*tone*tone;
  load=1e6/(1e6+r);
  filterPole=pole(1./(2*jj::pedals::pi*jj::pedals::parallel(r,1e6)*3.3e-9));
 }
 double tick(double x,double drive,double rate){
  dc=highPass*dc+(1.-highPass)*x;upper=lowPass*upper+(1.-lowPass)*(x-dc);
  const bool fat=mode==BlackMode::FatLED12,asym=mode==BlackMode::SiliconLED16;
  // Half the supply increase on each rail. Full Fat triples the 4.7uF leg.
  const double swing=asym?3.5:(fat?1.5:0.);
  // 10k effective Drive pot on the modded circuits, same quadratic taper.
  const double potDrive=mode==BlackMode::Stock?drive:drive*std::sqrt(.1);
  const double op=feedback.tick(upper,potDrive,0.,fat?1.:0.,4.+swing,3.7+swing,rate);
  const double zc=1./(rate*4.7e-6),rs=1000.+zc,loadFactor=1.+rs/1e6;
  const double excitation=op-feedback.couplingCap;
  const double target=std::abs(excitation/loadFactor),strength=2.8*rs/(1000.*loadFactor);
  double y=target;
  // Collection type 10 has two positive Si junctions and a negative
  // red LED. Type 1 uses a single red LED in each direction.
  const bool led=fat||(asym&&excitation<0.);
  const double knee=led?.62*1.65:(asym?.806:.403);
  const double vt=led?.090:(asym?.110:.055),series=led?.13:.065;
  if(target>knee){
   double lo=knee,hi=target;
   for(int i=0;i<22;++i){
    double v=(lo+hi)*.5,e=v-knee,n=vt*std::expm1(std::min(12.,e/vt));
    if(v+strength*(n/(1.+series*n)+.25*e*e/(1.+e))>target)hi=v;else lo=v;
   }
   y=.5*(lo+hi);
  }
  y=std::copysign(y,excitation);
  feedback.couplingCap+=zc*(excitation-y)/rs;
  filtered=filterPole*filtered+(1.-filterPole)*y*load;
  return filtered*.60; // same fixed RAT output calibration as Collection 0.2.2
 }
};
}
