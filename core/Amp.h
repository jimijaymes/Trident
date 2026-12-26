#pragma once
#include <cmath>
#include <algorithm>
#include <limits>
#include "Circuits.h"
#include "Tubes.h"
#include "Preamp.h"
#include "EmeraldPreamp.h"
#include "Vintage.h"
#include "TransformerTrial.h"
#include "SupplyTrial.h"
namespace uhg {
inline double clamp(double x,double a,double b){return std::clamp(x,a,b);}
// Interpolate feedback-divider magnitude uniformly in dB between the two damping endpoints.
inline double ac50ModernFeedbackR(double damping){return 274700.*std::pow(51700./274700.,clamp(damping,0.,1.))-4700.;}
inline double lp(double x,double &z,double f,double dt){z+=(1-std::exp(-6.283185307*f*dt))*(x-z);return z;}
// Reduced-order RC feedback divider, with series presence rheostat and capacitor.
struct PresenceNetwork {
 double vintagePresence(double tap,double dt,double rf,double p,double c,double depth,double dc,bool deep,bool punchy=false){
  const double pot=1e6*std::expm1(std::log(16.)*std::clamp(depth,0.,1.))/15.;
  const double rd=deep?pot:pot*1e6/(pot+1e6);
  const double gd=dc/dt,gp=1./std::max(rd,1e-6),gs=gp+gd;
  const double rs=rf+1./gs,source=tap-gd*depthCap/gs;
  // Punchy corrected return: fixed 4k7 to ground, separate AC presence shunt.
  if(punchy){
   const double rp=25000.*(1.-std::clamp(p,0.,1.));
   const double rheostat=rp*10000./(rp+10000.);
   const double gPresence=1./(std::max(1e-6,rheostat)+dt/c);
   const double node=(source/rs+gPresence*capacitor)/(1./rs+1./4700.+gPresence);
   const double i=gPresence*(node-capacitor);
   capacitor+=i*dt/c;depthCap=((source-node)/rs+gd*depthCap)/gs;return node;
  }
  const double presencePot=5000.;
  const double upper=std::max(1e-3,presencePot*(1.-std::clamp(p,0.,1.))),lower=std::max(1e-3,presencePot*std::clamp(p,0.,1.));
  const double gc=c/dt,gw=1./lower+gc,load=upper+1./gw;
  const double node=(source/rs+gc*capacitor/(gw*load))/(1./rs+1./load);
  const double w=(node/upper+gc*capacitor)/(1./upper+gw);
  depthCap=((source-node)/rs+gd*depthCap)/gs;capacitor=w;return node;
 }

