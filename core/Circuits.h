#pragma once
#include <cmath>
#include <algorithm>
#include "Tubes.h"
namespace uhg {
// Backward Euler nodal passive tone stack: slope resistor, three capacitors,
// bass rheostat, mid rheostat, treble potentiometer and master input load.
struct ToneStack {
 double history[3]{}; double presenceCharge=0; double inverse[6][6]{}; double key[20]{}; bool cached=false; double trebleBranchCharge=0.,reverbCharge=0.;
 double process(double in,double dt,double bass,double mid,double treble,double slope=33000,double ct=470e-12,double cb=22e-9,double cm=22e-9,double sourceR=0,double presenceResistance=0,double midR=25000.,double inputShunt=0.,double presenceCap=3e-9,double outputLoad=1e6,bool inputRC=false,double* portCurrent=nullptr,double trebleBranchR=0.,double trebleBranchC=0.,double reverbR=0.,double reverbC=0.,bool splitMid=false){
 double a[6][7]{}; // slope, treble top, bass top, lower stack, wiper
 auto stamp=[&](int i,int j,double g,double h=0.){if(i>=0){a[i][i]+=g;a[i][6]+=h;}if(j>=0){a[j][j]+=g;a[j][6]-=h;}if(i>=0&&j>=0){a[i][j]-=g;a[j][i]-=g;}};
 auto cap=[&](int i,int j,double c,int k,double source=0.){double g=c/dt;stamp(i,j,g,g*(history[k]+source));};
 if(inputShunt>0)stamp(5,-1,1./inputShunt);stamp(0,5,1./slope);stamp(5,-1,1./std::max(1.,sourceR),in/std::max(1.,sourceR));
 cap(1,5,ct,0);cap(0,2,cb,1);cap(0,3,cm,2);
 // The unused mid-pot top node is a series junction: eliminate it exactly.
 stamp(2,3,1./(100+1e6*bass+(splitMid?100.+midR*(1.-mid):0.)));stamp(3,-1,1./(100+midR*mid));
 stamp(1,4,1./(100+250000*(1-treble)));stamp(4,2,1./(100+250000*treble));stamp(4,-1,1./std::max(1.,outputLoad));
 // Series RC shunt at treble wiper, eliminated analytically using backward Euler.
 const double pg=presenceResistance>0?1./(presenceResistance+dt/presenceCap):0.;
 const int rcNode=inputRC?5:4;stamp(rcNode,-1,pg,pg*presenceCharge);
 const double tg=trebleBranchC>0.?1./(trebleBranchR+dt/trebleBranchC):0.;stamp(1,5,tg,tg*trebleBranchCharge);
 const double rg=reverbC>0.?1./(reverbR+dt/reverbC):0.;stamp(4,-1,rg,rg*reverbCharge);
 double nextKey[]={dt,bass,mid,treble,slope,ct,cb,cm,sourceR,presenceResistance,midR,inputShunt,presenceCap,outputLoad,double(inputRC),trebleBranchR,trebleBranchC,reverbR,reverbC,double(splitMid)};
 if(!cached||!std::equal(key,key+20,nextKey)){
 double m[6][12]{};
 for(int i=0;i<6;++i){for(int j=0;j<6;++j)m[i][j]=a[i][j];m[i][i+6]=1.;}
 for(int k=0;k<6;++k){double d=m[k][k];for(int j=0;j<12;++j)m[k][j]/=d;for(int i=0;i<6;++i)if(i!=k){double f=m[i][k];for(int j=0;j<12;++j)m[i][j]-=f*m[k][j];}}
 for(int i=0;i<6;++i)for(int j=0;j<6;++j)inverse[i][j]=m[i][j+6];
 std::copy(nextKey,nextKey+20,key);cached=true;
 }
 double result[6]{};for(int i=0;i<6;++i)for(int j=0;j<6;++j)result[i]+=inverse[i][j]*a[j][6];
 for(int i=0;i<6;++i)a[i][6]=result[i];
 if(portCurrent)*portCurrent=(in-a[5][6])/std::max(1.,sourceR);
 history[0]=a[1][6]-a[5][6];history[1]=a[0][6]-a[2][6];history[2]=a[0][6]-a[3][6];if(pg>0)presenceCharge+=dt/presenceCap*pg*(a[rcNode][6]-presenceCharge);else presenceCharge=0;if(tg>0.)trebleBranchCharge+=dt/trebleBranchC*tg*(a[1][6]-a[5][6]-trebleBranchCharge);else trebleBranchCharge=0.;if(rg>0.)reverbCharge+=dt/reverbC*rg*(a[4][6]-reverbCharge);else reverbCharge=0.;return a[4][6];
 }
};
// Reduced-order shared-tail nonlinear LTP, DC operating point removed.
struct PhaseInverterSpec {double plate1=82000,plate2=100000,tail=10470,biasR=470,coupling=22e-9,gridLeak=220000,gridStop=5600;};
struct PhaseInverter {
 double dc1=0,dc2=0; bool initialized=false;
 static double current(double grid,double cath,double supply,double r,double* seed=nullptr){
 double available=std::max(0.,supply-cath);
 constexpr double K=.0012/(1.125*1.0606601717798212);
 double u=std::max(0.,1.125+grid-cath+2+(available-250)/100);
 if(u<=0.||available<=0.){if(seed)*seed=0.;return 0.;}
 double lo=0,hi=available/r;
 double i=std::clamp(seed?*seed:K*triodeLoad.get(u,K*r/100.),lo,hi);
 for(int k=0;k<20;++k){
 double vp=available-i*r, w=std::max(0.,u-i*r/100.);
 double knee=std::clamp(vp/10.,0.,1.);const double root=std::sqrt(w);
 double f=K*w*root*knee-i;
 if(std::abs(f)<1e-10){if(seed)*seed=i;return i;}
 if(f>0)lo=i;else hi=i;
 double slope=1+1.5*K*root*r/100.*knee;
 if(vp>0&&vp<10)slope+=K*w*root*r/10.;
 double next=i+f/slope;i=(next>lo&&next<hi)?next:(lo+hi)*.5;
 }
 if(seed)*seed=i;return i;
 }
 static double cathSlope(double grid,double cath,double supply,double r,double i,double gridSlope){
 constexpr double K=.0012/(1.125*1.0606601717798212);
 const double vp=supply-cath-i*r,w=std::max(0.,1.125+grid-cath+2+(vp-250)/100.);
 if(vp<=0||w<=0)return 0.;
 const double a=1.5*K*std::sqrt(w)*std::clamp(vp/10.,0.,1.),b=vp<10?K*w*std::sqrt(w)/10.:0.;
 return (a*(gridSlope-1.01)-b)/(1+a*r/100.+b*r);
 }
 // Trial: simultaneous Newton on both plate currents and the shared tail.
 // Same current laws and load resistors; tighter residual guards than the nested path.
 // No extra nonlinear state is advanced until all three equations converge.
 double lastI1=0.,lastI2=0.;
 struct PiTerms {double f,den,cath;};
 static PiTerms jointTerms(double grid,double cath,double supply,double r,double i){
  constexpr double K=.0012/(1.125*1.0606601717798212);
  const double available=std::max(0.,supply-cath);
  const double u=std::max(0.,1.125+grid-cath+2+(available-250)/100);
  const double vp=available-i*r,w=std::max(0.,u-i*r/100.);
  if(vp<=0.||w<=0.)return {-i,1.,0.};
  const double root=std::sqrt(w),knee=std::clamp(vp/10.,0.,1.);
  const double current=K*w*root;
  const double a=1.5*K*root*knee,b=vp<10.?current/10.:0.;
  return {current*knee-i,1.+r*(a/100.+b),-1.01*a-b};
 }
#ifdef UHG_PI_AUDIT
 inline static thread_local unsigned long long jointAttempts=0,jointSuccess=0,jointIterations=0;
#endif
 bool solveJoint(double g1,double g2,double feedback,double supply,PhaseInverterSpec spec,double& cath,double& i1,double& i2,bool seedFromResult=false)const {
#ifdef UHG_PI_AUDIT
  ++jointAttempts;
#endif
  const double lo=std::min(0.,feedback),hi=supply;
  if(!(hi>lo&&spec.plate1>0.&&spec.plate2>0.&&spec.tail>0.))return false;
  double k=std::clamp(cath,lo,hi);
  double a=std::clamp(seedFromResult?i1:lastI1,0.,std::max(0.,(supply-k)/spec.plate1));
  double b=std::clamp(seedFromResult?i2:lastI2,0.,std::max(0.,(supply-k)/spec.plate2));
  for(int j=0;j<8;++j){
#ifdef UHG_PI_AUDIT
   ++jointIterations;
#endif
   const auto x=jointTerms(g1,k,supply,spec.plate1,a),y=jointTerms(g2,k,supply,spec.plate2,b);
   const double f=feedback+spec.tail*(a+b)-k;
   if(std::abs(x.f)<1e-13&&std::abs(y.f)<1e-13&&std::abs(f)<1e-8){
    cath=k;i1=a;i2=b;
#ifdef UHG_PI_AUDIT
    ++jointSuccess;
#endif
    return true;
   }
   const double va=x.f/x.den,vb=y.f/y.den,sa=x.cath/x.den,sb=y.cath/y.den;
   const double dk=(f+spec.tail*(va+vb))/(1.-spec.tail*(sa+sb));
   const double next=k+dk;
   if(!std::isfinite(next)||next<lo||next>hi)return false;
   const double na=a+va+sa*dk,nb=b+vb+sb*dk;
   if(!std::isfinite(na)||!std::isfinite(nb))return false;
   k=next;a=std::clamp(na,0.,std::max(0.,(supply-k)/spec.plate1));b=std::clamp(nb,0.,std::max(0.,(supply-k)/spec.plate2));
  }
  return false;
 }
 double feedbackCap=0; double gridReference=0;
 double tailEstimate=0, cachedDt=0, alpha=0, cachedBias=0,cachedTail=0,gridFactor=0;
 void process(double input,double feedback,double supply,double dt,double &o1,double &o2,PhaseInverterSpec spec={},bool eco=false,double secondInput=0.,bool joint=false){
 if(cachedDt!=dt){cachedDt=dt;alpha=1-std::exp(-6.283185307*2*dt);}if(cachedBias!=spec.biasR||cachedTail!=spec.tail){cachedBias=spec.biasR;cachedTail=spec.tail;gridFactor=1-spec.biasR/spec.tail;}
 // Feedback node drives the tail and AC-coupled reference grid.
 const double fbAlpha=dt/(0.1+dt);feedbackCap+=fbAlpha*(feedback-feedbackCap);
 const double gridFeedback=feedback-feedbackCap+secondInput;
 double lo=std::min(0.,feedback),hi=supply;double i1=0,i2=0;
 double cath=initialized?std::clamp(tailEstimate,lo,hi):supply*.03;
 double prevCath=0.,prevF=0.;bool havePrev=false;
 double seed1=0.,seed2=0.;
 const bool solved=joint&&initialized&&solveJoint(input+gridReference,gridFeedback+gridReference,feedback,supply,spec,cath,i1,i2);
 if(!solved)for(int k=0;k<(eco?14:20);++k){
 double gridDC=initialized?gridReference:(cath-feedback)*gridFactor;
 i1=current(input+gridDC,cath,supply,spec.plate1,k?&seed1:nullptr);
 i2=current(gridFeedback+gridDC,cath,supply,spec.plate2,k?&seed2:nullptr);
 seed1=i1;seed2=i2;

 double f=feedback+(i1+i2)*spec.tail-cath;
 if(std::abs(f)<1e-5)break;
 if(f>0)lo=cath;else hi=cath;
 if(k+1==(eco?14:20))break;
 double next=(lo+hi)*.5;
 if(eco&&havePrev&&f!=prevF){const double sec=cath-f*(cath-prevCath)/(f-prevF);if(sec>lo&&sec<hi)next=sec;}
 const double gs=initialized?0.:gridFactor;
 const double slope=spec.tail*(cathSlope(input+gridDC,cath,supply,spec.plate1,i1,gs)+cathSlope(gridFeedback+gridDC,cath,supply,spec.plate2,i2,gs))-1.;
 const double nr=cath-f/slope;
 if(std::isfinite(nr)&&nr>lo&&nr<hi)next=nr;
 prevCath=cath;prevF=f;havePrev=true;cath=next;
 }
 // If the simultaneous solve needed the nested fallback, use the latter's
 // converged point as a seed for a final tight residual check. Retain its
 // original result if the refined attempt cannot meet the guard.
 if(joint&&initialized&&!solved)solveJoint(input+gridReference,gridFeedback+gridReference,feedback,supply,spec,cath,i1,i2,true);
 tailEstimate=cath;lastI1=i1;lastI2=i2;
 if(!initialized) gridReference=(cath-feedback)*gridFactor;
 else gridReference += dt/(0.022+dt)*((cath-feedback)*gridFactor-gridReference);
 double p1=supply-i1*spec.plate1,p2=supply-i2*spec.plate2;if(!initialized){dc1=p1;dc2=p2;initialized=true;}dc1+=alpha*(p1-dc1);dc2+=alpha*(p2-dc2);o1=dc1-p1;o2=dc2-p2;
 }

