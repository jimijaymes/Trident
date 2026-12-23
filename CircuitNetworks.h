#pragma once
#include <algorithm>
#include <cmath>
namespace jj::pedals {
constexpr double pi=3.14159265358979323846;
// Compact backward-Euler companion circuit for the RAT's inverting node.
// Dominant-pole LM308, two series RC legs and parallel Rf/Cf. No iterations.
// Saturating the actual output before updating capacitor voltages keeps the
// feedback states consistent with rail and slew limiting.
struct RatFeedback {
 double cFast=0.,cSlow=0.,cFb=0.,out=0.,couplingCap=0.;
 double lastDrive=-1,lastRuetz=-1,lastFat=-1,lastRate=-1,lastSmooth=-1;
 double z1=0,z2=0,g1=0,g2=0,gc=0,invSum=0,fb=0,k=0,denInv=0,step=0;
 double tick(double input,double drive,double ruetz,double fat,double railP,double railN,double rate,double smooth=0.) {
  if(drive!=lastDrive||ruetz!=lastRuetz||fat!=lastFat||rate!=lastRate||smooth!=lastSmooth){
   lastDrive=drive;lastRuetz=ruetz;lastFat=fat;lastRate=rate;lastSmooth=smooth;
   const double rf=std::max(1.,100000.*drive*drive),rFast=47.+953.*ruetz,rSlow=560.;
   const double cFastF=2.2e-6,cSlowF=4.7e-6*(1.+2.*fat),cFbF=100e-12*(1.+smooth);
   z1=1./(rate*cFastF);z2=1./(rate*cSlowF);
   g1=1./(rFast+z1);g2=1./(rSlow+z2);gc=cFbF*rate;
   const double gf=1./rf+gc;
   invSum=1./(g1+g2+gf);fb=gf*invSum;
   k=2*pi*500000./rate;denInv=1./(1.+k*(fb+1./100000.));step=300000./rate;
  }
  const double offset=(g1*cFast+g2*cSlow+gc*cFb)*invSum;
  const double wanted=(out+k*(input-offset))*denInv;
  const double actual=std::clamp(out+std::clamp(wanted-out,-step,step),-railN,railP);
  const double n=fb*actual+offset;
  cFast+=z1*g1*(n-cFast);cSlow+=z2*g2*(n-cSlow);cFb=n-actual;
  out=actual;return out;
 }
};
inline double parallel(double a,double b){return a*b/(a+b);}
// Loaded, small-signal common-emitter reduction (representative beta and
// intrinsic emitter resistance). Preserves collector-to-base feedback,
// base bias and source/collector resistances without a full BJT solve.
struct MuffStage {
 double gain,inputR,hp,lp;
 static MuffStage make(double rs,double rc,double re,double rf,double load,double supply) {
  const double beta=200.,rIntrinsic=.026/(supply*.5/rc);
  const double gm=1./(re+rIntrinsic),gF=1./rf,gC=1./parallel(rc,load);
  const double a=(gm-gF)/(gC+gF);
  const double rb=1./(1./100000.+1./(beta*(re+rIntrinsic))+gF*(1.+a));
  const double gain=a*rb/(rs+rb);
  const double hp=1./(2*pi*(rs+rb)*100e-9);
  const double lp=1./(2*pi*parallel(rs,rb)*470e-12*(1.+a));
  return {gain,rs+rb,hp,lp};
 }
};
struct MuffSetup {
 double lastSupply=0.;bool lastRam=false;
 MuffStage q1{},q2{},q3{},q4{};
 void set(bool ram,double supply){
  if(supply==lastSupply&&ram==lastRam)return;
  lastSupply=supply;lastRam=ram;
  q4=MuffStage::make(1.,12000.,2700.,ram?470000.:390000.,100000.,supply);
  q3=MuffStage::make(8200.,ram?12000.:15000.,100.,470000.,33000.,supply);
  q2=MuffStage::make(8200.,ram?12000.:10000.,100.,470000.,q3.inputR,supply);
  q1=MuffStage::make(33000.,ram?12000.:15000.,100.,470000.,100000.,supply);
 }
};
// Loaded tone pot: LP R-C leg, HP C-R leg, bridged by a 100k linear
// pot and the next transistor's input impedance. Two-node BE solution.
struct MuffTone {
 double lc=0.,hc=0.;
 double lastTone=-1.,lastRL=-1.,lastCL=-1.,lastRH=-1.,lastCH=-1.,lastLoad=-1.,lastSR=-1.;
 double gl=0,gcl=0,gch=0,ga=0,gb=0,inv=0,cross=0,a=0,b=0,invDet=0;
 double tick(double input,double tone,double rLow,double cLow,double rHigh,double cHigh,double load,double rate){
  if(tone!=lastTone||rLow!=lastRL||cLow!=lastCL||rHigh!=lastRH||cHigh!=lastCH||load!=lastLoad||rate!=lastSR){
   lastTone=tone;lastRL=rLow;lastCL=cLow;lastRH=rHigh;lastCH=cHigh;lastLoad=load;lastSR=rate;
   gl=1./rLow;const double gh=1./rHigh;gcl=cLow*rate;gch=cHigh*rate;
   ga=1./std::max(1.,100000.*tone);gb=1./std::max(1.,100000.*(1.-tone));const double gw=1./load;
   inv=1./(ga+gb+gw);cross=ga*gb*inv;
   a=gl+gcl+ga-ga*ga*inv;b=gh+gch+gb-gb*gb*inv;invDet=1./(a*b-cross*cross);
  }
  const double u=gl*input+gcl*lc,v=gch*(input-hc);
  const double l=(b*u+cross*v)*invDet,h=(a*v+cross*u)*invDet;
  lc=l;hc=input-h;return (ga*l+gb*h)*inv;
 }
};
}