 double seriesCap=0; double depthCap=0; double depthLow=0; double capacitor=0; double keyDt=0,keyRf=0,keyRg=0,keyRp=0,keyC=0,rth=0,a=0,den=0;
 double process(double tap,double dt,double rf,double rg,double rp,double c,double depth=0,double depthStrength=.75,double depthPot=0.,double depthC=4.7e-9,double seriesC=0.){
  if(seriesC>0.){const double rs=rf+dt/seriesC, load=rp+dt/c;const double node=((tap-seriesCap)/rs+capacitor/load)/(1./rs+1./rg+1./load);seriesCap+=(tap-seriesCap-node)/rs*dt/seriesC;capacitor+=(node-capacitor)/load*dt/c;return node;}

  if(depthPot>0.){const double rd=depthPot*std::clamp(depth,0.,1.);const double gp=1./std::max(rd,1e-6),gd=depthC/dt, gc=c/dt;const double gs=gp+gd;const double rs=rf+1./gs;const double source=tap-gd*depthCap/gs;const double load=rp+1./gc;const double node=(source/rs+capacitor/load)/(1./rs+1./rg+1./load);depthCap=( (source-node)/rs+gd*depthCap)/gs;capacitor+=(node-capacitor)/(load*gc);return node;}

  depthLow+=(1-std::exp(-6.283185307*120.*dt))*(tap-depthLow);tap-=depthStrength*std::clamp(depth,0.,1.)*depthLow;
  if(dt!=keyDt||rf!=keyRf||rg!=keyRg||rp!=keyRp||c!=keyC){keyDt=dt;keyRf=rf;keyRg=rg;keyRp=rp;keyC=c;rth=rf*rg/(rf+rg);a=dt/c;den=rth+rp+a;}
  const double vth=tap*rg/(rf+rg), i=(vth-capacitor)/den;
  capacitor+=a*i;
  return vth-rth*i;
 }
};
struct Circuit {double B=450, screen=440, primary=1700, load=8, pairs=2, reservoir=50e-6, supplyR=65, screenR=1000, feedbackR=100000, feedbackGround=4700, presenceR=25000, presenceC=100e-9, feedbackTap=4, transformerL=20, leakage=.001, fluxLimit=.65;};
enum class PowerModel { BritishGold, AmericanWhite, AmericanDiamondVintage, AmericanDiamondModern, AmericanTight, AmericanWhiteModern, AmericanDiamondMini, BritishDiamond30, BritishDiamond50, AmericanGrey, Boutique,
 // Compatibility aliases for historical revision comparison harnesses; do not use in new DSP code.
 Marshall=BritishGold, Peavey=AmericanWhite, RectoVintage=AmericanDiamondVintage, RectoModern=AmericanDiamondModern, VHT=AmericanTight, EVH=AmericanWhiteModern, MiniRecto=AmericanDiamondMini, AC30=BritishDiamond30, AC50=BritishDiamond50, SLO=AmericanGrey };
// Provisional architecture seeds; not verified schematic transcriptions.
inline Circuit powerCircuit(PowerModel m){ Circuit q; switch(m){
case PowerModel::AmericanWhite: q.B=490;q.screen=475;q.primary=1900;q.feedbackR=39000;q.presenceR=10000;q.presenceC=133e-9;q.reservoir=100e-6;q.supplyR=35;break;
case PowerModel::AmericanDiamondVintage: case PowerModel::AmericanDiamondModern: q.B=460;q.screen=450;q.primary=1900;q.reservoir=100e-6;q.feedbackR=47000;q.supplyR=45;break;
case PowerModel::AmericanTight: q.B=500;q.screen=480;q.primary=1900;q.feedbackR=33000;q.supplyR=25;q.reservoir=150e-6;break;
case PowerModel::AmericanWhiteModern: q.B=480;q.screen=465;q.primary=1900;q.feedbackR=47000;q.supplyR=35;q.reservoir=100e-6;break;
case PowerModel::AmericanDiamondMini: q.B=433;q.screen=321;q.primary=8000;q.pairs=1;q.reservoir=47e-6;q.supplyR=85;q.screenR=470;break;
case PowerModel::Boutique: q.B=426;q.screen=416;q.primary=4000;q.pairs=1;q.reservoir=33e-6;q.supplyR=65;q.screenR=1000;break;
case PowerModel::BritishDiamond30: q.B=320;q.screen=310;q.primary=4000;q.reservoir=32e-6;q.supplyR=90;q.screenR=100;break;
case PowerModel::BritishDiamond50: q.B=440;q.screen=420;q.primary=3400;q.pairs=1;q.feedbackR=56000;q.reservoir=50e-6;break;
case PowerModel::AmericanGrey: q.B=500;q.screen=480;q.primary=1900;q.feedbackR=39000;q.reservoir=100e-6;q.supplyR=35;break;
default: break;}return q;}
inline bool nativeDepth(PowerModel m,AmericanWhiteModernVoice voice){return m==PowerModel::AmericanTight||m==PowerModel::AmericanWhite||m==PowerModel::AmericanGrey||(m==PowerModel::AmericanWhiteModern&&(voice==AmericanWhiteModernVoice::EL34Blue||voice==AmericanWhiteModernVoice::CovertBlue||voice==AmericanWhiteModernVoice::CovertRed));}
inline Tube nativeTube(PowerModel m){switch(m){case PowerModel::AmericanTight:return Tube::KT88;case PowerModel::BritishDiamond30:case PowerModel::AmericanDiamondMini:return Tube::EL84;case PowerModel::AmericanWhite:case PowerModel::AmericanDiamondVintage:case PowerModel::AmericanDiamondModern:case PowerModel::AmericanWhiteModern:case PowerModel::AmericanGrey:return Tube::L6;default:return Tube::EL34;}}
// plate1, plate2, total cathode/tail resistance, bias resistor, output coupling, branch grid leak, grid stopper.
// EVH 100W values remain provisional pending original power-board schematic.
inline PhaseInverterSpec inverterSpec(PowerModel m){switch(m){
case PowerModel::BritishGold:return {82000,100000,10470,470,22e-9,220000,5600};
case PowerModel::AmericanWhite:return {82000,100000,10470,470,47e-9,220000,2200};
case PowerModel::AmericanDiamondVintage:return {82000,100000,10470,470,100e-9,220000,1500};
case PowerModel::AmericanDiamondModern:return {82000,100000,10470,470,100e-9,220000,1500};
case PowerModel::AmericanWhiteModern:return {82000,100000,10470,470,47e-9,220000,1500};
case PowerModel::AmericanGrey:return {82000,100000,10470,470,47e-9,220000,2200};
case PowerModel::Boutique:return {100000,100000,48200,1200,33e-9,220000,10000};
case PowerModel::BritishDiamond30:return {100000,100000,48200,1200,150e-9,220000,1500};
case PowerModel::AmericanDiamondMini:return {82000,120000,10470,470,47e-9,220000,1500};
case PowerModel::AmericanTight:return {82000,100000,10470,470,100e-9,220000,2200};
case PowerModel::BritishDiamond50:return {82000,100000,10470,470,22e-9,220000,5600};
}return {};}
// Standard and Light share the optimized numerical baseline. light identifies the experimental Light mode only.
// Legacy is an exact reference for historical DSP regression tests; the plugin selects I or II.
enum class ReactiveLoad { Legacy, I, II };
struct SpeakerLoadSpec {double re,fs,lm,rm,le,lossL,lossR;};
inline SpeakerLoadSpec speakerLoadSpec(ReactiveLoad load,double nominal=8.){
 const double scale=nominal/8.;
 if(load==ReactiveLoad::II)return {6.8*scale,120.,.016*scale,36.*scale,.00015*scale,.00065*scale,18.*scale};
 if(load==ReactiveLoad::I)return {6.4*scale,95.,.018*scale,43.6*scale,.00015*scale,.00035*scale,18.*scale};
 return {nominal*.8,95.,.018,nominal*5.45,.0005,0.,0.};
}
struct Controls {EmeraldVoice emeraldVoice=EmeraldVoice::HighGain;double diamondFeedbackR=0.,diamondPresenceC=100e-9,diamondResonanceC=3.3e-9;bool feedbackPredictor=true;bool transformerTrial=false;bool boutiqueReferenceTrial=false,highGainReferenceTrial=false;int ac50IronOverride=0;int ironProfileOverride=0;double ironLeakageH=-1.,miniPrimary=0.;bool ironResistiveLoad=false,ironParasitics=false;double ac50SupplyFilterOverride=0.,ac50ChokeOverride=0.,ac50ChokeDCROverride=0.,ac50ScreenROverride=0.,ac50PiROverride=0.,ac50BiasOverride=0.;int supplyTrial=0;double supplyPeak=0.,mainsHz=50.,ac30FilterUF=32.;VelociraptorControls velociraptor;ReactiveLoad reactiveLoad=ReactiveLoad::Legacy;double kongBoostLevel=.5;VintageControls vintage;bool ppimv=false;double ppimvLevel=1.;double orangePresence=.5;bool marshallModern=false,modernDeep=false,modernPunchy=false;double modernNfb=.75,modernPresenceC=100e-9,modernResonanceC=4.7e-9,modernResonance=.3;bool nonlinearPowerGrid=true;bool kongTight=true;int kongSlope=0;bool eqShift=false;int kongSmooth=0;int midBoost=0;bool kongHybrid=false;bool kongLowHT=false,kongCrunch=false,kongTitan=false;double kongTrim=.67;int kongBright2=8;bool uniformMaster=false;unsigned powerTrial=0;int joseStageMode=2;bool stockGainPlus=false,stockV2Boost=false;int stockNfb=0;int stockHT=0;bool joseCoupledClip=false;bool joseAdd=false,marshallLow=false,ac50Modern=false,ac50Hundred=false,ac50ValveRect=false,ac50Paraphase=false;bool ac50CutEnabled=false;double ac50Cut=.5;AC50Controls ac50;bool vhtBuffered=true;bool vhtCathodyne=true;bool vhtReferenceNetwork=false;double vhtGain=32.;double ac30CathodeR=47.;double boutiquePrimary=4000.;bool pittHi=true,pittBoost=false,pittEdge=false,pittShift=false;bool disableFeedback=false;bool inverterOnly=false;bool powerOnly=false;bool benchResistive=false;bool benchDirect=false;bool eco=false;bool light=false;bool maxAccuracy=false;bool autoTube=true;bool linkPower=true; PowerModel power=PowerModel::BritishGold;double ac50Damping=.5,resonance=0.,presence=.5, gain=.5, master=.25, bass=.5, mid=.5, treble=.5; bool spongy=false,tubeRect=false; bool rect5V4=false; Tube tube=Tube::EL34; PreampModel preamp=PreampModel::BritishGold80s; JoseEra joseEra=JoseEra::Zener20; bool joseExtraStage=true; double joseGain2=.7; double volume=1.; bool josePostEQ=false; bool joseSAT=false; int brightMode=1; BritishGoldArchitecture joseArchitecture=BritishGoldArchitecture::Legacy; ColdBias joseBias=ColdBias::Native; CathodeBypass joseBypass=CathodeBypass::Native; ColdBias coldBias=ColdBias::Native; CathodeBypass coldBypass=CathodeBypass::Native; AmericanDiamondVoice rectoVoice=AmericanDiamondVoice::EarlyRed; AmericanWhiteModernVoice evhVoice=AmericanWhiteModernVoice::Blue;};
struct Triode {
 double cap=0, blocking=0;
 double process(double input,double dt,double supply,double cathodeR){
  // Solve static plate load line and self-bias approximation by bisection.
  auto solve=[&](double grid){double lo=0,hi=supply;for(int j=0;j<18;++j){double p=(lo+hi)*.5;double i=(supply-p)/100000.;double model=triodeCurrent(p-i*cathodeR,grid-i*cathodeR);if(model>i)hi=p;else lo=p;}return (lo+hi)*.5;};
  double grid=input-blocking;lp(std::max(0.,grid-1.)*.35,blocking,8,dt);
  double p=solve(grid);return p-lp(p,cap,12,dt);
 }
};
// Immutable factorised screen-loaded emission table. Effective overdrive U,
// available screen S, and loading coefficient K absorb grid, plate and tube parameters.
// Solve z + K*z*max(0,U+(z-S)/mu)^1.5 = S in normalized coordinates:
// r=z/S, w=U/(S/mu), k=K*(S/mu)^1.5.
struct LightEmissionTable {
 static constexpr int W=257,K=257;
 std::array<float,W*K> r{}; std::array<double,65537> axis{};
 LightEmissionTable(){for(size_t i=0;i<axis.size();++i)axis[i]=std::log1p(double(i)/1024.)*(K-1)/std::log(65.);for(int j=0;j<K;++j){double k=std::expm1(j*std::log(65.)/(K-1));for(int i=0;i<W;++i){double w=16.*i/(W-1),lo=0,hi=1;for(int n=0;n<28;++n){double x=(lo+hi)*.5,u=std::max(0.,w+x-1.);if(x+k*x*u*std::sqrt(u)>1)hi=x;else lo=x;}r[j*W+i]=float((lo+hi)*.5);}}}
 double axisCoordinate(double k)const{double p=k*1024.;int i=std::min(65535,int(p));return axis[i]+(axis[i+1]-axis[i])*(p-i);}
 double get(double w,double k)const{double x=w*(W-1)/16.,y=axisCoordinate(k);int i=std::min(W-2,int(x)),j=std::min(K-2,int(y));double f=x-i,g=y-j;return (1-g)*(r[j*W+i]*(1-f)+r[j*W+i+1]*f)+g*(r[(j+1)*W+i]*(1-f)+r[(j+1)*W+i+1]*f);}
};
inline const LightEmissionTable lightEmission{};
template<bool LightSolver> struct EngineImpl {
 static constexpr bool lightSolver=LightSolver;
 // Absolute voltage residual for the primary and same-sample feedback solves.
 double powerTolerance() const {
#ifdef UHG_ISOLATION
   if(auditToleranceOverride>0.)return auditToleranceOverride;
#endif
   return LightSolver&&!controls.eco&&!controls.maxAccuracy?1e-4:1e-5;
 }
#ifdef UHG_ISOLATION
 bool freezeCath=false,freezeScreen=false,freezeSupply=false,directGrid=false;
 unsigned long long auditFeedbackCalls=0,auditFeedbackExhausted=0; double maxMiss=0.,auditPiInput=0.,auditPreampVolts=0.,auditPiA=0.,auditPiB=0.;
 double auditToleranceOverride=0.,auditFeedbackResidual=0.;
 double testCath=10.,testScreen=310.,testSupply=320.,testGrid1=0.,testGrid2=0.,testPrimaryResidual=0.,testScreenResidual=0.;
#endif
 struct Prepared {double dt=0;PowerModel model=PowerModel::BritishGold;bool tubeRect=false,rect5V4=false,spongy=false,valid=false;double target=0;ReactiveLoad load=ReactiveLoad::Legacy;double speakerRe=0.,speakerG=0.,lossZ=0.,lossStep=0.;double invRatio,magStep,invFlux,capG,invG,coilG,invDen,indStep,rs,supplyStep,invSupplyR,screenAlpha,feedbackScale,reflectedZ,screenDrop,cathDen;PhaseInverterSpec ps;double cutA=0,cutDen=0,modernAlpha=0,outputAlpha=0;double presence=-1,modernGain=0,presenceR=0;Tube tube=Tube::EL34;bool tubeValid=false;TubeData tubeData{};double share=0,ref=0,u0=0,plateRef=0,plateSlopeDen=0,outputDen=0,magDen=0;}; Prepared coeff{};
 AuditAA auditInput,auditOutput; Circuit circuit; Controls controls; int oversampling=1; double fs=48000,dt=1./48000; Preamp preamp; VintagePreamp vintagePreamp; AC50Preamp ac50Preamp; EmeraldPreamp emeraldPreamp; PhaseInverter pi; double piSupplyNode=0., rectoPiInputCap=0., rectoFilterA=0., rectoFilterB=0.; GridCoupling grid1,grid2; double magI=0; PresenceNetwork presenceNet; double supply=450, screen=440,bias=-40, fb=0,fbLow=0,flux=0,leak=0,capV=0,indI=0,coilI=0, bassZ=0,trebleZ=0, prev=0,gridBlock=0; double sagCurrentSum=0, sagScreenSum=0; int sagCount=0; double debugPreamp=0; double outputDC=0; double screenEstimate1=440,screenEstimate2=440; double measuredPlate1=0,measuredPlate2=0,measuredScreen=0; double peakPlate=0,cathodeV=0,boutiqueCath2=0,cutState=0,modernState=0; Tube active=Tube::EL34; bool ready=false,activeTrialAC50Valve=false,activeTrialAC50Para=false,activeAC50Hundred=false,activeAC50Modern=false,activeRevF=false,activeChupa=false,activeChemistry=false; PowerModel activePower=PowerModel::BritishGold;int activeStockHT=0;bool activeVintage50=false;
 bool emeraldLinked()const{return controls.linkPower&&controls.preamp==PreampModel::Emerald;}
 bool diamondModern()const{return emeraldLinked()||controls.ac50Modern;}
 bool diamondHundred()const{return !emeraldLinked()&&controls.ac50Hundred;}
 PowerModel selectedPower() const {if(!controls.linkPower)return controls.power; switch(controls.preamp){case PreampModel::Emerald:return PowerModel::BritishDiamond50;case PreampModel::BritishDiamond:return controls.ac50.architecture>=3?PowerModel::Boutique:PowerModel::BritishDiamond50;case PreampModel::AmericanWhite:return PowerModel::AmericanWhite;case PreampModel::AmericanDiamond:return rectoModern(controls.rectoVoice)?PowerModel::AmericanDiamondModern:PowerModel::AmericanDiamondVintage;case PreampModel::AmericanTight:return PowerModel::AmericanTight;case PreampModel::AmericanWhiteModern:return PowerModel::AmericanWhiteModern;default:return PowerModel::BritishGold;}}

 bool chemistryVoice() const {return controls.preamp==PreampModel::BritishGold&&controls.joseArchitecture==BritishGoldArchitecture::Chemistry;}
 bool chemistryPower() const {return chemistryVoice()&&controls.linkPower&&selectedPower()==PowerModel::BritishGold;}
 bool miniModern() const {return selectedPower()==PowerModel::AmericanDiamondMini&&rectoModern(controls.rectoVoice);}
 bool chupaVoice() const {return controls.preamp==PreampModel::BritishGold&&controls.joseArchitecture==BritishGoldArchitecture::Godzilla&&controls.kongLowHT;}
 bool chupaPower() const {return chupaVoice()&&controls.linkPower&&selectedPower()==PowerModel::BritishGold;}
 static constexpr double chupaRatio=325./350.;
 void prepare(double rate){fs=rate;dt=1/(oversampling*fs);reset();}
 // Numerical guesses only. The transformer seed persists across samples.
 double previousPrimary=0.,previousFeedback=0.,feedbackSlope=-1.;
 bool previousFeedbackValid=false;
 SupplyNetwork<2> boutiquePiHT{};bool preparedBoutiqueSupply=false;SupplyTrialCoefficients trialSupplyCoeff{}; SupplyTrialState trialSupplyState{};
 TransformerCoreSpec trialCore{};TransformerCompanion trialMag{};double trialPrimaryV=0.,ironCapV=0.;TransformerParasitics trialParasitics{};int preparedParasitics=0;
 double preparedIronLeak=-1.;bool preparedIronResistive=false;int preparedSupplyTrial=-1;double preparedMains=0.,preparedFilter=0.;
 struct ScreenSeeds { double a=-1.,b=-1.,g1=0.,g2=0.,k1=0.,k2=0.; };
 void reset(){previousPrimary=previousFeedback=0.;trialSupplyState.reset();boutiquePiHT.reset();preparedBoutiqueSupply=false;preparedSupplyTrial=-1;preparedIronLeak=-1.;preparedIronResistive=false;trialPrimaryV=ironCapV=0.;preparedParasitics=0;feedbackSlope=-1.;previousFeedbackValid=false;auditInput={};auditOutput={};sagCurrentSum=sagScreenSum=0;sagCount=0;preamp={};vintagePreamp={};ac50Preamp={};emeraldPreamp={};paraReady=false;pi={};piSupplyNode=0.;rectoPiInputCap=rectoFilterA=rectoFilterB=0.;grid1={};grid2={};magI=0;presenceNet={};supply=circuit.B;screen=circuit.screen;fb=fbLow=flux=leak=capV=indI=coilI=bassZ=trebleZ=prev=gridBlock=peakPlate=0;active=controls.tube;outputDC=boutiqueCath2=cathodeV=cutState=modernState=0;ready=false;economyLow=economyHigh=economyCap=economyInd=economyCoil=lossI=economyLossI=0;}
 // Provisional EL84 local rail conditioning; native EL84 hosts remain unchanged.
 double el84PlateDrop(PowerModel m,Tube t,const Circuit& q) const {return t==Tube::EL84&&m!=PowerModel::BritishDiamond30&&m!=PowerModel::AmericanDiamondMini?std::max(0.,q.B-350.):0.;}
 double el84ScreenDrop(PowerModel m,Tube t,const Circuit& q) const {return t==Tube::EL84&&m!=PowerModel::BritishDiamond30&&m!=PowerModel::AmericanDiamondMini?std::max(0.,q.screen-330.):0.;}
 // Provisional native idle dissipation targets; validate against revision-specific bench data.
 double nativeBiasFraction(PowerModel m) const {switch(m){case PowerModel::AmericanWhite:return .35;case PowerModel::AmericanDiamondVintage:case PowerModel::AmericanDiamondModern:return .45;case PowerModel::AmericanTight:return .50;case PowerModel::AmericanWhiteModern:return .50;case PowerModel::AmericanDiamondMini:return .55;case PowerModel::BritishDiamond50:return .60;case PowerModel::AmericanGrey:return .55;default:return .60;}}
 double biasFor(TubeData t,double v,double s){double lo=-200,hi=0;double target=std::min(t.idle,.65*t.rating/std::max(1.,v));for(int i=0;i<32;++i){double m=(lo+hi)*.5;if(plate(t,v,m,s)>target)hi=m;else lo=m;}return (lo+hi)*.5;}
 double nativeFixedBias(PowerModel m,Tube chosen,TubeData t,const Circuit& q,double target){
  double lo=-200.,hi=0.;
  for(int i=0;i<32;++i){double vg=(lo+hi)*.5,ip=0.,is=0.,b=target;
   for(int j=0;j<40;++j){double vp=std::max(1.,b-el84PlateDrop(m,chosen,q));double bus=std::max(0.,b-(q.B-q.screen)-2*q.pairs*is*100-el84ScreenDrop(m,chosen,q));double sl=0.,sh=bus;
    for(int k=0;k<24;++k){double vs=(sl+sh)*.5;if(vs+q.screenR*screenCurrent(t,vp,vg,vs)>bus)sh=vs;else sl=vs;}
    double vs=(sl+sh)*.5;ip=.5*ip+.5*plate(t,vp,vg,vs);is=.5*is+.5*screenCurrent(t,vp,vg,vs);b=.5*b+.5*std::clamp(target-q.supplyR*(2*q.pairs*(ip+is)+.008),target*.45,target);
   }
   double watts=ip*std::max(1.,b-el84PlateDrop(m,chosen,q));// AC50 Mk III reference: 2.2 V across each 47 ohm cathode sense resistor (plate + screen current).
   const bool ac50EL34=m==PowerModel::BritishDiamond50&&chosen==Tube::EL34;
   // Modern is a proposed cooler fixed-bias variant of the same cathode-sense circuit.
   const double ac50SenseTarget=diamondModern()?1.8:2.2;
   if(ac50EL34?(ip+is>ac50SenseTarget/47.):(watts>nativeBiasFraction(m)*t.rating))hi=vg;else lo=vg;
  }return (lo+hi)*.5;
 }
 mutable bool railValid=false,railSpongy=false,railRect=false;
 mutable PreampModel railModel=PreampModel::BritishGold80s;
 mutable double railValue=0.;
 bool rectoSupplySelected() const {
 const auto p=resolveRecto(controls.preamp,controls.rectoVoice);
 #ifdef UHG_LEGACY_RECTO_SUPPLY
 return false;
#else
 return isRecto(p);
#endif
 }
 bool stockVoice() const {return controls.preamp==PreampModel::BritishGold80s||(controls.preamp==PreampModel::BritishGold&&(controls.joseArchitecture==BritishGoldArchitecture::BritishGold80s||controls.joseArchitecture==BritishGoldArchitecture::Jose));}
 double stockB() const {return controls.stockHT==2?380.:470.;}
 double stockPreampCurrent() const {if(controls.vintage.enabled)return vintagePreamp.current+vintagePreamp.driver.current+vintagePreamp.tri[0].current+vintagePreamp.tri[1].current;return preamp.godzillaFollowerCurrent+preamp.stages[0].lastCurrent+preamp.stages[1].lastCurrent+preamp.stages[2].lastCurrent+((controls.preamp==PreampModel::BritishGold&&controls.joseArchitecture==BritishGoldArchitecture::Jose&&controls.joseAdd)?preamp.stages[3].lastCurrent:0.);}
 double preampSupply() const {
 // OS/072 post-choke upstream HT; AC50Preamp solves downstream RC branches.
 // Applies independently of linked power selection, including preamp-only and mixed-rate paths.
 if(controls.preamp==PreampModel::Emerald)return 450.;
 if(controls.preamp==PreampModel::BritishDiamond)return controls.ac50.architecture>=3?(controls.ac50.architecture==3?400.:430.):460.;
 if(stockVoice()&&controls.stockHT!=0){
  if(controls.linkPower&&selectedPower()==PowerModel::BritishGold&&activeStockHT==controls.stockHT&&piSupplyNode>0.)return piSupplyNode;
  return std::max(50.,(stockB()-10.)*(controls.spongy?.85:1.)-(controls.tubeRect?20.:0.)-10000.*(.002+stockPreampCurrent()));
 }
 if(controls.preamp==PreampModel::BritishGold80s||(controls.preamp==PreampModel::BritishGold&&(controls.joseArchitecture==BritishGoldArchitecture::BritishGold80s||controls.joseArchitecture==BritishGoldArchitecture::Jose||controls.joseArchitecture==BritishGoldArchitecture::Godzilla||controls.joseArchitecture==BritishGoldArchitecture::Velociraptor||controls.joseArchitecture==BritishGoldArchitecture::Chemistry))){
  if(chemistryVoice()){if(chemistryPower()&&piSupplyNode>0.)return piSupplyNode;return powerCircuit(PowerModel::BritishGold).B*.84*(360./350.)+(22000.-13300.)*.002;}
  if(!chupaVoice())return piSupplyNode>0.?piSupplyNode:powerCircuit(PowerModel::BritishGold).B*.84;
  // Preamp-only and mixed-rate handoff use nominal PI rail; connected single-engine path uses live lower HT.
  if(chupaPower()&&piSupplyNode>0.)return piSupplyNode;
  // 325/350 secondary ratio, plus the smaller PI feed drop (2x5k1 vs model's 22k); 2mA nominal PI load.
  return powerCircuit(PowerModel::BritishGold).B*.84*chupaRatio+(22000.-10200.)*.002;
 }
 if(rectoSupplySelected()){
 const auto q=powerCircuit(PowerModel::AmericanDiamondVintage);
 const bool later=resolveRecto(controls.preamp,controls.rectoVoice)==PreampModel::AmericanDiamondMulti;
 return (later?471.:q.screen)*(controls.spongy?.85:1.)-(controls.tubeRect?20.:0.);
 }
 if(railValid&&railModel==controls.preamp&&railSpongy==controls.spongy&&railRect==controls.tubeRect)return railValue;
 // Independent nominal preamp rail; preserve native family voltage anchors.
 PowerModel native=PowerModel::BritishGold;
 switch(controls.preamp){
 case PreampModel::BritishDiamond:native=PowerModel::BritishDiamond50;break;
 case PreampModel::AmericanWhite:native=PowerModel::AmericanWhite;break;
 case PreampModel::AmericanDiamondOrange:case PreampModel::AmericanDiamondRed:case PreampModel::AmericanDiamondMulti:case PreampModel::AmericanDiamond:native=PowerModel::AmericanDiamondVintage;break;
 case PreampModel::AmericanTight:native=PowerModel::AmericanTight;break;
 case PreampModel::AmericanWhiteModernBlue:case PreampModel::AmericanWhiteModernRed:case PreampModel::AmericanWhiteModern:native=PowerModel::AmericanWhiteModern;break;
 default:break;
 }
 railModel=controls.preamp;railSpongy=controls.spongy;railRect=controls.tubeRect;railValid=true;
 return railValue=(powerCircuit(native).B*(controls.spongy?.85:1.)-(controls.tubeRect?20.:0.))*(isRecto(controls.preamp)?.90:.65);
 }

 // Experimental profiles only; retain native 20 H branch when disabled.
 int ironProfileId(PowerModel m) const {
  if(controls.ironProfileOverride>0)return controls.ironProfileOverride;
  if(m==PowerModel::Boutique&&controls.boutiqueReferenceTrial)return 4;
  if(controls.highGainReferenceTrial){
   if(m==PowerModel::AmericanTight)return 3; // Shared Partridge-inspired high-headroom profile
   if((m==PowerModel::BritishGold&&!activeVintage50)||m==PowerModel::AmericanDiamondModern)return 5;
   if(m==PowerModel::AmericanWhite||m==PowerModel::AmericanWhiteModern||m==PowerModel::AmericanGrey)return 7;
  }
  return 0;
 }
 TransformerCoreSpec transformerProfile(PowerModel m) const {
  // Supplied initial/peak inductances; transition and saturation knee are exploratory.
  switch(ironProfileId(m)){
   case 1:return {22.,.9,.30,45.,.06}; // AC50
   case 2:return {20.,.85,.30,42.,.04}; // Dagnall
   case 3:return {50.,1.5,.16,150.,.03}; // large Partridge-inspired
   case 4:return {32.,1.1,.23,65.,.05}; // DC30
   case 5:return {9.73899610545215,.85,.30,42.,.015}; // Hammond measurement anchor; driven curve provisional
   case 6:return {15.91,1.1,.24,50.,.025}; // SLO replacement initial estimate (test conditions unknown)
   case 7:return {18.5,1.1,.24,50.,.025};
   case 8:return {28.,1.10,.25,55.,.08}; // Mini 7k: moderate high-turn iron, unmeasured
   case 9:return {40.,1.25,.20,70.,.08}; // Mini 7k: higher-headroom sensitivity
   case 10:return {18.,.70,.22,32.,.06}; // AC30 smoother knee candidate
   case 11:return {20.,.82,.20,36.,.06}; // AC30 higher-headroom sensitivity // user's SLO-style target, not measured
  }
  switch(m){
   case PowerModel::BritishGold:return activeVintage50?TransformerCoreSpec{16.,.65,.32}:TransformerCoreSpec{20.,.85,.3};
   case PowerModel::BritishDiamond30:return {14.,.48,.42};
   case PowerModel::Boutique:return {24.,.72,.24};
   case PowerModel::BritishDiamond50:
    if(activeAC50Hundred)return {27.,1.1,.25};
    if(controls.ac50IronOverride==1)return {18.,.68,.35};
    if(controls.ac50IronOverride==2)return {20.,.75,.32};
    if(controls.ac50IronOverride==3)return {22.,.82,.30};
    if(controls.ac50IronOverride==4)return {28.,1.05,.23};
    if(controls.ac50IronOverride==5)return {32.,1.20,.22};
    if(controls.ac50IronOverride==6)return {60.,1.20,.22};
    if(controls.ac50IronOverride==7)return {120.,1.20,.22};
    if(controls.ac50IronOverride==8)return {200.,1.20,.22};
    if(activeAC50Modern)return {22.,.82,.3};
    if(controls.ac50ValveRect)return {16.,.60,.38}; // Mk II
    if(controls.ac50Paraphase)return {18.,.68,.35}; // Mk III
    return {20.,.75,.32}; // Mk IV
   case PowerModel::AmericanDiamondMini:return {19.,.58,.32};
   default:return {32.,1.2,.22};
  }
 }
 SupplyTrialSpec supplyProfile(PowerModel m,const Circuit& q) const {
  switch(m){
   case PowerModel::BritishGold:return {q.reservoir,50e-6,controls.vintage.enabled?3.:5.,100.,true};
   case PowerModel::AmericanWhite:return {q.reservoir,100e-6,0.,400.,true};
   case PowerModel::AmericanDiamondVintage:case PowerModel::AmericanDiamondModern:return {q.reservoir,30e-6,3.,100.,true};
   case PowerModel::AmericanWhiteModern:return {q.reservoir,100e-6,0.,400.,true}; // no choke; resistor/cap provisional
   case PowerModel::AmericanGrey:return {q.reservoir,100e-6,10.,100.,true};
   case PowerModel::BritishDiamond30:{const double cap=std::clamp(controls.ac30FilterUF,22.,44.)*1e-6;return {cap,cap,15.,500.,true};}
   case PowerModel::BritishDiamond50:return {controls.ac50SupplyFilterOverride>0.?controls.ac50SupplyFilterOverride*1e-6:q.reservoir,controls.ac50SupplyFilterOverride>0.?controls.ac50SupplyFilterOverride*1e-6:activeAC50Hundred?50e-6:32e-6,controls.ac50ChokeOverride>0.?controls.ac50ChokeOverride:activeAC50Hundred?5.:10.,controls.ac50ChokeDCROverride>0.?controls.ac50ChokeDCROverride:activeAC50Hundred?100.:220.,true};
   case PowerModel::Boutique:
    // Stray Cat 2019: 33uF at OT CT; rectifier switch selects extra 100uF on silicon leg.
    // Choke value not specified in layout; 36H/450R from related Hot Cat schematic.
    return {controls.boutiqueReferenceTrial?(controls.tubeRect?33e-6:133e-6):100e-6,33e-6,36.,450.,true};
   // Native screen topologies not established: preserve existing conditioning.
   case PowerModel::AmericanTight:return {q.reservoir,100e-6,0.,100.,false};
   case PowerModel::AmericanDiamondMini:return {q.reservoir,47e-6,0.,2200.,false};
  }return {q.reservoir,50e-6,0.,100.,false};
 }
 bool trialSupplyActive()const{return controls.supplyTrial>0&&!controls.eco&&!controls.inverterOnly;}
 bool trialIronActive()const{return controls.transformerTrial&&!controls.eco&&!controls.inverterOnly;}
 void finishTrialPower(PowerModel m,const Circuit& q,double target){
  if(trialIronActive()){flux=trialMag.nextFlux(trialPrimaryV);ironCapV=trialPrimaryV;magI=magnetizingCurrent(trialCore,flux);}
  if(trialSupplyActive()){
   const double downstream=measuredScreen+.008;
   advanceSupplyTrial(trialSupplyCoeff,trialSupplyState,controls.supplyPeak>0.?controls.supplyPeak:m==PowerModel::Boutique&&controls.boutiqueReferenceTrial?325.*1.4142135623730951:1.08*target,
                      (measuredPlate1+measuredPlate2)*q.pairs,downstream,supply,screen);
   if(!trialSupplyCoeff.physical)screen+=coeff.screenAlpha*(clamp(supply-coeff.screenDrop-measuredScreen*100,30.,supply)-screen);
  }
 }
 double step(double x, bool externalPreamp=false, bool handoffOnly=false){const KorenScope quality(!controls.maxAccuracy,LightSolver||controls.eco,LightSolver&&!controls.eco);realtimeOptTrial=15u;stageOptTrial=7u;topologyOptTrial=controls.maxAccuracy?7u:15u;auto m=selectedPower();const bool chupa=chupaPower(),chemistry=chemistryPower();const int stockHT=(stockVoice()&&controls.linkPower&&m==PowerModel::BritishGold)?controls.stockHT:0;const bool hundred=m==PowerModel::BritishDiamond50&&diamondHundred();const bool modern=m==PowerModel::BritishDiamond50&&diamondModern();const bool revF=(m==PowerModel::AmericanDiamondVintage||m==PowerModel::AmericanDiamondModern)&&controls.preamp==PreampModel::AmericanDiamond&&resolveRecto(controls.preamp,controls.rectoVoice)!=PreampModel::AmericanDiamondMulti;const bool vintage50=controls.vintage.enabled&&controls.linkPower&&m==PowerModel::BritishGold&&controls.vintage.fifty;const bool trialClassicChanged=controls.supplyTrial>0&&m==PowerModel::BritishDiamond50&&(controls.ac50ValveRect!=activeTrialAC50Valve||controls.ac50Paraphase!=activeTrialAC50Para);if(trialClassicChanged||vintage50!=activeVintage50||m!=activePower||hundred!=activeAC50Hundred||modern!=activeAC50Modern||revF!=activeRevF||chupa!=activeChupa||chemistry!=activeChemistry||stockHT!=activeStockHT){circuit=powerCircuit(m);activeVintage50=vintage50;if(vintage50){circuit.pairs=1;circuit.primary=3400.;circuit.supplyR=130.;}activeStockHT=stockHT;if(stockHT){circuit.B=stockB();circuit.screen=circuit.B-10.;}activeChemistry=chemistry;if(chemistry){circuit.B*=360./350.;circuit.screen*=360./350.;} /* Same Godzilla output stage, Molecular 100W secondary reference. */ if(chupa){circuit.B*=chupaRatio;circuit.screen*=chupaRatio;}activeChupa=chupa;if(revF){circuit.primary=2000.;circuit.feedbackTap=8.;}activeRevF=revF;if(m==PowerModel::BritishDiamond50&&!modern&&!hundred){circuit.B=470.;circuit.screen=450.;circuit.primary=3500.;circuit.reservoir=32e-6;circuit.screenR=100.;}if(hundred){circuit.pairs=2;circuit.primary=1700.;circuit.reservoir=100e-6;circuit.supplyR=32.5;}activePower=m;activeAC50Hundred=hundred;activeAC50Modern=modern;activeTrialAC50Valve=controls.ac50ValveRect;activeTrialAC50Para=controls.ac50Paraphase;reset();coeff.valid=false;}auto &q=circuit;if(m==PowerModel::BritishDiamond50&&controls.ac50ScreenROverride>0.)q.screenR=controls.ac50ScreenROverride;if(m==PowerModel::Boutique)q.primary=controls.boutiquePrimary;
 if((m==PowerModel::AmericanDiamondVintage||m==PowerModel::AmericanDiamondModern)&&(controls.powerTrial&512)){q.B=475.;q.screen=471.;}
 const double miniLoad=controls.miniPrimary>0.?controls.miniPrimary:8000.;
 const bool miniLoadChanged=m==PowerModel::AmericanDiamondMini&&q.primary!=miniLoad;
 if(miniLoadChanged)q.primary=miniLoad;
 const bool modelChanged=!coeff.valid||coeff.model!=m||miniLoadChanged;
 const bool rateChanged=!coeff.valid||coeff.dt!=dt;
 const bool boutiqueIron=trialIronActive()&&m==PowerModel::Boutique&&controls.boutiqueReferenceTrial;
 const int nativeTrialProfile=ironProfileId(m);
 const bool highGainIron=trialIronActive()&&controls.highGainReferenceTrial&&(nativeTrialProfile==3||nativeTrialProfile==5||nativeTrialProfile==6||nativeTrialProfile==7);
 const double trialLeak=trialIronActive()&&controls.ironLeakageH>=0.?controls.ironLeakageH:boutiqueIron?.012:highGainIron?(nativeTrialProfile==3?.0065:nativeTrialProfile==5?.00797:.006):q.leakage;
 const bool trialResistive=trialIronActive()&&controls.ironResistiveLoad;
 const int parasiticId=trialIronActive()&&(controls.ironParasitics||boutiqueIron||highGainIron)?nativeTrialProfile:0;
 const bool ironLoadChanged=preparedIronLeak!=trialLeak||preparedIronResistive!=trialResistive||preparedParasitics!=parasiticId;
 const bool loadChanged=coeff.load!=controls.reactiveLoad||ironLoadChanged;
 if(ironLoadChanged){preparedIronLeak=trialLeak;preparedIronResistive=trialResistive;preparedParasitics=parasiticId;trialParasitics=transformerParasitics(parasiticId);}
 if(loadChanged){capV=indI=coilI=lossI=economyCap=economyInd=economyCoil=economyLossI=0.;coeff.load=controls.reactiveLoad;}
 const bool valveRect=controls.tubeRect||(m==PowerModel::BritishDiamond50&&controls.ac50ValveRect&&!diamondModern()&&!diamondHundred());
 const bool softer=valveRect&&controls.rect5V4&&(m==PowerModel::BritishGold||m==PowerModel::Boutique||m==PowerModel::BritishDiamond30||(m==PowerModel::BritishDiamond50&&controls.ac50ValveRect&&!diamondModern()&&!diamondHundred()));
 const bool rectChanged=!coeff.valid||coeff.tubeRect!=valveRect||coeff.rect5V4!=softer;
 const bool supplyChanged=modelChanged||rectChanged||coeff.spongy!=controls.spongy;
 if(modelChanged){
 coeff.invRatio=std::sqrt(q.load/q.primary);coeff.invFlux=1/q.fluxLimit;coeff.rs=q.load*.12;
 coeff.outputDen=std::sqrt(2.*q.load*100.);coeff.screenDrop=q.B-q.screen;coeff.ps=inverterSpec(m);coeff.feedbackScale=std::sqrt(q.feedbackTap/q.load);
 }
 if(modelChanged||rateChanged||loadChanged){
 coeff.rs=parasiticId?trialParasitics.secondaryR:q.load*.12;
 coeff.magStep=dt/q.transformerL;coeff.magDen=1+100*coeff.magStep;
 constexpr double Lm=.018,omega=6.283185307*95.;
 coeff.capG=1/(omega*omega*Lm*dt);coeff.indStep=dt/Lm;
 coeff.invG=1/(1/(q.load*5.45)+coeff.indStep+coeff.capG);
 coeff.coilG=(.0005+trialLeak*q.load/q.primary)/dt;
 coeff.speakerRe=q.load*.8;coeff.speakerG=.0005/dt;coeff.lossZ=coeff.lossStep=0.;
 if(coeff.load!=ReactiveLoad::Legacy){
  const auto sp=speakerLoadSpec(coeff.load,q.load);const double w=6.283185307*sp.fs;
  coeff.speakerRe=sp.re;coeff.speakerG=sp.le/dt;coeff.capG=1/(w*w*sp.lm*dt);coeff.indStep=dt/sp.lm;
  coeff.invG=1/(1/sp.rm+coeff.indStep+coeff.capG);
  const double k=sp.lossL/dt;coeff.lossZ=sp.lossR*k/(sp.lossR+k);coeff.lossStep=dt/sp.lossL;
  coeff.coilG=(sp.le+trialLeak*q.load/q.primary)/dt;
 }
 if(trialResistive){
  coeff.speakerRe=q.load;coeff.speakerG=0.;
  coeff.coilG=trialLeak*q.load/q.primary/dt;
  coeff.capG=coeff.indStep=coeff.invG=coeff.lossZ=coeff.lossStep=0.;
 }
 coeff.invDen=1/(coeff.speakerRe+coeff.rs+coeff.coilG+coeff.invG+coeff.lossZ);
 coeff.reflectedZ=1/(coeff.invDen*coeff.invRatio*coeff.invRatio);
 coeff.supplyStep=dt/q.reservoir;
 }
 if(rateChanged){coeff.screenAlpha=-std::expm1(-6.283185307*35*dt);coeff.cutA=dt/4.7e-9;coeff.modernAlpha=1-std::exp(-6.283185307*2200*dt);coeff.outputAlpha=1-std::exp(-6.283185307*8.*(1./fs));}
 if(modelChanged||rectChanged)coeff.invSupplyR=1/(q.supplyR+(softer?125:valveRect?65:0));
 if(supplyChanged)coeff.target=q.B*(controls.spongy?.85:1.)-(softer?27:valveRect?20:0);
 if(modelChanged||rateChanged||coeff.presence!=controls.presence){coeff.presence=controls.presence;const double pr=1-clamp(controls.presence,0.,1.);coeff.presenceR=q.presenceR*pr;coeff.cutDen=1000.+250000.*(1-controls.presence)+100000.+coeff.cutA;coeff.modernGain=.65*(1-controls.presence);}
 if(trialSupplyActive()&&(modelChanged||rateChanged||rectChanged||preparedSupplyTrial!=controls.supplyTrial||preparedMains!=controls.mainsHz||preparedFilter!=controls.ac30FilterUF||preparedBoutiqueSupply!=controls.boutiqueReferenceTrial)){
  auto spec=supplyProfile(m,q);
  trialSupplyCoeff.prepare(spec,dt,1./(4.*coeff.invSupplyR),std::clamp(controls.mainsHz,45.,65.),controls.supplyTrial>=2);
  preparedSupplyTrial=controls.supplyTrial;preparedMains=controls.mainsHz;preparedFilter=controls.ac30FilterUF;preparedBoutiqueSupply=controls.boutiqueReferenceTrial;
 }
 coeff.valid=true;coeff.dt=dt;coeff.model=m;coeff.tubeRect=valveRect;coeff.rect5V4=softer;coeff.spongy=controls.spongy;
 auto chosen=controls.autoTube?(m==PowerModel::AmericanWhiteModern&&controls.evhVoice==AmericanWhiteModernVoice::EL34Blue?Tube::EL34:nativeTube(m)):controls.tube;
 if(!coeff.tubeValid||coeff.tube!=chosen){coeff.tubeValid=true;coeff.tube=chosen;coeff.tubeData=data(chosen);const auto& t=coeff.tubeData;coeff.share=t.is/t.ia;coeff.ref=1+2*valveExp.get(t.va/t.knee);coeff.u0=1.5*t.ia/t.gm;coeff.plateRef=1-valveExp.get(t.va/t.knee);coeff.plateSlopeDen=t.rp*t.ia;}
 const auto& t=coeff.tubeData;auto ps=coeff.ps;if(m==PowerModel::BritishGold&&(controls.marshallModern||activeChemistry)&&controls.modernPunchy){ps.coupling=47e-9;ps.gridStop=4700.;}if(m==PowerModel::AmericanTight&&controls.vhtReferenceNetwork){ps.coupling=47e-9;ps.gridLeak=100000.;}bool cathodeBias=m==PowerModel::BritishDiamond30||m==PowerModel::Boutique;double target=coeff.target;if(!ready||active!=chosen){auto biasData=t;if(m==PowerModel::AmericanTight&&chosen==Tube::EL34)biasData.idle=.035;bias=cathodeBias?biasFor(biasData,std::max(1.,target-el84PlateDrop(m,chosen,q)),std::max(1.,q.screen*target/q.B-el84ScreenDrop(m,chosen,q))):nativeFixedBias(m,chosen,t,q,target);if((m==PowerModel::AmericanDiamondVintage||m==PowerModel::AmericanDiamondModern)&&(controls.powerTrial&256)&&(chosen==Tube::L6||chosen==Tube::EL34))bias=(chosen==Tube::L6?-51.:-39.)*((controls.powerTrial&1024)&&controls.spongy?.85:1.);if(m==PowerModel::BritishDiamond50&&controls.ac50BiasOverride<0.&&!cathodeBias)bias=controls.ac50BiasOverride;cathodeV=cathodeBias?-bias:0;boutiqueCath2=cathodeV;grid1.charge=cathodeBias?0:-bias;grid2.charge=grid1.charge;active=chosen;ready=true;}
 // 0 dBu = .775 Vrms; -14 dBFS sine = .1995 peak.
 double v=externalPreamp?x:x*5.493063; if(!externalPreamp&&!controls.powerOnly&&!controls.inverterOnly)v=auditInput.run(v,dt,aaInputFc());
 if(!externalPreamp&&!controls.powerOnly&&!controls.inverterOnly){
 preamp.velociraptor=controls.velociraptor;preamp.kongBoostLevel=controls.kongBoostLevel;preamp.kongSlope=controls.kongSlope;preamp.eqShift=controls.eqShift;preamp.kongSmooth=controls.kongSmooth;preamp.kongLowHT=controls.kongLowHT;preamp.kongCrunch=controls.kongCrunch;preamp.kongTitan=controls.kongTitan;
 v=controls.preamp==PreampModel::Emerald?emeraldPreamp.process(v,preampSupply(),dt,controls.gain,controls.bass,controls.mid,controls.treble,controls.master,controls.emeraldVoice):controls.vintage.enabled?vintagePreamp.process(v,preampSupply(),dt,controls.gain,controls.joseGain2,controls.bass,controls.mid,controls.treble,controls.master,controls.vintage,controls.midBoost):controls.preamp==PreampModel::BritishDiamond?ac50Preamp.process(v,preampSupply(),dt,controls.gain,controls.joseGain2,controls.bass,controls.treble,ac50MasterControls(),false,((controls.eco||LightSolver)?(controls.ac50.architecture==0?12:controls.ac50.architecture==1?6:20):(controls.ac50.architecture==0?13:controls.ac50.architecture==1?7:22)),controls.midBoost):preamp.process(v,preampSupply(),dt,controls.preamp,controls.gain,controls.bass,controls.mid,controls.treble,controls.joseEra,controls.joseExtraStage,controls.joseGain2,controls.joseArchitecture,controls.preamp==PreampModel::BritishGold?controls.joseBias:controls.coldBias,controls.preamp==PreampModel::BritishGold?controls.joseBypass:controls.coldBypass,controls.rectoVoice,controls.evhVoice,false,controls.joseSAT?1.:controls.volume,controls.joseArchitecture==BritishGoldArchitecture::Jose,controls.brightMode,controls.presence,controls.pittHi,controls.pittBoost,controls.pittEdge,controls.pittShift,controls.joseAdd,controls.marshallLow,controls.joseStageMode,controls.benchDirect?-1.:smoothMaster(controls.master),controls.kongTight,((controls.eco||LightSolver)?190:223),controls.kongTrim,controls.kongBright2,(controls.preamp==PreampModel::AmericanDiamond&&(selectedPower()==PowerModel::AmericanDiamondMini?(miniModern()||rectoRaw(controls.rectoVoice)):(controls.rectoVoice==AmericanDiamondVoice::EarlyRed||controls.rectoVoice==AmericanDiamondVoice::EarlyRedVintage||((controls.rectoVoice!=AmericanDiamondVoice::EarlyOrange&&controls.rectoVoice!=AmericanDiamondVoice::EarlyOrangeModern)&&(selectedPower()==PowerModel::AmericanDiamondModern||(controls.linkPower&&rectoRaw(controls.rectoVoice)))))))?1:0,controls.stockGainPlus,controls.stockV2Boost,controls.joseCoupledClip,controls.midBoost,controls.kongHybrid);
 if(controls.preamp!=PreampModel::BritishGold&&controls.preamp!=PreampModel::Emerald)v*=controls.volume;
   if(!controls.benchDirect&&!integratedMaster())v*=nativePreampMaster();
 v=auditOutput.run(v,dt,aaStageFc());}else if(!externalPreamp&&!controls.benchDirect)v*=smoothMaster(controls.master);
 if(handoffOnly)return v;
 

#ifdef UHG_ISOLATION
 auditPreampVolts=v;
#endif
 if(m==PowerModel::BritishDiamond50&&diamondModern())v*=0.7943282347242815; // -2 dB input pad before PI
 // Rectifier PI input: AC-equivalent 20 nF coupling into 1 M grid return.
 // Provisional three-channel reference; source impedance and bootstrap loading not yet resolved.
 // Advance once per sample, outside feedback solver replay. Trial bit 16 restores legacy direct input.
 if((m==PowerModel::AmericanDiamondVintage||m==PowerModel::AmericanDiamondModern)&&!(controls.powerTrial&16)){
  rectoPiInputCap+=dt/(1e6*20e-9+dt)*(v-rectoPiInputCap);
  v-=rectoPiInputCap;
 }

#ifdef UHG_ISOLATION
 auditPiInput=v;
#endif
 debugPreamp=std::isfinite(v)?std::clamp(v/30.,-1.,1.):0.;
 // KT88 retains the linear Economy path until it has a coupled current law.
 const bool fastPair=useEconomyPair(t);
 // Economy remains on its separately approved, cheaper feedback path.
 const bool predictFeedback=controls.feedbackPredictor&&!controls.eco;
 if(!predictFeedback){previousFeedbackValid=false;feedbackSlope=-1.;}
 if(!fastPair&&controls.eco&&!controls.benchDirect&&!controls.inverterOnly)return economyClosedLoop(v,m,q,ps);
 if(trialIronActive()){trialCore=transformerProfile(m);trialMag=transformerCompanion(trialCore,flux,dt,parasiticId?0.:100.);}
 const bool closed=!controls.disableFeedback&&!controls.inverterOnly&&m!=PowerModel::AmericanDiamondModern&&!miniModern()&&m!=PowerModel::BritishDiamond30&&m!=PowerModel::Boutique&&!(m==PowerModel::BritishDiamond50&&!diamondModern());
 if(!closed){previousFeedbackValid=false;feedbackSlope=-1.;const double y=detailedTrial(v,m,q,t,ps,cathodeBias,target,0.,t.coupledPowerLaw?&previousPrimary:nullptr);finishTrialPower(m,q,target);return y;}
 // Preserve the stable same-sample feedback solver for all detailed modes.
 // Same implicit bracketed feedback algorithm as Economy; replay physical state.
 const auto oldPI=pi;const double oldFA=rectoFilterA,oldFB=rectoFilterB;const auto oldPresence=presenceNet;const auto oldGrid1=grid1,oldGrid2=grid2;
 const double oldPiSupplyNode=piSupplyNode,oldSupply=supply,oldScreen=screen,oldCath=cathodeV,oldMag=magI,oldFlux=flux,oldCap=capV,oldInd=indI,oldCoil=coilI,oldLoss=lossI,oldPeak=peakPlate,oldCut=cutState,oldModern=modernState;
 ScreenSeeds screens; // Only shared by replays of this sample.
 auto trial=[&](double terminal){
#ifdef UHG_ISOLATION
 ++auditFeedbackCalls;
#endif
 pi=oldPI;rectoFilterA=oldFA;rectoFilterB=oldFB;piSupplyNode=oldPiSupplyNode;presenceNet=oldPresence;grid1=oldGrid1;grid2=oldGrid2;supply=oldSupply;screen=oldScreen;cathodeV=oldCath;magI=oldMag;flux=oldFlux;capV=oldCap;indI=oldInd;coilI=oldCoil;lossI=oldLoss;peakPlate=oldPeak;cutState=oldCut;modernState=oldModern;return detailedTrial(v,m,q,t,ps,cathodeBias,target,terminal,t.coupledPowerLaw?&previousPrimary:nullptr,&screens);};
 double lo=-4096.,hi=4096.,estimate=std::clamp(fb,lo,hi),fl=0.,fh=0.;bool haveL=false,haveH=false;
 // Predict only an initial root guess and first correction; never change the physical state,
 // circuit, bracket, or accuracy acceptance criteria.
 const double lastFeedback=fb;
 if(predictFeedback&&previousFeedbackValid)
  estimate=std::clamp(fb+std::clamp(fb-previousFeedback,-64.,64.),lo,hi);
 double powerPrevEstimate=0.,powerPrevF=0.;
 double bestEstimate=estimate,bestResidual=std::numeric_limits<double>::infinity();
 auto remember=[&](){
  if(predictFeedback){previousFeedback=lastFeedback;previousFeedbackValid=true;}
 };
 // Extra guarded iterations are reserved for rare difficult predicted roots.
 // Regular samples still terminate at the original accuracy tolerance.
 for(int k=0;k<(fastPair?48:(predictFeedback?40:32));++k){double y=trial(estimate);double f=fb-estimate;
  if(predictFeedback&&std::abs(f)<bestResidual){bestResidual=std::abs(f);bestEstimate=estimate;}
  if(k>0&&estimate!=powerPrevEstimate&&predictFeedback){
   const double slope=(f-powerPrevF)/(estimate-powerPrevEstimate);
   if(std::isfinite(slope)&&slope<-.1&&slope>-100.)feedbackSlope=slope;
  }
  if(std::abs(f)<((controls.powerTrial&2048)?1e-2:(fastPair?1e-4:powerTolerance()))){
#ifdef UHG_ISOLATION
   auditFeedbackResidual=std::abs(f);
#endif
   remember();finishTrialPower(m,q,target);return y;}if(f>0){lo=estimate;fl=f;haveL=true;}else{hi=estimate;fh=f;haveH=true;}double next=haveL&&haveH?lo+(hi-lo)*fl/(fl-fh):std::clamp(estimate+f*.25,lo,hi);
  if(predictFeedback&&k==0){
   const double candidate=estimate-f/feedbackSlope;
   if(candidate>lo&&candidate<hi&&std::abs(candidate-estimate)<=4.*std::max(std::abs(f),.001))next=candidate;
  }
  // Coupled power law: use the two most recent same-sample residuals to
  // extrapolate a feedback root even before both bracket signs are found.
  if(t.coupledPowerLaw&&k>0&&f!=powerPrevF){double sec=estimate-f*(estimate-powerPrevEstimate)/(f-powerPrevF);if(sec>lo&&sec<hi&&std::abs(sec-estimate)<=4.*std::max(std::abs(f),.001))next=sec;}
  // Avoid jumping to the midpoint of an unbounded side. Bisect slow Economy solves.
  if((fastPair&&k>=12&&haveL&&haveH)||(k%4==3&&(!fastPair||(haveL&&haveH)))||!(next>lo&&next<hi))next=(lo+hi)*.5;
  powerPrevEstimate=estimate;powerPrevF=f;estimate=next;}
#ifdef UHG_ISOLATION
 ++auditFeedbackExhausted;
#endif
 // On numerical exhaustion, prefer the best observed residual, not an
 // untested extrapolation. Evaluate once to commit the matching physical state.
 if(predictFeedback)estimate=bestEstimate;
 const auto fallback=trial(estimate);
 previousFeedbackValid=false;feedbackSlope=-1.;
#ifdef UHG_ISOLATION
 auditFeedbackResidual=std::abs(fb-estimate);maxMiss=std::max(maxMiss,auditFeedbackResidual);
#endif
 finishTrialPower(m,q,target);return fallback;
 }
 // Provisional AC-equivalent 12AT7 follower: finite swing and source impedance.
 // Bias supply and exact driver load line require revision-specific schematic validation.
 double piRail(PowerModel m) {
  // Stray Cat: screen HT -> 22k/22uF G -> 22k/22uF M (PI).
  // First node's preamp loading not coupled across split engines; retain existing
  // lumped downstream supply load, rather than invent a preamp-current source.
  if(m==PowerModel::Boutique&&controls.boutiqueReferenceTrial&&trialSupplyActive()&&trialSupplyCoeff.physical){
   const double i=pi.initialized?std::max(0.,pi.tailEstimate/coeff.ps.tail):.002;
   boutiquePiHT.advance(screen,dt,{22000.,22000.},{22e-6,22e-6},{0.,i});
   piSupplyNode=std::max(1.,boutiquePiHT.voltage[1]);return piSupplyNode;
  }

  if((m==PowerModel::AmericanDiamondVintage||m==PowerModel::AmericanDiamondModern)&&rectoSupplySelected()&&preamp.rectoPiRail>0.&&!controls.powerOnly&&!controls.inverterOnly){piSupplyNode=preamp.rectoPiRail;return piSupplyNode;}
  if(controls.powerTrial&32768)return m==PowerModel::AmericanTight&&controls.vhtBuffered?375.*supply/500.:supply*.72;
  // PI supply branch: upstream HT, series dropper and local reservoir.
  // AC30 OS/065 reference; AC50 provisional earlier circuit.
  // Remaining networks are engineering starting points, not factory-verified.
  double r=22000.,cap=22e-6;
  switch(m){
   case PowerModel::BritishGold:r=activeChemistry?13300.:activeChupa?10200.:activeStockHT?10000.:22000.;cap=50e-6;break;
   case PowerModel::AmericanWhite:r=22000.;cap=47e-6;break;
   case PowerModel::AmericanDiamondVintage:case PowerModel::AmericanDiamondModern:r=10000.;cap=47e-6;break;
   case PowerModel::AmericanDiamondMini:r=22000.;cap=22e-6;break;
   case PowerModel::AmericanWhiteModern:r=22000.;cap=47e-6;break;
   case PowerModel::AmericanGrey:r=22000.;cap=47e-6;break;
   case PowerModel::Boutique:r=22000.;cap=22e-6;break;
   case PowerModel::BritishDiamond30:r=22000.;cap=8e-6;break;
   case PowerModel::BritishDiamond50:r=22000.;cap=16e-6;break;
   case PowerModel::AmericanTight:r=33000.;cap=47e-6;break;
  }
  const auto ps=coeff.ps;
  const double upstream=m==PowerModel::BritishDiamond30&&!(trialSupplyActive()&&trialSupplyCoeff.physical)?supply:screen;
  if(controls.powerTrial&1){cap=m==PowerModel::AmericanDiamondMini?47e-6:cap; }
  // VHT split-load reduced-order driver has no explicit triode current state.
  // Preserve its nominal rail ratio while adding independent reservoir dynamics.
  if(m==PowerModel::AmericanTight&&controls.vhtCathodyne){
   const double target=(controls.vhtBuffered?.75:.72)*supply;
   if(piSupplyNode<=0.)piSupplyNode=target;
   piSupplyNode+=(dt/(r*cap+dt))*(target-piSupplyNode);
   return piSupplyNode;
  }
  if(piSupplyNode<=0.) {
   // Self-consistent unloaded idle estimate, without changing live PI history.
   PhaseInverter idle;
   double a=0.,b=0.,v=upstream;
   for(int k=0;k<32;++k){idle={};idle.process(0.,0.,v,dt,a,b,ps,false);
    v=.5*v+.5*std::max(1.,upstream-r*(idle.tailEstimate/ps.tail+(activeStockHT&&!controls.powerOnly&&!controls.inverterOnly?stockPreampCurrent():0.)));}
   piSupplyNode=v;
  }
  const double i=std::max(0.,pi.tailEstimate/ps.tail)+(activeStockHT&&!controls.powerOnly&&!controls.inverterOnly?stockPreampCurrent():0.);
  if(pi.initialized)piSupplyNode=std::max(1.,(piSupplyNode+dt/cap*(upstream/r-i))/(1.+dt/(r*cap)));
  return piSupplyNode;
 }
 double vhtDriver(double drive) const {const double swing=std::max(1.,0.24*supply);const double x=0.97*drive;const double knee=0.85*swing;const double a=std::abs(x);if(a<=knee)return x;const double room=swing-knee;return std::copysign(knee+room*(-std::expm1(-(a-knee)/room)),x);}
 // Reduced-order VHT reference: voltage amplifier followed by a balanced split-load triode.
 // Provisional AC operating point, not verified factory component values.
 // Reduced-order OS/072 floating paraphase: shared bypassed cathode,
 // nonlinear plate load lines and implicit AC balancing feedback.
 AC50Triode paraA,paraB;
 double paraCath=0.,paraDC=0.,paraCouple=0.,paraRail=0.,paraOutA=0.,paraOutB=0.;
 bool paraReady=false;
 void paraphase(double input,double& a,double& b){
  constexpr double rp=100000.,rk=820.,ck=25e-6,rf=470000.,rg=1000000.,cc=100e-9;
  const double supplyR=controls.ac50PiROverride>0.?controls.ac50PiROverride:22000.;
  if(!paraReady){
   paraRail=screen;
   for(int n=0;n<32;++n){double i=paraA.solveCurrent(0.,paraRail,0.,rp+2*rk,2*rk,0.);paraCath=2*rk*i;paraDC=paraRail-rp*i;paraRail=.5*(paraRail+std::max(50.,screen-supplyR*2*i));}
   double i=paraA.solveCurrent(0.,paraRail,0.,rp+2*rk,2*rk,0.);
   paraCath=2*rk*i;paraDC=paraRail-rp*i;paraA.current=paraB.current=i;paraCouple=paraOutA=paraOutB=0.;paraReady=true;
  }
  // AC plate loading from the 220k EL34 grid returns through 100nF coupling.
  // The floating divider is connected to both plates; retain its AC history.
  const double h=dt/ck,base=paraCath/(1.+h/rk),cr=h/(1.+h/rk);
  const double alpha=cc/(cc+dt/(rg+rf*.5)),beta=rg/(rg+rf*.5);
  const double gl=1./(220000.+dt/cc),gf=1./rf;
  const double gd=1./(rg+dt/cc),den=2.*gf+gd;
  const double cross=gf*gf/den,diag=1./rp+gl+gf-cross;
  const double det=diag*diag-cross*cross;
  const double self=diag/det,mutual=cross/det;
  double k=paraCath,ia=paraA.current,ib=paraB.current,p=paraDC,q=paraDC;
  const double idle=(paraRail-paraDC)/rp;
  for(int n=0;n<6;++n){
   const double pa=paraDC+self*(idle+gl*paraOutA+gf*gd/den*paraCouple)+mutual*(idle-ib+gl*paraOutB+gf*gd/den*paraCouple); const double oldB=ib;
   ia=paraA.solveCurrent(input,pa,k,self,0.,ia);
   const double pb=paraDC+self*(idle+gl*paraOutB+gf*gd/den*paraCouple)+mutual*(idle-ia+gl*paraOutA+gf*gd/den*paraCouple);
   const double p0=pa-self*ia;
   const double g0=alpha*beta*(.5*(p0+pb)-paraDC-paraCouple);
   ib=paraB.solveCurrent(g0,pb,k,self,.5*alpha*beta*(self+mutual),ib);
   p=p0+mutual*(oldB-ib);q=pb-self*ib;
   k=base+cr*(ia+ib);
  }
  paraCath=k;paraA.current=ia;paraB.current=ib;
  const double mid=.5*(p+q)-paraDC;
  paraCouple=alpha*paraCouple+(1.-alpha)*mid;
  a=p-paraDC-paraOutA;b=q-paraDC-paraOutB;
  paraOutA+=(dt/(220000.*cc+dt))*a;
  paraOutB+=(dt/(220000.*cc+dt))*b;
  paraRail=std::max(50.,(paraRail+dt/16e-6*(screen/supplyR-ia-ib))/(1.+dt/(supplyR*16e-6)));
 }
 void ac50CutNetwork(PowerModel m,const PhaseInverterSpec& ps,double& a,double& b){if(m!=PowerModel::BritishDiamond50&&m!=PowerModel::Boutique)return;if(emeraldLinked()||!controls.ac50CutEnabled){cutState=0.;return;}const double r1=1./(1./ps.plate1+1./62000.),r2=1./(1./ps.plate2+1./62000.),h=dt/4.7e-9,r=(m==PowerModel::Boutique?1000000.:250000.)*(1.-std::clamp(controls.ac50Cut,0.,1.));const double i=(a-b-cutState)/(r1+r2+r+h);cutState+=h*i;a-=r1*i;b+=r2*i;}
 void splitPhase(double input,double feedback,PowerModel m,const PhaseInverterSpec& ps,bool eco,double& a,double& b){
  if(m==PowerModel::BritishDiamond50&&controls.ac50Paraphase&&!diamondModern()&&!diamondHundred()){paraphase(input-((controls.preamp==PreampModel::BritishDiamond&&controls.ac50.architecture>=3&&!controls.powerOnly&&!controls.inverterOnly)?ac50Preamp.strayNormal:0.),a,b);ac50CutNetwork(m,ps,a,b);return;}
  paraReady=false;
  if(m!=PowerModel::AmericanTight||!controls.vhtCathodyne){pi.process(input,feedback,piRail(m),dt,a,b,ps,eco,(controls.preamp==PreampModel::BritishDiamond&&controls.ac50.architecture>=3&&!controls.powerOnly&&!controls.inverterOnly&&!controls.vintage.enabled)?ac50Preamp.strayNormal:0.,!eco&&!controls.maxAccuracy);if(m==PowerModel::BritishGold&&controls.vintage.enabled){const double c=(controls.vintage.fizz?100e-12:47e-12)/dt,r1=1./(1./ps.plate1+1./62000.),r2=1./(1./ps.plate2+1./62000.);double i=c*(a-b-rectoFilterA)/(1.+c*(r1+r2));a-=r1*i;b+=r2*i;rectoFilterA=a-b;}
   // Experimental AC plate shunts and differential snubber; topology provisional.
   if((m==PowerModel::AmericanDiamondVintage||m==PowerModel::AmericanDiamondModern)&&(controls.powerTrial&128)){
    const double r1=1./(1./ps.plate1+1./62000.),r2=1./(1./ps.plate2+1./62000.);
    const double c=120e-12/dt,d=75e-12/dt,A=1/r1+c+d,B=1/r2+c+d;
    const double x=a/r1+(c+d)*rectoFilterA-d*rectoFilterB,y=b/r2+(c+d)*rectoFilterB-d*rectoFilterA;
    const double det=A*B-d*d;rectoFilterA=(B*x+d*y)/det;rectoFilterB=(A*y+d*x)/det;a=rectoFilterA;b=rectoFilterB;
   }ac50CutNetwork(m,ps,a,b);return;}
  const double rail=piRail(m);
  // Equal plate/cathode loads; reserve plate-cathode voltage at maximum current.
  const double idleDrop=rail*0.225, minPlateCath=rail*0.10;
  const double positiveRoom=(rail-minPlateCath)*0.5-idleDrop;
  const double negativeRoom=idleDrop;
  const double rawDrive=controls.vhtGain*(input-feedback-((controls.preamp==PreampModel::BritishDiamond&&controls.ac50.architecture>=3&&!controls.powerOnly&&!controls.inverterOnly)?ac50Preamp.strayNormal:0.));
  // Linear central region, smooth approach to physical swing limits.
  const auto softSwing=[](double x,double limit){const double knee=0.8*limit;return x<=knee?x:knee+(limit-knee)*(-std::expm1(-(x-knee)/(limit-knee)));};
  // Independent common-cathode stage: provisional 55% rail plate idle,
  // 10% rail minimum plate voltage; AC polarity follows engine convention.
  const double gainPositiveRoom=rail*0.45, gainNegativeRoom=rail*0.45;
  const double drive=rawDrive>=0.?softSwing(rawDrive,gainPositiveRoom):-softSwing(-rawDrive,gainNegativeRoom);
  const double split=drive>=0.?softSwing(0.97*drive,positiveRoom):-softSwing(-0.97*drive,negativeRoom);
  // Match existing engine polarity so global feedback remains negative.
  a=split;b=-split;
 }
 bool useEconomyPair(const TubeData& t) const {
  return controls.eco && t.coupledPowerLaw && !controls.benchDirect && !controls.inverterOnly;
 }
 double detailedTrial(double v,PowerModel m,const Circuit& q,const TubeData& t,const PhaseInverterSpec& ps,bool cathodeBias,double target,double terminal,double* primarySeed=nullptr,ScreenSeeds* seeds=nullptr){
 const bool fastPair=useEconomyPair(t);
#ifdef UHG_ISOLATION
 if(freezeCath)cathodeV=testCath;
 if(freezeScreen)screen=testScreen;
 if(freezeSupply)supply=testSupply;
 testScreenResidual=0.;
#endif
 double feedback=(controls.disableFeedback||activePower==PowerModel::AmericanDiamondModern||miniModern()||activePower==PowerModel::BritishDiamond30||m==PowerModel::Boutique||(m==PowerModel::BritishDiamond50&&!diamondModern()))?0.:(m==PowerModel::BritishGold&&(controls.marshallModern||activeChemistry)?presenceNet.vintagePresence(terminal*std::sqrt(8./q.load),dt,(controls.modernPunchy?27000.+1./(1./std::max(1e-6,250000.*std::expm1(std::log(16.)*(1.-std::clamp(controls.modernNfb,0.,1.)))/15.)+1./220000.):140000.*std::pow(47000./140000.,std::clamp(controls.modernNfb,0.,1.))),controls.presence,controls.modernPresenceC,controls.modernResonance,controls.modernResonanceC,controls.modernDeep,controls.modernPunchy):presenceNet.process(terminal*coeff.feedbackScale,dt,(m==PowerModel::BritishDiamond50&&diamondModern()?((controls.powerTrial&1048576)?470000.:(controls.powerTrial&524288)?330000.:(controls.powerTrial&262144)?220000.:(controls.diamondFeedbackR>0.?controls.diamondFeedbackR:ac50ModernFeedbackR(controls.ac50Damping))):m==PowerModel::AmericanTight&&controls.vhtReferenceNetwork?68000.:((m==PowerModel::AmericanDiamondVintage&&(controls.powerTrial&64))?90000.:(m==PowerModel::BritishGold&&controls.vintage.enabled?std::array<double,5>{27000.,47000.,68000.,100000.,1e15}[std::clamp(controls.vintage.nfb,0,4)]:m==PowerModel::BritishGold&&controls.stockNfb>0&&stockVoice()?(controls.stockNfb==1?68000.:27000.):q.feedbackR))),q.feedbackGround,(activeRevF&&controls.rectoVoice==AmericanDiamondVoice::EarlyRedVintage?25000.*(1.-clamp(controls.orangePresence,0.,1.)):m==PowerModel::AmericanDiamondVintage&&controls.rectoVoice==AmericanDiamondVoice::MultiChannel4Vintage?100000.*(1.-clamp(controls.presence,0.,1.)):coeff.presenceR),(m==PowerModel::AmericanDiamondVintage&&(controls.powerTrial&64))?47e-9:(m==PowerModel::BritishGold&&controls.vintage.enabled&&controls.vintage.presence?680e-9:m==PowerModel::BritishDiamond50&&diamondModern()?controls.diamondPresenceC:q.presenceC),(nativeDepth(m,controls.evhVoice)||(m==PowerModel::BritishDiamond50&&diamondModern()))&&!(controls.powerTrial&2097152)?(m==PowerModel::BritishDiamond50&&diamondModern()?std::expm1(std::log(16.)*std::clamp(controls.resonance,0.,1.))/15.:controls.resonance):0.,m==PowerModel::BritishDiamond50&&diamondModern()?1.:.75,m==PowerModel::AmericanWhite?1000000.:(m==PowerModel::BritishDiamond50&&diamondModern()?1000000.:0.),m==PowerModel::BritishDiamond50&&diamondModern()?controls.diamondResonanceC:4.7e-9,activeRevF?100e-9:0.));
 double d1,d2;if(controls.inverterOnly){splitPhase(v,0.,m,ps,controls.eco,d1,d2);return (d1-d2)/100.*0.251188643150958;}splitPhase(v,feedback,m,ps,controls.eco,d1,d2);
 if(m==PowerModel::BritishDiamond30){d1=-d1;d2=-d2; // Physical plate AC polarity; native open loop has no feedback sign dependency.
 double diff=d1-d2;double sourceR=100000.;double a=coeff.cutA;double i=(diff-cutState)/coeff.cutDen;cutState+=a*i;d1-=i*sourceR*.5;d2+=i*sourceR*.5;}
 // Modern presence belongs to the preamp; no invented PI high-cut in power-only or modular mode.
 
 auto gridSpec=ps;
 const bool rectoNonlinearGrid=m==PowerModel::AmericanDiamondVintage||m==PowerModel::AmericanDiamondModern;
 // Shared nonlinear conduction law only; retain each amplifier's native grid components.
 const bool trialGrid=controls.nonlinearPowerGrid||(controls.powerTrial&4)!=0||m==PowerModel::Boutique;
 if(rectoNonlinearGrid){gridSpec.coupling=47e-9;gridSpec.gridStop=(controls.powerTrial&32)?750.:1500.;}
 if(m==PowerModel::AmericanTight&&controls.vhtBuffered){d1=vhtDriver(d1);d2=vhtDriver(d2);gridSpec.gridStop+=600.;}
 double source1=(m==PowerModel::AmericanTight&&controls.vhtBuffered)?600.:m==PowerModel::AmericanTight&&controls.vhtCathodyne?1000.:1./(1./ps.plate1+1./62000.);
 double source2=(m==PowerModel::AmericanTight&&controls.vhtBuffered)?600.:m==PowerModel::AmericanTight&&controls.vhtCathodyne?1000.:1./(1./ps.plate2+1./62000.);
 if(controls.powerTrial&2){source1=1./(1./source1+1./100000.);source2=1./(1./source2+1./100000.);}
 if(controls.powerTrial&8)gridSpec.coupling*=.5;
 // Per-tube equivalent of a shared coupling capacitor, grid return and PI source.
 // N identical parallel grids: divide shared C by N, multiply shared R by N,
 // retain each physical stopper and single-tube nonlinear current law.
 // Trial bit 32 restores the legacy Rectifier approximation only.
 // Use the tested shared-grid equivalent for parallel LTP-driven models.
 // Preserve the VHT driver network until its topology is verified separately.
 if((rectoNonlinearGrid&&!(controls.powerTrial&32))||(!rectoNonlinearGrid&&q.pairs>1&&m!=PowerModel::AmericanTight)){
  gridSpec.coupling/=q.pairs;gridSpec.gridLeak*=q.pairs;
  source1*=q.pairs;source2*=q.pairs;
 }
 const bool usePPIMV=(m==PowerModel::BritishGold&&!controls.marshallModern&&!activeChemistry&&controls.ppimv)||(controls.preamp==PreampModel::BritishDiamond&&controls.ac50.architecture==3&&!controls.ac50.masterBypass);
 const double cath2=m==PowerModel::Boutique?boutiqueCath2:cathodeV;
 double g1=usePPIMV?grid1.ppimv(d1,cathodeBias?0.:bias,dt,gridSpec,cathodeV,source1,audioPot(controls.preamp==PreampModel::BritishDiamond&&controls.ac50.architecture==3?controls.master:controls.ppimvLevel),q.pairs,trialGrid)-cathodeV:grid1.process(d1,cathodeBias?0:bias,dt,gridSpec,cathodeV,source1,((rectoNonlinearGrid||trialGrid)&&!(controls.powerTrial&65536)))-cathodeV,g2=usePPIMV?grid2.ppimv(d2,cathodeBias?0.:bias,dt,gridSpec,cath2,source2,audioPot(controls.preamp==PreampModel::BritishDiamond&&controls.ac50.architecture==3?controls.master:controls.ppimvLevel),q.pairs,trialGrid)-cath2:grid2.process(d2,cathodeBias?0:bias,dt,gridSpec,cath2,source2,(rectoNonlinearGrid||trialGrid))-cath2;

#ifdef UHG_ISOLATION
 if(directGrid){g1=v-cathodeV;g2=-v-cath2;}
 testGrid1=g1;testGrid2=g2;
#endif
 // Solve plate/screen current against the same instantaneous reflected voltage.
 struct Branch {double ip,is,dp=0.,ipG=0.;};
 const double localPlate=std::max(0.,supply-el84PlateDrop(m,active,q));
 const double localScreen=std::max(0.,screen-el84ScreenDrop(m,active,q));
 const double gridBase1=coeff.u0+g1-t.vg,gridBase2=coeff.u0+g2-t.vg;
 double powerSeed1=std::max(0.,localScreen-cathodeV),powerSeed2=std::max(0.,localScreen-cath2);
 if(t.coupledPowerLaw&&seeds&&seeds->a>=0.&&seeds->b>=0.){
   powerSeed1=seeds->a;
   powerSeed2=seeds->b;
 }
 auto branch=[&](double vp,double vg,bool second){const double cathodeV=second?cath2:this->cathodeV; const double screenAvailable=std::max(0.,localScreen-cathodeV);
 if(t.coupledPowerLaw){
  if(fastPair){
   // Linearise screen loading once. Smooth table slopes since they now affect audio.
   const auto c=powerCurrents(t.kind,vp-cathodeV,vg,screenAvailable,true);
   const double r=q.screenR/(1.+q.screenR*c.ds);
   return Branch{std::max(0.,c.ip-r*c.is*c.dipDs),c.is/(1.+q.screenR*c.ds),
                 std::max(0.,c.dp-r*c.disDp*c.dipDs)};
 }
 double err=0.;auto c=(controls.powerTrial&131072)?powerCurrents(t.kind,vp-cathodeV,vg,screenAvailable):powerLoaded(t.kind,vp-cathodeV,vg,screenAvailable,q.screenR,err,second?&powerSeed2:&powerSeed1);
#ifdef UHG_ISOLATION
  testScreenResidual=std::max(testScreenResidual,err);
#endif
  return Branch{c.ip,c.is,c.dp,c.ipG};
 }
 const double screenScale=screenAvailable/t.mu;const double screenPow=std::pow(screenScale/coeff.u0,1.5);const double screenK=q.screenR*coeff.share/coeff.ref/t.vs*t.ia*screenPow;
const double plateV=vp-cathodeV;const double p=std::max(0.,plateV);const double expPlate=valveExp.get(p/t.knee);const double collect=1+2*expPlate;const double gridBase=second?gridBase2:gridBase1;auto emit=[&](double vs){double u=std::max(0.,gridBase+(vs-t.vs)/t.mu);return t.ia*(u/coeff.u0)*std::sqrt(u/coeff.u0);};double lastEmission=0.;if(controls.powerTrial&131072){double emission=emit(screenAvailable);return Branch{emission*(1-expPlate)/coeff.plateRef*std::max(0.,1+(p-t.va)/coeff.plateSlopeDen),emission*coeff.share*collect/coeff.ref*screenAvailable/t.vs};}auto screenAt=[&](double vs){lastEmission=emit(vs);return lastEmission*coeff.share*collect/coeff.ref*std::max(0.,vs)/t.vs;};if(!controls.eco&&!(controls.powerTrial&0x2000000u)&&screenAvailable>1e-6){const double w=(gridBase+(screenAvailable-t.vs)/t.mu)/screenScale;const double k=(controls.powerTrial&0x1000000u)?screenK*collect:q.screenR*coeff.share*collect/coeff.ref/t.vs*t.ia*screenPow;if(w<=0)return Branch{0.,0.};if(w<=16&&k>=0&&k<=64){double z=screenAvailable*lightEmission.get(w,k);double cur=screenAt(z);double err=z+q.screenR*cur-screenAvailable;
            if(!controls.maxAccuracy&&std::abs(err)>=.05){
              double u=std::max(0.,gridBase+(z-t.vs)/t.mu);
              double derivative=1+q.screenR*coeff.share*collect/coeff.ref/t.vs*(lastEmission+(u>1e-12?1.5*lastEmission*z/(u*t.mu):0.));
              z=std::clamp(z-err/derivative,0.,screenAvailable);
              cur=screenAt(z);err=z+q.screenR*cur-screenAvailable;
            }
            if(std::abs(err)<.05)return Branch{lastEmission*(1-expPlate)/coeff.plateRef*std::max(0.,1+(p-t.va)/coeff.plateSlopeDen),cur};}}double low=0,high=localScreen,fl=-localScreen,fh=screenAt(screenAvailable)*q.screenR;double vs=localScreen,lastScreenCurrent=0;for(int j=0;j<(controls.eco?3:6);++j){vs=(fh>fl)?low+(high-low)*(-fl)/(fh-fl):low;lastScreenCurrent=screenAt(std::max(0.,vs-cathodeV));double f=vs+lastScreenCurrent*q.screenR-localScreen;if(std::abs(f)<.05)break;if(f>0){high=vs;fh=f;fl*=.5;}else{low=vs;fl=f;fh*=.5;}} 
#ifdef UHG_ISOLATION
 testScreenResidual=std::max(testScreenResidual,std::abs(vs+lastScreenCurrent*q.screenR-localScreen));
#endif
 const double knee=(1-expPlate)/coeff.plateRef;const double slope=std::max(0.,1+(p-t.va)/coeff.plateSlopeDen);return Branch{lastEmission*knee*slope,lastScreenCurrent};};
 // Implicit quasi-static primary load line; speaker dynamic state remains explicit.
 const double loadHistory=coeff.capG*capV-indI;
 const double reflectedHistory=controls.benchResistive?0.:(loadHistory*coeff.invG-coeff.coilG*coilI-coeff.lossZ*lossI)/coeff.invRatio;
 const double loadZ=controls.benchResistive?q.primary:coeff.reflectedZ;
 const double magDen=coeff.magDen;
 double magHistory=trialIronActive()?trialMag.history:magI/magDen;
 double reflectedZ=trialIronActive()?loadZ/(1+loadZ*trialMag.conductance):loadZ/(1+loadZ*coeff.magStep/magDen);
 // Parallel magnetising, core loss and lumped winding capacitance behind primary copper R.
 // Solve the linear companion analytically; the feedback replay uses fixed old capacitor state.
 const bool parasitics=trialIronActive()&&preparedParasitics>0;
 double primaryDen=1.,totalHistory=0.;
 if(parasitics){
  const double gc=trialParasitics.capacitance/dt;
  const double admittance=1./loadZ+trialMag.conductance+gc+1./trialParasitics.coreR;
  totalHistory=magHistory-reflectedHistory/loadZ-gc*ironCapV;
  primaryDen=1.+trialParasitics.primaryR*admittance;
  reflectedZ=primaryDen/admittance;
  magHistory=totalHistory/primaryDen+reflectedHistory/loadZ;
 }
 // Trial 3: include the zero-current companion voltage in the bracket.
 // Returned reactive energy can exceed +/-2B. Keep the original solver,
 // zero-voltage starting point, convergence tolerance and iteration budget.
 const double freeV=(-magHistory+reflectedHistory/loadZ)*reflectedZ;
 double lo=std::min(-2*localPlate,freeV),hi=std::max(2*localPlate,freeV);
 Branch cachedA{},cachedB{};double cachedV=0;bool cached=false;
 auto residual=[&](double v){auto a=branch(localPlate-v*.5,g1,false),b=branch(localPlate+v*.5,g2,true);cachedA=a;cachedB=b;cachedV=v;cached=true;return ((a.ip-b.ip)*q.pairs*.5-magHistory+reflectedHistory/loadZ)*reflectedZ-v;};
 double primaryV=0;
 if(fastPair){
  // One tangent at the quiescent plate voltage, then a smooth rail transition.
  const double open=residual(0.);
  const double v=open/(1.+q.pairs*.25*reflectedZ*(cachedA.dp+cachedB.dp));
  const double rail=2.*std::max(50.,localPlate-cathodeV-t.knee);
  const double limited=softRail(v,rail);
  lo=hi=cachedV=limited;
  cachedA.ip=std::max(0.,cachedA.ip-.5*limited*cachedA.dp);
  cachedB.ip=std::max(0.,cachedB.ip+.5*limited*cachedB.dp);
 }else if(t.coupledPowerLaw){
  // Primary derivative includes instantaneous screen-resistor loading.
  // The feedback replay can reuse the preceding root as a numerical seed,
  // not a physical state. A bracket guards cutoff and sharp knees.
  double z=primarySeed?std::clamp(*primarySeed,lo,hi):0.;
  // Previous replay only. Predict the primary root from both grid changes.
  // Discard large or out-of-bracket corrections near clipping.
  if(seeds&&seeds->a>=0.&&primarySeed){
   const double delta=seeds->k1*(g1-seeds->g1)-seeds->k2*(g2-seeds->g2);
   if(std::abs(delta)<64.&&z+delta>lo&&z+delta<hi)z+=delta;
  }
  for(int k=0;k<56;++k){
   const double f=residual(z);
   if(std::abs(f)<((controls.powerTrial&0x4000000u)?.01:powerTolerance())){lo=hi=z;break;}
   if(f>0.)lo=z;else hi=z;
   const double df=-1.-q.pairs*.25*reflectedZ*(cachedA.dp+cachedB.dp);
   const double next=z-f/df;
   z=k<16&&next>lo&&next<hi&&df<0.?next:(lo+hi)*.5;
  }
 }else{
 double trialV=0.,oldV=0.,oldF=0.;for(int k=0;k<24;++k){double v=trialV;double f=residual(v);if(std::abs(f)<((controls.powerTrial&0x4000000u)?.01:powerTolerance())){lo=hi=v;break;}if(f>0)lo=v;else hi=v;trialV=(lo+hi)*.5;if(!controls.eco&&k>0&&((controls.powerTrial&0x8000000u)?k%8!=7:k%4!=3)&&f!=oldF){double next=v-f*(v-oldV)/(f-oldF);if(next>lo&&next<hi)trialV=next;}oldV=v;oldF=f;}
 }
 primaryV=(lo+hi)*.5;if(t.coupledPowerLaw&&primarySeed)*primarySeed=primaryV;const bool reuse=cached&&cachedV==primaryV;auto a1=reuse?cachedA:branch(localPlate-primaryV*.5,g1,false),a2=reuse?cachedB:branch(localPlate+primaryV*.5,g2,true);double i1=a1.ip,i2=a2.ip;
 
#ifdef UHG_ISOLATION
 testPrimaryResidual=std::abs(((i1-i2)*q.pairs*.5-magHistory+reflectedHistory/loadZ)*reflectedZ-primaryV);
#endif
 if(t.coupledPowerLaw&&seeds){
  const double k=q.pairs*.5*reflectedZ/(1.+q.pairs*.25*reflectedZ*(a1.dp+a2.dp));
  *seeds={powerSeed1,powerSeed2,g1,g2,k*a1.ipG,k*a2.ipG};
 }
 peakPlate=std::max(peakPlate,std::max(i1,i2)*localPlate);
 double screens=(a1.is+a2.is)*q.pairs;measuredPlate1=i1;measuredPlate2=i2;measuredScreen=screens;if(m==PowerModel::Boutique){const double k=dt/220e-6,den=1.+k/360.;cathodeV=clamp((cathodeV+k*(i1+a1.is))/den,0.,80.);boutiqueCath2=clamp((boutiqueCath2+k*(i2+a2.is))/den,0.,80.);}else if(cathodeBias){double ck=250e-6;cathodeV=clamp((cathodeV+dt*((i1+i2)*q.pairs+screens)/ck)/(1+dt/(controls.ac30CathodeR*ck)),0.,80.);}double current=(i1+i2)*q.pairs+screens+.008;
 if(!trialSupplyActive()){
 // Backward Euler reservoir update avoids stiff explicit supply oscillation.
 supply=clamp((supply+coeff.supplyStep*(target*coeff.invSupplyR-current))/(1+coeff.supplyStep*coeff.invSupplyR),target*.45,target);
 if(controls.powerTrial&1){const double sr=m==PowerModel::AmericanDiamondMini?2200.:1000.;const double sc=m==PowerModel::AmericanDiamondMini?47e-6:22e-6;const double upstream=std::max(30.,supply-coeff.screenDrop);screen=clamp((screen+dt/sc*(upstream/sr-screens))/(1.+dt/(sr*sc)),30.,supply);}else screen+=coeff.screenAlpha*(clamp(supply-coeff.screenDrop-screens*100,30.,supply)-screen);
 }
 double emf=parasitics?(primaryV-trialParasitics.primaryR*totalHistory)/primaryDen:primaryV;
 if(trialIronActive())trialPrimaryV=emf;
 else{magI=(magI+coeff.magStep*emf)/magDen;flux+=dt*(emf-flux*35);}
 // Use the same transformer voltage in the load solve and state update.
 double source=emf*coeff.invRatio;
 if(controls.benchResistive){fb=source;return 0.3981071705534972*fb/coeff.outputDen;}
 double history=loadHistory;
 const double oldCoilI=coilI;
 double nextI=(source+coeff.coilG*coilI-history*coeff.invG+coeff.lossZ*lossI)*coeff.invDen;
 capV=(nextI+history)*coeff.invG;indI+=coeff.indStep*capV;coilI=nextI;const double lossV=coeff.lossZ*(coilI-lossI);lossI+=coeff.lossStep*lossV;fb=coeff.speakerRe*coilI+capV+coeff.speakerG*(coilI-oldCoilI)+lossV;return 0.3981071705534972*fb/coeff.outputDen;
 
 }

 double lossI=0.,economyLossI=0.;
 double economyLow=0,economyHigh=0,economyCap=0,economyInd=0,economyCoil=0;
 double economyClosedLoop(double input,PowerModel m,const Circuit& q,const PhaseInverterSpec& ps){
 const bool closed=!controls.disableFeedback&&m!=PowerModel::AmericanDiamondModern&&!miniModern()&&m!=PowerModel::BritishDiamond30&&m!=PowerModel::Boutique&&!(m==PowerModel::BritishDiamond50&&!diamondModern());
 const auto oldPI=pi;const double oldFA=rectoFilterA,oldFB=rectoFilterB;const auto oldPresence=presenceNet;
 const double low=economyLow,cap=economyCap,ind=economyInd,coil=economyCoil,loss=economyLossI,cut=cutState,modern=modernState;
 const double oldPiSupplyNode=piSupplyNode;
 auto trial=[&](double terminal){
#ifdef UHG_ISOLATION
 ++auditFeedbackCalls;
#endif
 pi=oldPI;rectoFilterA=oldFA;rectoFilterB=oldFB;piSupplyNode=oldPiSupplyNode;presenceNet=oldPresence;economyLow=low;economyCap=cap;economyInd=ind;economyCoil=coil;economyLossI=loss;cutState=cut;modernState=modern;
 double feedback=closed?(m==PowerModel::BritishGold&&(controls.marshallModern||activeChemistry)?presenceNet.vintagePresence(terminal*std::sqrt(8./q.load),dt,(controls.modernPunchy?27000.+1./(1./std::max(1e-6,250000.*std::expm1(std::log(16.)*(1.-std::clamp(controls.modernNfb,0.,1.)))/15.)+1./220000.):140000.*std::pow(47000./140000.,std::clamp(controls.modernNfb,0.,1.))),controls.presence,controls.modernPresenceC,controls.modernResonance,controls.modernResonanceC,controls.modernDeep,controls.modernPunchy):presenceNet.process(terminal*coeff.feedbackScale,dt,(m==PowerModel::BritishDiamond50&&diamondModern()?((controls.powerTrial&1048576)?470000.:(controls.powerTrial&524288)?330000.:(controls.powerTrial&262144)?220000.:(controls.diamondFeedbackR>0.?controls.diamondFeedbackR:ac50ModernFeedbackR(controls.ac50Damping))):m==PowerModel::AmericanTight&&controls.vhtReferenceNetwork?68000.:((m==PowerModel::AmericanDiamondVintage&&(controls.powerTrial&64))?90000.:(m==PowerModel::BritishGold&&controls.vintage.enabled?std::array<double,5>{27000.,47000.,68000.,100000.,1e15}[std::clamp(controls.vintage.nfb,0,4)]:m==PowerModel::BritishGold&&controls.stockNfb>0&&stockVoice()?(controls.stockNfb==1?68000.:27000.):q.feedbackR))),q.feedbackGround,(activeRevF&&controls.rectoVoice==AmericanDiamondVoice::EarlyRedVintage?25000.*(1.-clamp(controls.orangePresence,0.,1.)):m==PowerModel::AmericanDiamondVintage&&controls.rectoVoice==AmericanDiamondVoice::MultiChannel4Vintage?100000.*(1.-clamp(controls.presence,0.,1.)):coeff.presenceR),(m==PowerModel::AmericanDiamondVintage&&(controls.powerTrial&64))?47e-9:(m==PowerModel::BritishGold&&controls.vintage.enabled&&controls.vintage.presence?680e-9:m==PowerModel::BritishDiamond50&&diamondModern()?controls.diamondPresenceC:q.presenceC),(nativeDepth(m,controls.evhVoice)||(m==PowerModel::BritishDiamond50&&diamondModern()))&&!(controls.powerTrial&2097152)?(m==PowerModel::BritishDiamond50&&diamondModern()?std::expm1(std::log(16.)*std::clamp(controls.resonance,0.,1.))/15.:controls.resonance):0.,m==PowerModel::BritishDiamond50&&diamondModern()?1.:.75,m==PowerModel::AmericanWhite?1000000.:(m==PowerModel::BritishDiamond50&&diamondModern()?1000000.:0.),m==PowerModel::BritishDiamond50&&diamondModern()?controls.diamondResonanceC:4.7e-9,activeRevF?100e-9:0.)):0.;
 double a,b;splitPhase(input,feedback,m,ps,true,a,b);
 if(m==PowerModel::AmericanTight&&controls.vhtBuffered){a=vhtDriver(a);b=vhtDriver(b);}
 if(m==PowerModel::BritishDiamond30){double i=(a-b-cutState)/coeff.cutDen;cutState+=coeff.cutA*i;a-=i*50000.;b+=i*50000.;}
 // Modern presence belongs to the preamp; no invented PI high-cut in power-only or modular mode.
 if(m==PowerModel::BritishGold&&!controls.marshallModern&&!activeChemistry&&controls.ppimv){double t=audioPot(controls.ppimvLevel);a*=t;b*=t;}return economyPower(a-b,m,q);};
 if(!closed)return trial(0.);
 // Implicit feedback: evaluate from identical old states, commit only the accepted trial.
 double lo=-4096.,hi=4096.,x=std::clamp(fb,lo,hi),y=0.,fl=0.,fh=0.;bool haveL=false,haveH=false;
 for(int k=0;k<32;++k){y=trial(x);double f=fb-x;if(std::abs(f)<(controls.maxAccuracy?1e-5:1e-4))return y;if(f>0){lo=x;fl=f;haveL=true;}else{hi=x;fh=f;haveH=true;}double next=haveL&&haveH?lo+(hi-lo)*fl/(fl-fh):std::clamp(x+f*.25,lo,hi);if(k%4==3||!(next>lo&&next<hi))next=(lo+hi)*.5;x=next;}
#ifdef UHG_ISOLATION
 ++auditFeedbackExhausted;
#endif
 return trial(x);
 }
 static double softRail(double v,double rail){
  const double excess=std::abs(v)-.75*rail;
  if(excess<=0.)return v;
  const double x=4.*excess/rail;
  return std::copysign(.75*rail+excess/std::sqrt(1.+x*x),v);
 }
 double economyPower(double v,PowerModel m,const Circuit& q){
 // Linear Thevenin source into passive speaker impedance; no nonlinear tube solver.
 // Open-loop source impedance; closed-loop damping emerges from the PI feedback.
 const double damping=1.1;
 const double rs=q.load*damping;
 const double low=lp(v,economyLow,m==PowerModel::BritishDiamond30?65.:35.,dt);
 const double ac=v-low;
 // Approximate class-AB full drive: differential grid peak ~= twice idle bias.
 // Common Economy monitoring reference, independent of nominal amplifier wattage.
 const double watts=50.;
 const double gridPeak=2*std::max(5.,std::abs(bias));
 const double drive=ac*(std::sqrt(2*q.load*watts)/gridPeak)*(1+damping);
 constexpr double L=.018,w=6.283185307*95.;
 const double gc=1/(w*w*L*dt), gl=dt/L, z=1/(1/(q.load*5.45)+gc+gl);
 if(coeff.load!=ReactiveLoad::Legacy){
  const double hist=coeff.capG*economyCap-economyInd;
  const double current=(drive+coeff.speakerG*economyCoil+coeff.lossZ*economyLossI-coeff.invG*hist)/(rs+coeff.speakerRe+coeff.speakerG+coeff.invG+coeff.lossZ);
  const double lossV=coeff.lossZ*(current-economyLossI);
  economyCap=coeff.invG*(current+hist);economyInd+=coeff.indStep*economyCap;economyCoil=current;economyLossI+=coeff.lossStep*lossV;
  fb=drive-rs*current;return 0.3981071705534972*fb/coeff.outputDen;
 }
 const double hist=gc*economyCap-economyInd;
 const double series=.0005/dt;
 const double current=(drive+series*economyCoil-z*hist)/(rs+q.load*.8+series+z);
 economyCap=z*(current+hist);economyInd+=gl*economyCap;economyCoil=current;
 // Physical speaker terminal voltage, before digital monitoring scaling.
 fb=drive-rs*current;
 return 0.3981071705534972*fb/coeff.outputDen;
 }
 static double smoothMaster(double x){if(topologyOptTrial&2)return audioPot(x);x=std::clamp(x,0.,1.);return std::expm1(4.394449154672439*x)/80.;}
 // Reduced-order loaded master: source Thevenin resistance, pot track and native PI/loop grid return.
 // Values other than the stock Marshall reference are provisional until schematic verification.
 bool integratedMaster() const {
 const auto m=controls.preamp;
 return m==PreampModel::Emerald||controls.vintage.enabled||m==PreampModel::BritishGold80s||m==PreampModel::AmericanWhite||m==PreampModel::AmericanDiamond||m==PreampModel::AmericanDiamondOrange||m==PreampModel::AmericanDiamondRed||m==PreampModel::AmericanDiamondMulti||(m==PreampModel::BritishGold&&(controls.joseArchitecture==BritishGoldArchitecture::BritishGold80s||controls.joseArchitecture==BritishGoldArchitecture::Jose||controls.joseArchitecture==BritishGoldArchitecture::Godzilla||controls.joseArchitecture==BritishGoldArchitecture::Velociraptor||controls.joseArchitecture==BritishGoldArchitecture::Chemistry||(controls.joseArchitecture==BritishGoldArchitecture::Legacy&&controls.joseExtraStage)));
 }
 AC50Controls ac50MasterControls() const {auto c=controls.ac50;c.masterPosition=controls.master;return c;}
 double nativePreampMaster() const {
  if(controls.preamp==PreampModel::BritishDiamond)return 1.;
  const double t=smoothMaster(controls.master);
  if(controls.uniformMaster)return t;
  double pot=1e6,source=38000.,load=1e6;
  switch(controls.preamp){
   case PreampModel::BritishGold80s: source=38000.;break;
   case PreampModel::BritishGold: source=38000.;break;
   case PreampModel::AmericanWhite: source=100000.;break;
   case PreampModel::AmericanDiamondOrange:case PreampModel::AmericanDiamondRed:case PreampModel::AmericanDiamondMulti:case PreampModel::AmericanDiamond: pot=1e6;source=38000.;break;
   case PreampModel::AmericanTight: pot=1e6;source=38000.;break;
   case PreampModel::AmericanWhiteModernBlue:case PreampModel::AmericanWhiteModernRed:case PreampModel::AmericanWhiteModern: pot=1e6;source=38000.;break;
   case PreampModel::BritishDiamond: return 1.;
  }
  if(t<=0.)return 0.;
  const double lower=pot*t,upper=pot*(1.-t);
  const double shunt=lower*load/(lower+load);
  // Preamp output already includes nominal tone-stack termination. Normalize to
  // unloaded wiper at full travel to avoid counting source loading twice.
  const double full=pot*load/(pot+load);
  return (shunt/(source+upper+shunt))/(full/(source+full));
 }
 double preampOnlyStep(double x){const KorenScope quality(!controls.maxAccuracy,LightSolver||controls.eco,LightSolver&&!controls.eco);realtimeOptTrial=15u;stageOptTrial=7u;topologyOptTrial=controls.maxAccuracy?7u:15u;double v=x*(.775*std::sqrt(2.)/std::pow(10.,-14./20.));
 preamp.velociraptor=controls.velociraptor;preamp.kongBoostLevel=controls.kongBoostLevel;preamp.kongSlope=controls.kongSlope;preamp.eqShift=controls.eqShift;preamp.kongSmooth=controls.kongSmooth;preamp.kongLowHT=controls.kongLowHT;preamp.kongCrunch=controls.kongCrunch;preamp.kongTitan=controls.kongTitan;
 v=controls.preamp==PreampModel::Emerald?emeraldPreamp.process(v,preampSupply(),dt,controls.gain,controls.bass,controls.mid,controls.treble,controls.master,controls.emeraldVoice):controls.vintage.enabled?vintagePreamp.process(v,preampSupply(),dt,controls.gain,controls.joseGain2,controls.bass,controls.mid,controls.treble,controls.master,controls.vintage,controls.midBoost):controls.preamp==PreampModel::BritishDiamond?ac50Preamp.process(v,preampSupply(),dt,controls.gain,controls.joseGain2,controls.bass,controls.treble,ac50MasterControls(),false,((controls.eco||LightSolver)?(controls.ac50.architecture==0?12:controls.ac50.architecture==1?6:20):(controls.ac50.architecture==0?13:controls.ac50.architecture==1?7:22)),controls.midBoost):preamp.process(v,preampSupply(),dt,controls.preamp,controls.gain,controls.bass,controls.mid,controls.treble,controls.joseEra,controls.joseExtraStage,controls.joseGain2,controls.joseArchitecture,controls.preamp==PreampModel::BritishGold?controls.joseBias:controls.coldBias,controls.preamp==PreampModel::BritishGold?controls.joseBypass:controls.coldBypass,controls.rectoVoice,controls.evhVoice,false,controls.joseSAT?1.:controls.volume,controls.joseArchitecture==BritishGoldArchitecture::Jose,controls.brightMode,controls.presence,controls.pittHi,controls.pittBoost,controls.pittEdge,controls.pittShift,controls.joseAdd,controls.marshallLow,controls.joseStageMode,controls.benchDirect?-1.:smoothMaster(controls.master),controls.kongTight,((controls.eco||LightSolver)?190:223),controls.kongTrim,controls.kongBright2,(controls.preamp==PreampModel::AmericanDiamond&&(selectedPower()==PowerModel::AmericanDiamondMini?(miniModern()||rectoRaw(controls.rectoVoice)):(controls.rectoVoice==AmericanDiamondVoice::EarlyRed||controls.rectoVoice==AmericanDiamondVoice::EarlyRedVintage||((controls.rectoVoice!=AmericanDiamondVoice::EarlyOrange&&controls.rectoVoice!=AmericanDiamondVoice::EarlyOrangeModern)&&(selectedPower()==PowerModel::AmericanDiamondModern||(controls.linkPower&&rectoRaw(controls.rectoVoice)))))))?1:0,controls.stockGainPlus,controls.stockV2Boost,controls.joseCoupledClip,controls.midBoost,controls.kongHybrid);
 if(controls.preamp!=PreampModel::BritishGold&&controls.preamp!=PreampModel::Emerald)v*=controls.volume;
 if(!controls.benchDirect&&!integratedMaster())v*=nativePreampMaster();
 // Preserve original 30 V peak preamp reference; share the full-amp -8 dBFS monitor scaling (+4 dB).
 return 0.3981071705534972*(v-((controls.preamp==PreampModel::BritishDiamond&&controls.ac50.architecture>=3)?ac50Preamp.strayNormal:0.))/30.;}
 double processPreampOnly(double x){if(!std::isfinite(x))x=0;double out=0;for(int j=1;j<=oversampling;++j)out+=preampOnlyStep(prev+(x-prev)*j/oversampling);prev=x;return out/oversampling;}
 double process(double x){if(!std::isfinite(x))x=0;double out=0;for(int j=1;j<=oversampling;++j){double y=step(prev+(x-prev)*j/oversampling);if(!std::isfinite(y)){reset();return 0;}out+=y;}prev=x;double y=out/oversampling;outputDC+=coeff.outputAlpha*(y-outputDC);return y-outputDC;}
};
using Engine=EngineImpl<false>;
using LightEngine=EngineImpl<true>;
}