 // Coupled reduced-order PI output port and backward-Euler grid load.
 // Preserve the engine's inverted plate-output convention (drive = dc - plate).
 void loaded(double input,double feedback,double supply,double dt,double bias,double cathodeV,
             double charge1,double charge2,double& o1,double& o2,PhaseInverterSpec spec,bool fast){
  if(!initialized){process(input,feedback,supply,dt,o1,o2,spec,false);}
  const double gc=spec.coupling/dt, gl=1/spec.gridLeak, gs=1/spec.gridStop;
  const double g=gc+gl, gg=g+gs, threshold=cathodeV;
  const double factor=1-spec.biasR/spec.tail;
  auto solve=[&](double signal,double cath,double r,double dc,double charge){
   auto eval=[&](double p,double& deriv){
    const double drive=dc-p, rhs=bias*gl+gc*(drive-charge);
    const bool conducting=rhs/g>threshold;
    const double vg=conducting?(rhs+gs*threshold)/gg:rhs/g;
    const double load=gc*(drive-charge-vg);
    const double u=std::max(0.,1.125+signal+cath*factor-cath+2+(p-cath-250)/100);
    constexpr double K=.0012/(1.125*1.0606601717798212);
    const double root=std::sqrt(u), knee=std::clamp((p-cath)/10.,0.,1.);
    const double ip=K*u*root*knee;
    const double dip=1.5*K*root*knee/100+(p>cath&&p<cath+10?K*u*root/10:0);
    deriv=1+r*(dip+gc*(1-gc/(conducting?gg:g)));
    return p-supply+r*(ip-load);
   };
   double lo=-supply,hi=2*supply, p=std::clamp(dc,lo,hi);
   for(int j=0;j<40;++j){double slope=0,f=eval(p,slope);if(std::abs(f)<1e-7)break;
    if(f>0)hi=p;else lo=p;
    const double next=p-f/slope;p=fast&&next>lo&&next<hi?next:(lo+hi)*.5;
   }
   const double u=std::max(0.,1.125+signal+cath*factor-cath+2+(p-cath-250)/100);
   constexpr double K=.0012/(1.125*1.0606601717798212);
   return std::array<double,2>{p,K*u*std::sqrt(u)*std::clamp((p-cath)/10.,0.,1.)};
  };
  double lo=0,hi=supply,cath=std::clamp(tailEstimate,lo,hi);
  std::array<double,2> a{},b{};double prevCath=0,prevF=0;bool havePrev=false;
  for(int k=0;k<32;++k){a=solve(input,cath,spec.plate1,dc1,charge1);b=solve(feedback,cath,spec.plate2,dc2,charge2);
   double f=(a[1]+b[1])*spec.tail-cath;if(std::abs(f)<1e-5||k==31)break;
   if(f>0)lo=cath;else hi=cath;double next=(lo+hi)*.5;
   if(fast&&havePrev&&f!=prevF){const double sec=cath-f*(cath-prevCath)/(f-prevF);if(sec>lo&&sec<hi)next=sec;}
   prevCath=cath;prevF=f;havePrev=true;cath=next;
  }
  tailEstimate=cath;
  // Keep the unloaded DC reference: tracking loaded plate DC would erase blocking shifts.
  o1=dc1-a[0];o2=dc2-b[0];
 }
};
struct GridCoupling {
 double ppimv(double drive,double bias,double dt,PhaseInverterSpec spec,double threshold,double sourceR,double position,double pairs,bool nonlinear){
 const double gc=spec.coupling/dt,t=std::clamp(position,0.,1.);
 const double upper=std::max(1.,250000.*(1-t))*pairs,lower=std::max(1.,250000.*t)*pairs;
 const double gl=1./lower+1./(2200000.*pairs),gs=1./(sourceR+1./gc+upper),rhs=gs*(drive-charge)+gl*bias,g=gs+gl;
 double w=rhs/g,vg=w;
 if(w>threshold){if(nonlinear){double lo=threshold,hi=w;for(int j=0;j<16;++j){double x=(lo+hi)*.5,u=x-threshold,ig=.0001*u*std::sqrt(u);if(g*(x+spec.gridStop*ig)+ig>rhs)hi=x;else lo=x;}vg=(lo+hi)*.5;double u=vg-threshold;w=vg+spec.gridStop*.0001*u*std::sqrt(u);}else{w=(rhs+threshold/spec.gridStop)/(g+1./spec.gridStop);vg=threshold;}}
 charge+=gs*(drive-charge-w)/gc;return vg;
 }


