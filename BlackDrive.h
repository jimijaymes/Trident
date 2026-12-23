#pragma once
#include "CircuitNetworks.h"
namespace uhg::trident {
struct BlackDrive {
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
  const double op=feedback.tick(upper,drive,0.,0.,4.,3.7,rate);
  const double zc=1./(rate*4.7e-6),rs=1000.+zc,loadFactor=1.+rs/1e6;
  const double excitation=op-feedback.couplingCap;
  const double target=std::abs(excitation/loadFactor),strength=2.8*rs/(1000.*loadFactor);
  double y=target;
  if(target>.403){
   double lo=.403,hi=target;
   for(int i=0;i<22;++i){
    double v=(lo+hi)*.5,e=v-.403,n=.055*std::expm1(std::min(12.,e/.055));
    if(v+strength*(n/(1.+.065*n)+.25*e*e/(1.+e))>target)hi=v;else lo=v;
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
