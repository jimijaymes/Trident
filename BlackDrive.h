#pragma once
#include "CircuitNetworks.h"
namespace uhg::trident {
enum class BlackMode { Stock, Open12, FatLED12 };
struct BlackDrive {
 // Approximate 25 C forward curves. Series junctions multiply nVt and R.
 struct Branch {
  double saturationA,nVt,ohms;
  // Solve Vin = (Rsource + Rseries)*I + nVt*log1p(I/Is).
  // w = (I+Is)*Rtotal/nVt. Halley steps on w+log(w)=t avoid exp overflow.
  double solve(double vin,double source,double logB) const {
   const double scale=(source+ohms)/nVt,b=scale*saturationA;
   const double t=vin/nVt+b+logB;
   if(t<-19.)return vin; // less than 1 nV of loading
   double w=t>1.?t-std::log(t):std::exp(t);
   if(t>-14.){
    for(int i=0;i<3;++i){
     const double f=w+std::log(w)-t,p=w+1.;
     w-=w*f/(p+.5*f/p);
    }
   }
   const double current=std::max(0.,(w-b)/scale);
   return std::max(0.,vin-source*current);
  }
 };
 static constexpr Branch silicon{6e-9,.050,1.},twoSi{6e-9,.100,2.};
 static constexpr Branch red{4e-13,.075,13.},blue{2e-16,.085,23.};
 double zc=0.,rs=0.,loadFactor=1.,source=0.,logSi=0.,logPair=0.,logRed=0.,logBlue=0.;
 double outputPole=0.,outputDc=0.;
 BlackMode mode=BlackMode::Stock;
 jj::pedals::RatFeedback feedback;
 double dc=0,upper=0,filtered=0,highPass=0,lowPass=0,filterPole=0,load=1;
 void set(double rate,double tone){
  zc=1./(rate*4.7e-6);
  rs=1000.+zc;
  loadFactor=1.+rs/1e6;
  source=rs/loadFactor;
  auto logB=[this](Branch d){return std::log((source+d.ohms)*d.saturationA/d.nVt);};
  logSi=logB(silicon);logPair=logB(twoSi);logRed=logB(red);logBlue=logB(blue);
  // AC-coupled buffer into the Level pot (representative 1 uF / 100 kOhm).
  outputPole=std::exp(-1./(rate*1e-6*100000.));
  auto pole=[rate](double f){return std::exp(-2*jj::pedals::pi*std::min(rate*.45,f)/rate);};
  highPass=pole(14.5);lowPass=pole(159154.);
  double r=1500.+100000.*tone*tone;
  load=1e6/(1e6+r);
  filterPole=pole(1./(2*jj::pedals::pi*jj::pedals::parallel(r,1e6)*3.3e-9));
 }
 double tick(double x,double drive,double rate){
  dc=highPass*dc+(1.-highPass)*x;upper=lowPass*upper+(1.-lowPass)*(x-dc);
  const bool fat=mode==BlackMode::FatLED12,asym=mode==BlackMode::Open12;
  // Half the supply increase on each rail. Full Fat triples the 4.7uF leg.
  const double swing=(asym||fat)?1.5:0.;
  // 10k effective Drive pot on the modded circuits, same quadratic taper.
  const double potDrive=mode==BlackMode::Stock?drive:drive*std::sqrt(.1);
  const double op=feedback.tick(upper,potDrive,0.,fat?1.:0.,4.+swing,3.7+swing,rate);
  const double excitation=op-feedback.couplingCap;
  const auto diode=fat?blue:(asym?(excitation<0.?red:twoSi):silicon);
  const double logB=fat?logBlue:(asym?(excitation<0.?logRed:logPair):logSi);
  const double y=std::copysign(diode.solve(std::abs(excitation)/loadFactor,source,logB),excitation);
  feedback.couplingCap+=zc*(excitation-y)/rs;
  filtered=filterPole*filtered+(1.-filterPole)*y*load;
  outputDc+=(1.-outputPole)*(filtered-outputDc);
  return filtered-outputDc;
 }
};
}