 double charge=0,keyDt=0,keyC=0,keyR=0,keyRs=0,keySource=-1,gc=0,g=0,conductingG=0,capG=0;
 double process(double drive,double bias,double dt,PhaseInverterSpec spec={},double threshold=0,double sourceR=0,bool nonlinearGrid=false){
  const double c=spec.coupling,r=spec.gridLeak,rs=spec.gridStop;
  if(dt!=keyDt||c!=keyC||r!=keyR||rs!=keyRs||sourceR!=keySource){
   keyDt=dt;keyC=c;keyR=r;keyRs=rs;keySource=sourceR;
   gc=c/dt;capG=1/(sourceR+1/gc);g=1/r+capG;conductingG=g+1/rs;
  }
  const double rhs=bias/r+capG*(drive-charge);
  double node=rhs/g;
  double vg=node;
  if(node>threshold){
   if(nonlinearGrid){
    double lo=threshold,hi=node;
    for(int k=0;k<16;++k){double x=(lo+hi)*.5;double u=std::max(0.,x-threshold);double ig=.0001*u*std::sqrt(u);double n=x+rs*ig;if(g*n+ig>rhs)hi=x;else lo=x;}
    vg=(lo+hi)*.5;double u=std::max(0.,vg-threshold);node=vg+rs*.0001*u*std::sqrt(u);
   }else{node=(rhs+threshold/rs)/conductingG;vg=threshold;}
  }
  const double current=capG*(drive-charge-node);
  charge+=current/gc;
  // The capacitor and grid leak see the upstream node. The tube sees
  // the downstream grid, clamped at threshold by ideal grid conduction.
  // Preserve the upstream voltage for charge integration above.
  return vg;
 }
};
}

