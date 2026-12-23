#pragma once
#include <algorithm>
#include <cmath>
namespace uhg {
// Circuit-specific trial only: current loads are held from the accepted output
// stage sample. These are positive passive companions, not an audio effect.
struct SupplyTrialSpec {
 double plateC,screenC,seriesL,seriesR;
 bool physicalScreen;
};
struct SupplyTrialCoefficients {
 double hp=0.,hs=0.,gl=0.,r=0.,g=0.,onA=1.,offDen=0.,onDen=0.,phaseStep=0.;
 bool physical=false,inductive=false;
 void prepare(SupplyTrialSpec s,double dt,double sourceR,double mainsHz,bool screenNetwork) {
  hp=dt/s.plateC;hs=dt/s.screenC;r=s.seriesR;g=1./sourceR;onA=1./(1.+hp*g);
  physical=screenNetwork&&s.physicalScreen;inductive=physical&&s.seriesL>0.;
  gl=inductive?dt/s.seriesL:0.;
  const double k=inductive?gl:1.;
  offDen=1./((inductive?1.:0.)+k*(r+hp+hs));
  onDen=1./((inductive?1.:0.)+k*(r+hp*onA+hs));
  phaseStep=6.28318530717958647692*mainsHz*dt;
 }
};
struct SupplyTrialState {
 double phase=0.,branchCurrent=0.,chargeCurrent=0.,kclError=0.,kvlError=0.;
 void reset(){*this={};}
};
inline void advanceSupplyTrial(const SupplyTrialCoefficients& c,SupplyTrialState& z,double peak,
 double plates,double downstream,double& vp,double& vs){
 z.phase+=c.phaseStep;if(z.phase>=6.28318530717958647692)z.phase-=6.28318530717958647692;
 const double emf=peak*std::abs(std::sin(z.phase));
 const double oldP=vp,oldS=vs,oldI=z.branchCurrent;
 if(!c.physical){
   const double dis=vp-c.hp*(plates+downstream);
   vp=emf>dis?(dis+c.hp*c.g*emf)*c.onA:dis;
   z.chargeCurrent=std::max(0.,c.g*(emf-vp));
   z.kclError=std::abs((vp-oldP)/c.hp-z.chargeCurrent+plates+downstream);z.kvlError=0.;
   return;
 }
 // Simultaneous backward Euler C-(L/R)-C companion. Evaluate diode-off
 // first, then the diode-on active set only if the source conducts.
 const double vs0=vs-c.hs*downstream;
 const double vp0=vp-c.hp*plates;
 const double ki=c.inductive?c.gl:1.,hist=c.inductive?oldI:0.;
 double i=(hist+ki*(vp0-vs0))*c.offDen;
 double nextP=vp0-c.hp*i;
 if(emf>nextP){
  const double onP=(vp0+c.hp*c.g*emf)*c.onA;
  i=(hist+ki*(onP-vs0))*c.onDen;nextP=onP-c.hp*c.onA*i;
 }
 vp=nextP;vs=vs0+c.hs*i;z.branchCurrent=i;
 z.chargeCurrent=std::max(0.,c.g*(emf-vp));
 z.kclError=std::max(std::abs((vp-oldP)/c.hp-z.chargeCurrent+plates+i),
                     std::abs((vs-oldS)/c.hs-i+downstream));
 z.kvlError=std::abs(vp-vs-c.r*i-(c.inductive?(i-oldI)/c.gl:0.));
}
}

