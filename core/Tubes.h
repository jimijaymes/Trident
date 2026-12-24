#pragma once
#include <cmath>
#include <algorithm>
#include <array>
namespace uhg {
enum class Tube { EL34, EL84, L6, KT88, KT77 };
// Local datasheet anchor fit, not a full curve fit. SI units.
struct TubeData {double mu, gm, va, vg, vs, ia, is, rp, knee, idle, rating; bool coupledPowerLaw=false; Tube kind=Tube::EL34;};
inline TubeData data(Tube t){switch(t){case Tube::KT77:return {11.5,.0105,250,-15,250,.100,.010,23000,25,.035,25,true,Tube::KT77};case Tube::KT88:return {8,.0115,250,-15,250,.140,.003,12000,25,.050,42,false,Tube::KT88};case Tube::EL84:return {19,.0113,250,-7.3,250,.048,.0055,38000,18,.035,12,true,Tube::EL84};case Tube::L6:return {13,.006,250,-14,250,.072,.005,22500,30,.035,30,true,Tube::L6};default:return {11,.011,250,-12.2,250,.100,.015,15000,25,.035,25,true};}}
inline double emission(TubeData t,double vg,double vs){double u0=1.5*t.ia/t.gm;double u=std::max(0.,u0+vg-t.vg+(vs-t.vs)/t.mu);return t.ia*(u/u0)*std::sqrt(u/u0);}
// Shared immutable table of exp(-x), linear interpolation at 1/256 spacing.
struct ValveExpTable {
 std::array<double,4097> values{};
 ValveExpTable(){for(size_t i=0;i<values.size();++i)values[i]=std::exp(-double(i)/256.);}
 double get(double x) const {if(x<=0)return 1.;if(x>=16)return 0.;double p=x*256.;auto i=static_cast<size_t>(p);return values[i]+(values[i+1]-values[i])*(p-i);}
};
inline const ValveExpTable valveExp{};
// Nominal Mullard EL34 trial: current division following van der Veen,
// Koren-style smooth emission fitted to published Mullard operating points.
// One cathode current, partitioned according to instantaneous plate/screen ratio.
// Nominal datasheet fit; not a measured three-dimensional curve tracer fit.
struct PowerProfile {
 double k=0.00264703972, da=0.00306420017, ds=0.0928461519, alpha0=0.949105803, n=7.55293339, soft=0.0167688729; bool beam=false; double contact=0.;
};
// EL34 and 6L6GC retain their prior coefficients exactly. Other profiles use
// a fitted effective grid/contact-potential offset, preserving the 3/2 law.
// EL84: Mullard/Philips. KT77: GEC. KT88 retains the legacy path pending calibration.
// Nominal fits only. The KT88 slot is reserved and unused by the amplifier.
inline constexpr PowerProfile nominalEL34{};
inline constexpr std::array<PowerProfile,5> powerProfiles{{
 nominalEL34,
 {0.0034802598832063, 0.00063779956114867, 0.042856820764409, 1, 6.3428025668831, 0.0062046979509073,false, 2.5337614843767},
 {0.0011107899181798, 0.0027767092918153, 0.12113227560706, 0.98289716885538, 0.2182682034193, 0.011105256130393,true},
 nominalEL34, // Unused KT88 slot. No experimental KT88 coefficients in production.
 {0.0018470566002233, 0.0010613985054664, 0.10838985555957, 0.95153367494739, 0.19563927936463, 0.0081951204842655,true, -1.2463503012938},
}};
inline const PowerProfile& powerProfile(Tube t){return powerProfiles[static_cast<size_t>(t)];}
struct PowerDivisionTable {
 static constexpr int N=8192;
 std::array<double,N+1> a{};
 PowerDivisionTable(const PowerProfile& f){for(int i=0;i<=N;++i){double x=double(i)/N;a[i]=exact(x,f);}}
 static constexpr double kneeX=4./N;
 static double raw(double x,const PowerProfile& f){
  if(f.beam){const double q=f.n*(1.-x);return f.alpha0*x*x/(x*x+q*q);}
  return std::min(1.,f.alpha0*std::pow((2./3.141592653589793)*std::atan2(x,1.-x),1./f.n));}
 // Published power law has an infinite slope at Va=0. Smooth only the
 // sub-0.05% plate/screen-ratio corner to a finite derivative.
 static double exact(double x,const PowerProfile& f){if(f.beam||x>=kneeX)return raw(x,f);
  double a=raw(kneeX,f),phase=(2./3.141592653589793)*std::atan2(kneeX,1.-kneeX);
  double d=a/(f.n*phase)*(2./3.141592653589793)/(kneeX*kneeX+(1.-kneeX)*(1.-kneeX))*kneeX;
  double t=x/kneeX;return t*((2.*a-d)+(d-a)*t);
 }
 double get(double x,double& derivative) const {
  if(x<=0.){derivative=0.;return 0.;}
  if(x>=1.){derivative=0.;return a[N];}
  double f=x*N;int j=std::min(N-1,int(f));
  
  derivative=(a[j+1]-a[j])*N;return a[j]+(a[j+1]-a[j])*(f-j);
 }
};
inline const std::array<PowerDivisionTable,5> powerDivision{{PowerDivisionTable(powerProfiles[0]),PowerDivisionTable(powerProfiles[1]),PowerDivisionTable(powerProfiles[2]),PowerDivisionTable(powerProfiles[3]),PowerDivisionTable(powerProfiles[4])}};
// Table of log(1+exp(x)) and its local derivative. Immutable and shared.
struct PowerSoftTable {
 static constexpr int N=8192;
 std::array<double,N+1> a{};
 PowerSoftTable(){for(int i=0;i<=N;++i){double x=-20.+40.*i/N;a[i]=std::log1p(std::exp(x));}}
 double get(double x,double& d,bool smooth=false)const{
  if(x<=-20.){d=0.;return 0.;}
  if(x>=20.){d=1.;return x;}
  double t=(x+20.)*(N/40.);int j=std::min(N-1,int(t));d=(a[j+1]-a[j])*(N/40.);
  if(smooth){
   const double left=j?(a[j]-a[j-1])*(N/40.):0.;
   const double right=j+1<N?(a[j+2]-a[j+1])*(N/40.):1.;
   d=.5*(d+left+(right-left)*(t-j));
  }
  return a[j]+(a[j+1]-a[j])*(t-j);
 }
};
inline const PowerSoftTable powerSoft{};
// ipG and isG are grid derivatives. powerLoaded folds screen sag into ipG.
struct PowerTubeCurrents {double ip,is,ds,dp=0.,dipDs=0.,disDp=0.,ipG=0.,isG=0.;};
inline PowerTubeCurrents powerCurrents(Tube kind,double vp,double vg,double vs,bool smooth=false){
 const bool plateActive=vp>=0.;vp=std::max(0.,vp);vs=std::max(0.,vs);
 const auto& f=powerProfile(kind);
 if(vp+vs<=0.)return {};
 // Contact offset is calibrated only with an energized screen. Fade it
 // smoothly to zero below 50 V; avoid spurious current at a collapsed bus.
 double contact=f.contact,screenGain=f.ds;
 if(vs<50.&&contact!=0.){double t=vs*.02;screenGain+=.04*contact*(1.-t);contact*=t*(2.-t);}
 double v=vg+f.da*vp+f.ds*vs+contact,u=std::max(0.,v),du=v>0.?screenGain:0.,duDp=v>0.?f.da:0.;
 double dg=v>0.?1.:0.;if(vs>0.){double w=f.soft*vs,x=v/w,d=0.,y=powerSoft.get(x,d,smooth);dg=d;u=w*y;du=screenGain*d+f.soft*(y-x*d);duDp=f.da*d;}
 if(u<=0.)return {};
 double root=std::sqrt(u),ik=f.k*u*root,den=vp+vs,derivative=0.;
 // Guard the unmeasured near-zero electrode-voltage corner: no collection
 // with both collection electrodes at cathode potential. Continuous below 1 V.
 const double scale=1.5*f.k*root;
 double dik=scale*du,dikDp=scale*duDp;
 if(den<1.){dik=dik*den+ik;dikDp=dikDp*den+ik;ik*=den;}
 const double invDen=1./den;
 double a=powerDivision[static_cast<size_t>(kind)].get(vp*invDen,derivative);
 const double invSlope=derivative*invDen*invDen;
 double daDs=-invSlope*vp,daDp=invSlope*vs;
 if(vs<1.){daDs=daDs*vs-(1.-a);daDp*=vs;a=1.-(1.-a)*vs;}
 // d(Is)/d(Vs) for the existing implicit per-tube screen resistor.
 double is=ik*(1.-a),ds=dik*(1.-a)-ik*daDs;
 const double ig=scale*dg*std::min(1.,den);return {ik*a,is,ds,plateActive?dikDp*a+ik*daDp:0.,dik*a+ik*daDs,plateActive?dikDp*(1.-a)-ik*daDp:0.,ig*a,ig*(1.-a)};
}
inline PowerTubeCurrents powerLoaded(Tube kind,double vp,double vg,double available,double resistance,double& residual,double* seed=nullptr){
 available=std::max(0.,available);residual=0.;
 if(available<=0.||resistance<=0.)return powerCurrents(kind,vp,vg,available);
 double lo=0.,hi=available,z=seed?std::clamp(*seed,0.,available):available;
 PowerTubeCurrents c{};
 // Safeguarded Newton: screen-current monotonicity gives a bracket; no allocations.
 for(int j=0;j<14;++j){
  c=powerCurrents(kind,vp,vg,z);double e=z+resistance*c.is-available;residual=std::abs(e);
  if(residual<1e-7){if(seed)*seed=z;c.ipG-=c.dipDs*resistance*c.isG/(1.+resistance*c.ds);c.dp-=c.dipDs*resistance*c.disDp/(1.+resistance*c.ds);return c;}
  if(e>0.)hi=z;else lo=z;
  double next=z-e/(1.+resistance*c.ds);
  // At cutoff the exact root can be the supply rail. Recheck its
  // residual next iteration instead of bisecting away from the root.
  z=(hi==available&&next>=hi&&lo<hi)?hi:(next>lo&&next<hi?next:(lo+hi)*.5);
 }
 if(seed)*seed=std::clamp(available-resistance*c.is,0.,available);
 c.ipG-=c.dipDs*resistance*c.isG/(1.+resistance*c.ds);c.dp-=c.dipDs*resistance*c.disDp/(1.+resistance*c.ds);return c;
}
inline PowerTubeCurrents el34Currents(double vp,double vg,double vs){return powerCurrents(Tube::EL34,vp,vg,vs);}
inline PowerTubeCurrents el34Loaded(double vp,double vg,double available,double r,double& residual,double* seed=nullptr){return powerLoaded(Tube::EL34,vp,vg,available,r,residual,seed);}
struct EL34DivisionTable {static double exact(double x){return PowerDivisionTable::exact(x,nominalEL34);}};
inline double plate(TubeData t,double vp,double vg,double vs){if(t.coupledPowerLaw)return powerCurrents(t.kind,vp,vg,vs).ip;vp=std::max(0.,vp);double knee=(1-valveExp.get(vp/t.knee))/(1-valveExp.get(t.va/t.knee));double slope=std::max(0.,1+(vp-t.va)/(t.rp*t.ia));return emission(t,vg,vs)*knee*slope;}
inline double screenCurrent(TubeData t,double vp,double vg,double vs){if(t.coupledPowerLaw)return powerCurrents(t.kind,vp,vg,vs).is;double share=t.is/t.ia; double collect=1+2*valveExp.get(std::max(0.,vp)/t.knee);double ref=1+2*valveExp.get(t.va/t.knee);return emission(t,vg,vs)*share*collect/ref*std::max(0.,vs)/t.vs;}
// Factorised lookup of the ECC83 resistive load line. Axis u is effective
// grid overdrive; axis a represents the combined plate/cathode resistance.
struct TriodeLoadTable {
 static constexpr int U=1025,A=257;
 std::array<float,U*A> table{};
 TriodeLoadTable(){for(int j=0;j<A;++j){double a=std::expm1(std::log(257.)*j/(A-1));for(int i=0;i<U;++i){double u=128.*i*i/((U-1.)*(U-1.)),lo=0,hi=std::sqrt(u);for(int k=0;k<28;++k){double z=(lo+hi)*.5;if(z*z+a*z*z*z>u)hi=z;else lo=z;}double z=(lo+hi)*.5;table[j*U+i]=float(z*z*z);}}}
 double get(double u,double a)const{
 if(u<=0)return 0.;
 if(u>128||a<0||a>256){double lo=0,hi=std::sqrt(u);for(int k=0;k<24;++k){double z=(lo+hi)*.5;if(z*z+a*z*z*z>u)hi=z;else lo=z;}double z=(lo+hi)*.5;return z*z*z;}
 double x=std::sqrt(u/128.)*(U-1),y=std::log1p(a)*(A-1)/std::log(257.);int i=std::min(U-2,int(x)),j=std::min(A-2,int(y));double f=x-i,g=y-j;
 double p=table[j*U+i]*(1-f)+table[j*U+i+1]*f,q=table[(j+1)*U+i]*(1-f)+table[(j+1)*U+i+1]*f;return p+(q-p)*g;
 }
};
inline const TriodeLoadTable triodeLoad{};
inline double triodeCurrent(double vp,double vg){ // ECC83S: 1.2mA, 1.6mS, mu 100 at 250V/-2V.
 double u=std::max(0.,1.125+vg+2+(vp-250)/100);return .0012*(u/1.125)*std::sqrt(u/1.125)*std::clamp(vp/10.,0.,1.);}
}
