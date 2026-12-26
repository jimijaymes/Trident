#pragma once
#include <cstdint>
#include <limits>
#include <cstring>
#include "Circuits.h"
#include "SupplyNetwork.h"
#include "JoseClip.h"
#include <array>
namespace uhg {
// Leviathan-inspired parallel treble-cap switch. Stock preserves each native circuit.
inline double midBoostCap(double native,int mode,bool vox=false){return mode==1?native+(vox?39e-12:390e-12):mode==2?native+(vox?56e-12:560e-12):native;}
enum class PreampModel { BritishGold80s, BritishGold, AmericanWhite, AmericanDiamondOrange, AmericanDiamondRed, AmericanDiamondMulti, AmericanTight, AmericanWhiteModernBlue, AmericanWhiteModernRed, AmericanDiamond, AmericanWhiteModern, BritishDiamond, Emerald,
 // Compatibility aliases for historical revision comparison harnesses; do not use in new DSP code.
 Marshall=BritishGold80s, Jose=BritishGold, Peavey5150=AmericanWhite, RectoOrange=AmericanDiamondOrange, RectoRed=AmericanDiamondRed, RectoMulti=AmericanDiamondMulti, VHT=AmericanTight, EVHBlue=AmericanWhiteModernBlue, EVHRed=AmericanWhiteModernRed, DualRectifier=AmericanDiamond, EVH5150III=AmericanWhiteModern, AC50=BritishDiamond };
enum class AmericanWhiteModernVoice { Blue, Red, EL34Blue, CovertBlue, CovertRed,
 // Compatibility aliases for historical revision comparison harnesses; do not use in new DSP code.
 BlueEL34=EL34Blue, BlueStealth=CovertBlue, RedStealth=CovertRed };
using EVHVoice = AmericanWhiteModernVoice; // historical audit compatibility
inline PreampModel resolveEVH(PreampModel m,AmericanWhiteModernVoice v){return m==PreampModel::AmericanWhiteModern?((v==AmericanWhiteModernVoice::Red||v==AmericanWhiteModernVoice::CovertRed)?PreampModel::AmericanWhiteModernRed:PreampModel::AmericanWhiteModernBlue):m;}
enum class AmericanDiamondVoice { EarlyOrange, EarlyRed, VariableWattageModern, EarlyOrangeModern, EarlyRedVintage, VariableWattageChannel2Vintage, VariableWattageChannel2Modern, VariableWattageChannel3Vintage, MultiChannel3Vintage, MultiChannel3Modern, MultiChannel4Vintage, MultiChannel4Modern, VariableWattageChannel2Raw, VariableWattageChannel3Raw,
 // Compatibility aliases for historical revision comparison harnesses; do not use in new DSP code.
 MultiWattModern=VariableWattageModern, MultiOrangeVintage=VariableWattageChannel2Vintage, MultiOrangeModern=VariableWattageChannel2Modern, MultiRedVintage=VariableWattageChannel3Vintage, RoadKing3Vintage=MultiChannel3Vintage, RoadKing3Modern=MultiChannel3Modern, RoadKing4Vintage=MultiChannel4Vintage, RoadKing4Modern=MultiChannel4Modern, MultiOrangeRaw=VariableWattageChannel2Raw, MultiRedRaw=VariableWattageChannel3Raw };
using RectoVoice = AmericanDiamondVoice; // historical audit compatibility
inline bool rectoRaw(AmericanDiamondVoice v){return v==AmericanDiamondVoice::VariableWattageChannel2Raw||v==AmericanDiamondVoice::VariableWattageChannel3Raw;}
inline bool rectoModern(AmericanDiamondVoice v){return v==AmericanDiamondVoice::EarlyRed||v==AmericanDiamondVoice::VariableWattageModern||v==AmericanDiamondVoice::EarlyOrangeModern||v==AmericanDiamondVoice::VariableWattageChannel2Modern||v==AmericanDiamondVoice::MultiChannel3Modern||v==AmericanDiamondVoice::MultiChannel4Modern;}
inline bool isRecto(PreampModel m){return m==PreampModel::AmericanDiamondOrange||m==PreampModel::AmericanDiamondRed||m==PreampModel::AmericanDiamondMulti||m==PreampModel::AmericanDiamond;}
inline PreampModel resolveRecto(PreampModel m, AmericanDiamondVoice v){if(m!=PreampModel::AmericanDiamond)return m;return (v==AmericanDiamondVoice::EarlyOrange||v==AmericanDiamondVoice::EarlyOrangeModern)?PreampModel::AmericanDiamondOrange:(v==AmericanDiamondVoice::EarlyRed||v==AmericanDiamondVoice::EarlyRedVintage)?PreampModel::AmericanDiamondRed:PreampModel::AmericanDiamondMulti;}
#ifdef UHG_VELOCIRAPTOR_TRIAL
inline double velociraptorTrialStop=110000.;
inline double velociraptorTrialSeries=100000.;
#endif
enum class BritishGoldArchitecture { Legacy, JoseClassic, Godzilla, CustomHighGain, BritishGold80s, Jose, Chemistry, Velociraptor,
 // Compatibility aliases for historical revision comparison harnesses; do not use in new DSP code.
 Classic=JoseClassic, HBE=Godzilla, Snorkler=CustomHighGain, Stock=BritishGold80s, JosePostEQ=Jose, Molecular=Chemistry };
using JoseArchitecture = BritishGoldArchitecture; // historical audit compatibility
enum class ColdBias { Native, Warm, Modified, Marshall, Cold, Soldano, Custom47k };
enum class CathodeBypass { Native, Off, Small, Medium, Large };
struct StageSpec { double rp,rk,ck,cc,rg,atten,peakC; double plateC=0.; double seriesR=-1.,stopR=-1.,gridC=0.,wiperPadR=0.,wiperPadShunt=0.,potTopFixed=0.,potBottomFixed=0.,potTrackOverride=0.; double plateTapUpper=0.,platePartialR=0.,platePartialC=0.; bool suppressImplicitColdPlate=false; };
struct PreampSpec { std::array<StageSpec,5> stages; int count; int gainAfter; double slope,ct,cb,cm,clip; };
// Independent Modded 80s Velociraptor circuit. Values and switch routing are
// intentionally not derived from Godzilla or its selectable voicings.
enum class VelociraptorVoicing { Modded80s, Nineties };
struct VelociraptorControls {
 bool boost=false, smooth=false;
 VelociraptorVoicing voicing=VelociraptorVoicing::Modded80s;
 bool comparisonBrightOff=false; // diagnostic only: lift both caps
 bool bright=false; // production switch on physical Gain A
};
struct VelociraptorCircuit {
 PreampSpec spec;
 enum class Pot { None, GainA, GainB, BoostLevel };
 struct Node { Pot pot=Pot::None; bool peakerAfterPot=false; double series=0.,inputShunt=0.,wiperShunt=0.,postInputSeries=0.; };
 std::array<Node,5> nodes{};
 static constexpr double gainABright=120e-12, gangBStopper=100e3;
 double gainBBright=100e-12; // Modded 80s only; 90s lifts the second bright cap.
 static constexpr double gainTrack=1e6, coldStop=110e3, seriesAttenuation=100e3;
 static constexpr double boostLevel=.9, saturationTrim=.65, toneSlope=39000., trebleCap=560e-12;
 static constexpr double railFeed=10e3, railDrop=10e3, railFilter=50e-6;
 static constexpr double followerSeries=10e3, midPot=25e3, eqTermination=1e6, outputCap=3e-9;
 explicit VelociraptorCircuit(VelociraptorControls c) {
  StageSpec first{330e3,3000.,1e-6,22e-9,1e6,1.,0.};first.stopR=56000.;
  StageSpec cold{100e3,10000.,0.,22e-9,1e6,1.,0.};cold.stopR=coldStop;cold.plateC=500e-12;cold.suppressImplicitColdPlate=true;
  StageSpec recovery{100e3,820.,1e-6,22e-9,1e6,1.,600e-12};recovery.seriesR=470e3;
  StageSpec boost{100e3,2700.,680e-9,2.2e-9,1e6,1.,0.};boost.stopR=470e3;boost.plateC=470e-12;
  if(c.smooth)recovery.plateC=470e-12;
  // Smooth II relocates the second peaker, leaving the first peaker off.
  if(c.boost||c.smooth){cold.seriesR=470e3;cold.peakC=600e-12;recovery.seriesR=1.;recovery.peakC=0.;}
  if(c.boost){
   boost.seriesR=c.smooth?1.:220e3;boost.peakC=c.smooth?0.:220e-12;
   recovery.potTrackOverride=gainTrack;recovery.potBottomFixed=22e3;
   spec={{first,boost,cold,recovery,{}},4,0,toneSlope,trebleCap,22e-9,22e-9,0.};
   nodes[1]={Pot::GainA,false,c.smooth?100e3:0.,1./220e3,1./10e6};
   nodes[2]={Pot::GainB,true,0.,0.,0.};
   nodes[3]={Pot::BoostLevel,true,seriesAttenuation,0.,0.};
  }else{
   spec={{first,cold,recovery,{},{}},3,0,toneSlope,trebleCap,22e-9,22e-9,0.};
   nodes[1]={Pot::GainA,true,0.,c.smooth?1./470e3:0.,1./10e6};
   nodes[2]={Pot::GainB,!c.smooth,seriesAttenuation,0.,0.};
  }
  // VH100R-inspired voice: service drawing 2385, page 4. Use its physical
  // Drive/Gain routing, keep the approved ganged knob and Smooth snubbers.
  if(c.voicing==VelociraptorVoicing::Nineties){
   gainBBright=0.;
   first.rp=100e3;first.rk=2700.;first.ck=680e-9;first.stopR=68e3;first.plateC=47e-12;
   // C2/C3: 4.7nF in series. R3 1M to ground precedes R4 220k
   // in series with the selected gain/drive pot.
   boost.cc=2.35e-9;boost.stopR=68e3;boost.seriesR=1.;boost.peakC=0.;boost.rg=1e12;
   cold.cc=c.boost?22e-9:2.35e-9;cold.stopR=68e3;cold.seriesR=1.;cold.peakC=0.;
   cold.rg=1e12;cold.potBottomFixed=10e3; // VR2 gain return via R17
   // V2B: C9 22n, R12/C10 470k/470p, R13 470k grid return.
   // No extra pot, rear series pad, saturation trim, or cathode bypass.
   recovery.cc=22e-9;recovery.ck=0.;recovery.rg=470e3;recovery.stopR=1.;
   recovery.seriesR=470e3;recovery.peakC=470e-12;recovery.potTrackOverride=0.;recovery.potBottomFixed=0.;
   nodes={};
   if(c.boost){
    spec={{first,boost,cold,recovery,{}},4,0,33e3,470e-12,220e-9,22e-9,0.};
    nodes[1]={Pot::GainA,false,0.,1./1e6,0.,220e3};
    nodes[2]={Pot::GainB,false,0.,1./1e6,0.,0.}; // R8 after C6
   }else{
    spec={{first,cold,recovery,{},{}},3,0,33e3,470e-12,220e-9,22e-9,0.};
    nodes[1]={Pot::GainA,false,0.,1./1e6,0.,220e3};
    // Gain B is a conventional 1M divider ahead of the intact native rear peaker.
    nodes[2]={Pot::GainB,true,0.,0.,0.};
   }

  }
  // Lift Gain B's ground lug in both voices and both Boost states.
  // The native 90s boosted 10k return remains in series.
  for(int i=0;i<spec.count;++i)if(nodes[i].pot==Pot::GainB)
   spec.stages[i].potBottomFixed+=gangBStopper;
 }
 double brightCap(int i,const VelociraptorControls& c)const {
  return c.comparisonBrightOff?0.:nodes[i].pot==Pot::GainA?(c.bright?gainABright:0.):nodes[i].pot==Pot::GainB?gainBBright:0.;
 }
};
// Marshall values are reference-based; other configurations are provisional engineering seeds, not schematic transcriptions.
inline PreampSpec preampSpec(PreampModel m){
 const StageSpec a{100e3,2700,.68e-6,22e-9,1e6,1,0}, cold{100e3,10000,0,22e-9,470e3,.10,470e-12}, hot{100e3,820,.68e-6,22e-9,470e3,.12,0}, warm{100e3,1500,1e-6,22e-9,470e3,.12,0};
 PreampSpec p{{a,cold,hot,warm,hot},3,0,33000,470e-12,22e-9,22e-9,0};
 switch(m){case PreampModel::BritishGold80s:break;
 case PreampModel::BritishGold:p.count=4;p.stages={a,hot,cold,hot,warm};p.clip=12;break;
 case PreampModel::AmericanWhite:
 p.count=5;
 // Lead-channel component-value trial; retain five cascaded stages.
 p.stages={StageSpec{220e3,1820,1e-6,22e-9,1e6,1,0},
 StageSpec{100e3,1820,1e-6,22e-9,1e6,1,2.2e-9},
 StageSpec{100e3,39000,0,22e-9,1e6,1,0},
 StageSpec{220e3,1820,1e-6,22e-9,330e3,1,0},
 StageSpec{220e3,2200,0,22e-9,100e3,1,0}};
 p.stages[1].seriesR=470e3;p.stages[1].stopR=470e3;
 p.stages[2].seriesR=470e3;p.stages[3].seriesR=1.;p.stages[3].stopR=220e3;p.stages[3].gridC=1e-9;p.stages[4].seriesR=1e6;
 p.slope=47000;p.ct=570e-12;p.cb=p.cm=22e-9;break;
 case PreampModel::AmericanDiamond:case PreampModel::AmericanDiamondOrange:case PreampModel::AmericanDiamondRed:case PreampModel::AmericanDiamondMulti:p.count=4;p.stages={a,warm,cold,hot,warm};p.stages[0]={220e3,1800,1e-6,20e-9,1e6,1,0};p.stages[1]={100e3,1800,1e-6,20e-9,1e6,.64,2.082e-9};p.stages[2]={100e3,39000,0,20e-9,1e6,.68,0};p.stages[3]={220e3,1800,1e-6,20e-9,330e3,.60,0};p.slope=47000;p.ct=500e-12;p.cb=p.cm=20e-9;break;
 case PreampModel::AmericanTight:p.count=4;p.stages={a,hot,cold,warm,hot};p.stages[0].rp*=.5;p.stages[0].rk*=.5;p.stages[0].ck*=2.;p.stages[1].cc=4.7e-9;p.stages[2].cc=10e-9;break;
 case PreampModel::AmericanWhiteModern:case PreampModel::AmericanWhiteModernBlue:p.count=4;p.stages={a,warm,cold,hot,warm};p.stages[1].cc=10e-9;break;
 case PreampModel::AmericanWhiteModernRed:p.count=5;p.stages={a,warm,cold,hot,warm};p.stages[1].cc=10e-9;p.stages[3].atten=.18;break;}
 return p;
}
inline PreampSpec joseSpec(BritishGoldArchitecture arch, ColdBias bias, CathodeBypass bypass,bool add=false,bool warmExtra=false,int stageMode=2,bool chupa=false,bool crunch=false,bool titan=false){
 auto p=preampSpec(PreampModel::BritishGold); int cold=2;
 if(arch==BritishGoldArchitecture::Godzilla){ // King Kong/Yeti-derived prototype; BE mode replaces a stage, never inserts one.
  StageSpec a{330e3,3000,1e-6,22e-9,1e6,1.,0}, b{100e3,3000,1e-6,2.2e-9,1e6,1.,0}, c{100e3,820,1e-6,22e-9,1e6,1.,600e-12}, d{100e3,10000,0.,2.2e-9,470e3,.5,600e-12};
  if(chupa){a.rp=470e3;a.rk=820.;b.rk=820.;} // Retain existing bypass caps and voicing per selected scope.
  if(crunch){a.rp=100e3;a.rk=2700.;a.ck=680e-9;a.plateC=470e-12;b.rk=2700.;b.ck=10e-6;b.plateC=470e-12;b.seriesR=1e6;b.peakC=1e-9;c.peakC=220e-12;d.peakC=220e-12;}
  a.stopR=56000.; b.stopR=150000.; b.gridC=1e-9; c.seriesR=470000.; d.seriesR=470000.;d.stopR=33000.;
  // Titan: SS100 split plate tap and broader low-mid drive; values beyond reported divider/tap are experimental.
  if(titan){a.rp=320e3;a.plateTapUpper=220e3;a.rk=2700.;a.ck=680e-9;a.plateC=470e-12;b.rk=2700.;b.ck=2.2e-6;b.cc=4.7e-9;b.gridC=470e-12;b.plateC=220e-12;}
  // Cameron-inspired optional stage, not a factory CCV transcription.
  StageSpec w{100e3,3000,100e-9,4.7e-9,470e3,.5,0}; w.seriesR=470000.;
  const bool extra=stageMode==1||(stageMode==2&&warmExtra);
  // Reduced bypasses V1A; replacement always targets the final voltage stage.
  int n=0;
  if(stageMode!=-1)p.stages[n++]=a;
  p.stages[n++]=b;
  if(stageMode==-1){p.stages[0].stopR=a.stopR;p.stages[0].gridC=0.;}
  if(extra)p.stages[n++]=w;
  cold=n;
  p.stages[n++]=add?d:c;
  if(add&&stageMode!=-1&&!extra){cold=1;p.stages[1].rk=10000.;p.stages[1].ck=0.;p.stages[1].cc=22e-9;p.stages[1].gridC=0.;p.stages[2]=c;}
  p.count=n;
  if(extra&&!add)p.stages[n-1].cc=4.7e-9;
  p.slope=39000.;p.ct=560e-12; if(!add)return p;
 }
 if(arch==BritishGoldArchitecture::JoseClassic||arch==BritishGoldArchitecture::Jose||arch==BritishGoldArchitecture::BritishGold80s||arch==BritishGoldArchitecture::Chemistry){p=preampSpec(PreampModel::BritishGold80s);cold=1;}
 if(arch==BritishGoldArchitecture::CustomHighGain){p.stages[2].rk=1500;p.stages[2].ck=1e-6;p.stages[3].rk=1500;p.stages[3].ck=1e-6;p.slope=100000;for(int i=1;i<4;++i)p.stages[i].cc=47e-9;}
 if(arch==BritishGoldArchitecture::Chemistry){ // Ceriatone Molecular 100W, revised 01 November 2025 layout.
  p.count=3;p.gainAfter=1;
  p.stages[0]={330e3,2700,.68e-6,22e-9,1e6,1.,0.};p.stages[0].stopR=68000.;
  p.stages[1]={100e3,2700,.68e-6,22e-9,100000.,1.,2.2e-9};p.stages[1].seriesR=470000.;p.stages[1].stopR=68000.; // 2025 layout 100k Feel/Bleed return, fixed reference
  p.stages[2]={100e3,820,.68e-6,2.2e-9,470000.,1.,470e-12};p.stages[2].seriesR=470000.;p.stages[2].stopR=1.;
  p.slope=33000.;p.ct=500e-12;p.cb=p.cm=22e-9;return p;
 }
 const double r[]={0,1500,4700,10000,22000,39000,47000}; const double c[]={0,0,.68e-6,1e-6,22e-6};
 if(bias!=ColdBias::Native){p.stages[cold].rk=r[static_cast<int>(bias)];p.stages[cold].ck=0;}
 if(bypass!=CathodeBypass::Native)p.stages[cold].ck=c[static_cast<int>(bypass)];return p;
}
// Stage indices refer to the current prototype, not verified hardware revisions.
inline int coldStage(PreampModel m){return m==PreampModel::BritishGold80s?1:2;}
inline PreampSpec modifiedSpec(PreampModel m, ColdBias bias, CathodeBypass bypass){
 auto p=preampSpec(m); auto& stage=p.stages[coldStage(m)];
 constexpr double r[]={0,1500,4700,10000,22000,39000,47000};
 constexpr double c[]={0,0,.68e-6,1e-6,22e-6};
 if(bias!=ColdBias::Native){stage.rk=r[static_cast<int>(bias)];stage.ck=0;}
 if(bypass!=CathodeBypass::Native)stage.ck=c[static_cast<int>(bypass)];
 return p;
}
// Revision-inspired approximations: not a full schematic transcription.
inline PreampSpec evhSpec(AmericanWhiteModernVoice voice,ColdBias bias,CathodeBypass bypass){
 auto p=modifiedSpec((voice==AmericanWhiteModernVoice::Red||voice==AmericanWhiteModernVoice::CovertRed)?PreampModel::AmericanWhiteModernRed:PreampModel::AmericanWhiteModernBlue,bias,bypass);
 if(voice==AmericanWhiteModernVoice::EL34Blue) p.stages[1].cc=22e-9; // provisional effective parallel coupling capacitance
 if(voice==AmericanWhiteModernVoice::CovertBlue){
  p.stages[1].atten=.24; // reduced interstage series attenuation, provisional equivalent
  p.stages[1].cc=4.7e-9;
  p.stages[3].ck=22e-6;
 }
 if(voice==AmericanWhiteModernVoice::CovertRed){
  // Engineering approximation of documented increased gain and low-control range.
  p.stages[3].atten=.22; p.cb=47e-9;
 }
 return p;
}
// Shared exact optimisations: 1 taper, 2 Koren reuse, 4 passive EQ, 8 FIR. Economy retains original path.
inline thread_local unsigned realtimeOptTrial=0;
inline thread_local unsigned stageOptTrial=0;
// Third batch: 1 static topology, 2 cached control tapers, 4 Koren residual work, 8 bypassed-cathode seed experiment.
inline thread_local unsigned topologyOptTrial=0;
inline double audioPot(double x){
 x=std::clamp(x,0.,1.);
 if(!(realtimeOptTrial&1)&&!(topologyOptTrial&2))return std::expm1(4.394449154672439*x)/80.;
 static thread_local double keys[8]={-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.},vals[8]{};
 static thread_local unsigned slot=0;
 for(int j=0;j<8;++j)if(keys[j]==x)return vals[j];
 unsigned j=slot++&7;keys[j]=x;return vals[j]=std::expm1(4.394449154672439*x)/80.;
}
inline double ac50AudioPot(double x){
 x=std::clamp(x,0.,1.);
 if(!(topologyOptTrial&2))return std::expm1(2.772588722239781*x)/15.;
 static thread_local double key[8]={-1.,-1.,-1.,-1.,-1.,-1.,-1.,-1.},val[8]{};
 static thread_local unsigned slot=0;
 for(int j=0;j<8;++j)if(key[j]==x)return val[j];
 unsigned j=slot++&7;key[j]=x;return val[j]=std::expm1(2.772588722239781*x)/15.;
}
// Store only the negative half. The positive half follows by symmetry.
// Construction precedes audio processing and the table is shared by all engines.
struct KorenSoftTable {
 static constexpr int N=32768;
 std::array<double,N+1> a{};
 KorenSoftTable(){for(int j=0;j<=N;++j)a[j]=std::log1p(std::exp(-j/1024.));}
};
inline const KorenSoftTable korenSoft{};
// Light only. Interpolate x^0.4 on a square-root grid and multiply
// by x for the current law. Keep analytical tails near cutoff and overload.
inline thread_local bool lightKorenPower=false;
struct KorenPower {
 double a[2049];
 KorenPower(){for(int j=0;j<=2048;j++)a[j]=std::pow(j/512.,.8);}
};
inline const KorenPower powers{};
// High-accuracy exponent/mantissa table for Standard and Light.
// Preserve Economy and Max paths.
struct PrecisionKorenPower {
 static constexpr unsigned N=2048;
 double mantissa[N+2]{},scale[512]{};
 PrecisionKorenPower(){
  for(unsigned i=0;i<N+2;i++)mantissa[i]=std::pow(1.+(double(i)-1.)/N,.4);
  for(int i=0;i<512;i++)scale[i]=std::pow(2.,.4*(i-256));
 }
 template<bool current> double get(double x)const{
  static_assert(sizeof(double)==sizeof(uint64_t)&&std::numeric_limits<double>::is_iec559,"IEEE-754 double required");
  uint64_t bits;std::memcpy(&bits,&x,sizeof bits);
  const int exp=int((bits>>52)&2047)-1023;
  if(!(x>0.)||exp< -256||exp>=256)return std::pow(x,current?1.4:.4);
  const uint64_t frac=bits&((uint64_t(1)<<52)-1);
  const unsigned i=unsigned(frac>>41);const double f=double(frac&((uint64_t(1)<<41)-1))*(1./2199023255552.);
  const double a=mantissa[i],b=mantissa[i+1],c=mantissa[i+2];
  const double v=(b+.5*f*((c-a)+f*(c+a-2*b)))*scale[exp+256];
  return current?x*v:v;
 }
};
inline const PrecisionKorenPower precisionKorenPower{};
inline thread_local bool quadraticKoren=false;
inline thread_local bool precisionLightKorenPower=false;
template<bool current> inline double korenPower(double x){
 if(quadraticKoren&&(!lightKorenPower||precisionLightKorenPower))return precisionKorenPower.get<current>(x);
 if(!lightKorenPower||!(x>=1e-4&&x<16.))return std::pow(x,current?1.4:.4);
 double t=std::sqrt(x)*512.;int i=std::min(2047,int(t+.5));double f=t-i;
 auto& a=powers.a;
 double v=a[i]+.5*f*((a[i+1]-a[i-1])+f*(a[i+1]+a[i-1]-2*a[i]));
 return current?x*v:v;
}
inline double korenSoftplus(double x,double& d){
 if(!std::isfinite(x)){d=0.;return x;}
 const double t=std::abs(x)*1024.;
 if(t>=KorenSoftTable::N){d=x>0.?1.:0.;return std::max(0.,x);}
 const int i=std::clamp(int(t+.5),1,KorenSoftTable::N-1);
 const auto& a=korenSoft.a;
 const double f=t-i,b=(a[i+1]-a[i-1])*.5,c=(a[i+1]+a[i-1])*.5-a[i];
 const double slope=1024.*(b+2.*c*f);
 d=x>0.?1.+slope:-slope;
 return std::max(0.,x)+(a[i]+f*(b+c*f));
}
// Scoped per engine call so interleaved instances and split processing
// cannot inherit the previous instance's quality setting.
struct KorenScope {
 const bool previous=quadraticKoren;
 const bool previousPower=lightKorenPower;
 const bool previousHighPrecisionLight=precisionLightKorenPower;
 explicit KorenScope(bool enabled,bool light=false,bool highPrecisionLight=false){
   quadraticKoren=enabled;
   lightKorenPower=enabled&&light;precisionLightKorenPower=enabled&&highPrecisionLight;
 }
 ~KorenScope(){quadraticKoren=previous;lightKorenPower=previousPower;precisionLightKorenPower=previousHighPrecisionLight;}
};
inline double marshallKoren(double vp,double vg){
 if(vp<=0)return 0.;
 double x=600.*(.01+vg/std::sqrt(300.+vp*vp));
 double d;double e=vp/600.*((quadraticKoren)?korenSoftplus(x,d):(std::max(0.,x)+std::log1p(std::exp(-std::abs(x)))));
 return 2.*korenPower<true>(e)/1060.;
}
// Shared nominal 12AX7 small-signal parameters; circuit-specific values remain at call sites.
inline double nominalTriodeGain(double rp,double rk,double ck){return 100.*rp/(62000.+rp+(ck>0?0.:101.*rk));}
inline double nominalTriodeMiller(double rp,double rk,double ck){return 2.3e-12+2.4e-12*(1.+nominalTriodeGain(rp,rk,ck));}
inline double nominalTriodeSource(double rp,double rk,double ck){return 1./(1./rp+1./(62000.+(ck>0?0.:101.*rk)));}
// Common intermediates for current and derivatives at an identical operating point.
// z holds the interpolated slope in lookup mode and exp(-abs(x)) in Max.
struct KorenTerms {
 double vp,vg,q,x,z,L,e;
 KorenTerms(double p,double g):vp(p),vg(g),q(std::sqrt(300.+p*p)),x(600.*(.01+g/q)),z(0.),L(0.),e(0.){
 if(quadraticKoren)L=korenSoftplus(x,z);
 else {z=std::exp(-std::abs(x));L=std::max(0.,x)+std::log1p(z);}
 e=p*L/600.;}
 double derivative(double R,double cr) const {
   double sig=(quadraticKoren)?z:x>=0?1./(1.+z):z/(1.+z);
   double de=(-R*L+vp*sig*600.*(-cr/q+vg*vp*R/(q*q*q)))/600.;
   return 2.8/1060.*korenPower<false>(e)*de-1.;
 }
};
inline double korenResidualDerivative(double vp,double vg,double R,double cr){
 if(vp<=0)return -1.;
 double q=std::sqrt(300.+vp*vp),x=600.*(.01+vg/q);
 double L=std::max(0.,x)+std::log1p(std::exp(-std::abs(x)));
 double sig=x>=0?1./(1.+std::exp(-x)):std::exp(x)/(1.+std::exp(x));
 double e=vp*L/600.;
 double de=(-R*L+vp*sig*600.*(-cr/q+vg*vp*R/(q*q*q)))/600.;
 return 2.8/1060.*korenPower<false>(e)*de-1.;
}
inline thread_local int aaTrial=0; inline constexpr int aaOrder=2;
struct AuditAA {
  double z1=0,z2=0,b0=0,b1=0,b2=0,a1=0,a2=0,lastDt=0,lastFc=0;int lastOrder=0;
  double run(double x,double dt,double fc){
    if(!aaTrial)return x;
    if(dt!=lastDt||fc!=lastFc||aaOrder!=lastOrder){
      double k=std::tan(3.141592653589793*std::min(fc*dt,.49));
      if(aaOrder==1){b0=b1=k/(1+k);b2=a2=0;a1=(k-1)/(k+1);}
      else{double d=1+1.414213562373095*k+k*k;b0=k*k/d;b1=2*b0;b2=b0;a1=2*(k*k-1)/d;a2=(1-1.414213562373095*k+k*k)/d;}
      z1=x*(1-b0);z2=x*(b2-a2);lastDt=dt;lastFc=fc;lastOrder=aaOrder;
    }
    double y=b0*x+z1;z1=b1*x-a1*y+z2;z2=b2*x-a2*y;return y;
  }
};
inline double aaInputFc(){return aaTrial==1?12000.:aaTrial==2?10000.:8000.;}
inline double aaStageFc(){return aaTrial==1?18000.:aaTrial==2?14000.:12000.;}
struct PreampStage { AuditAA aa;
 double brightHistory=0, gridHistory=0; double cath=0, coupling=0, peak=0, lastCurrent=0, plateFiltered=0, lastPlate=0,partialV=0.; bool init=false;
 // Local Koren differential plate conductance at the last solved operating point.
 // Retain cathode degeneration for unbypassed triodes; bypassed cathodes use the
 // fixed-cathode approximation already employed by Vintage's mixer.
 double plateSource(const StageSpec& s) const {
  auto tapSource=[&](double full){if(s.plateTapUpper<=0.||s.plateTapUpper>=s.rp)return full;const double g=std::max(0.,1./std::max(1.,full)-1./s.rp);return 1./(1./s.plateTapUpper+g/(1.+(s.rp-s.plateTapUpper)*g));};
  if(!init)return tapSource(nominalTriodeSource(s.rp,s.rk,s.ck));
  const double vp=lastPlate-cath,vg=gridHistory-cath;
  double gp,gm;
  if((realtimeOptTrial&2)&&vp>0.){
    KorenTerms a(vp,vg);
    const double sig=(quadraticKoren)?a.z:a.x>=0?1./(1.+a.z):a.z/(1.+a.z);
    const double scale=2.8/1060.*korenPower<false>(a.e);
    auto deriv=[&](double R,double cr){double de=(-R*a.L+vp*sig*600.*(-cr/a.q+vg*vp*R/(a.q*a.q*a.q)))/600.;return scale*de-1.;};
    gp=std::max(0.,-1.-deriv(1.,0.));gm=std::max(0.,-1.-deriv(0.,1.));
  }else{
    gp=std::max(0.,-1.-korenResidualDerivative(vp,vg,1.,0.));
    gm=std::max(0.,-1.-korenResidualDerivative(vp,vg,0.,1.));
  }
  const double degeneration=s.ck>0.?0.:s.rk;
  const double g=gp/(1.+degeneration*(gm+gp));
  return tapSource(1./(1./s.rp+g));
 }
 std::array<double,22> stageStaticKey{};std::array<double,9> stageStaticValues{};bool stageStaticReady=false;
 std::array<double,8> coeffKey{};bool coeffReady=false;double gc=0,gp=0,gr=0,gl=0,link=0,den=0,effective=0;
 double process(double in,double supply,double dt,const StageSpec& s,double pot=1.,double bright=0.,bool usePot=false,bool eco=false,double volume=1.,bool postEQ=false,bool rectoGain=false,double potR=1e6,int rectoStage=-1,int marshallStage=-1,bool marshallLow=false,bool peaveyPot=false,bool koren=false,double sourceR=0.,double extraGridLoad=0.,bool unifiedCathode=true,bool peakerAfterPot=false,double wiperShunt=0.,double inputShunt=0.,double postInputSeries=0.){
 in=aa.run(in,dt,aaStageFc());if(koren)eco=false;
 // Implicit coupling capacitor/grid leak and piecewise grid conduction.
 // Backward-Euler nodal solve: coupling cap, series peaker, pot and grid load.
 const std::array<double,22> staticKey={dt,s.potTrackOverride,potR,pot,s.potTopFixed,s.potBottomFixed,s.seriesR,s.stopR,s.rg,s.atten,s.peakC,bright,s.cc,s.rp,s.rk,s.ck,s.gridC,double(usePot),double(rectoGain),double(peaveyPot),double(peakerAfterPot),double((marshallStage+1)*32+(rectoStage+1)*2+int(marshallLow))};
 auto calcStatic=[&](){
 const double track=s.potTrackOverride>0.?s.potTrackOverride:potR;
 const double top=usePot?std::max(1.,track*(1.-pot)+s.potTopFixed):1.;
 const double bottom=usePot?std::max(1.,track*pot+s.potBottomFixed):1e12;
 const double fixed=s.seriesR>=0.?std::max(1.,s.seriesR):marshallStage==0?1.:marshallStage==1?(marshallLow?1.:470000.):marshallStage==2?470000.:rectoStage==2||rectoStage==3?1.:rectoGain?2200000.:std::max(1.,s.rg*(1./std::max(.001,s.atten)-1.));
 const double stopper=s.stopR>=0.?std::max(1.,s.stopR):marshallStage==0?68000.:marshallStage==1||marshallStage==2?1.:rectoStage==3?220000.:rectoStage==2||rectoGain?470000.:38000.;
 const double cp=s.peakC/dt, cb=usePot?bright/dt:0.;
 const double zp=1./(1./fixed+cp), zb=1./(1./top+cb+(peaveyPot?1e-6:0.)), zc=dt/s.cc;
 const double gstop=1./(stopper+(peakerAfterPot?zp:0.));

 // Nominal small-signal Miller approximation, 12AX7 mu=100, rp=62k.
 // Unbypassed cathode degeneration reduces effective voltage gain.
 const double av=nominalTriodeGain(s.rp,s.rk,s.ck);
 // Revised 12AX7 intrinsic capacitances; retain 0.7 pF grid stray and circuit-specific additions.
 const double cm=(s.gridC+1.6e-12+.7e-12+1.7e-12*(1.+av)+(rectoGain?20e-12:0.))/dt;

 return std::array<double,9>{1./zb,cp,cb,zp,zb,zc,gstop,cm,1./bottom};
 };
 std::array<double,9> sc;
 if(stageOptTrial&2){if(!stageStaticReady||std::memcmp(stageStaticKey.data(),staticKey.data(),staticKey.size()*sizeof(double))!=0){stageStaticValues=calcStatic();stageStaticKey=staticKey;stageStaticReady=true;}sc=stageStaticValues;}else sc=calcStatic();
 const double upperConductance=sc[0],cp=sc[1],cb=sc[2],zp=sc[3],zb=sc[4],zc=sc[5],gstop=sc[6],cm=sc[7];
 const double postHistory=peakerAfterPot?cp*peak*zp:0.;
 if(!init){coupling=in;peak=0;brightHistory=0;gridHistory=0;}
 // Backward-Euler companion for the capacitor across only one plate resistor.
 const bool partial=s.platePartialR>0.&&s.platePartialR<s.rp&&s.platePartialC>0.;
 const double partialZ=partial?1./(1./s.platePartialR+s.platePartialC/dt):0.;
 const double partialHistory=partial?partialZ*s.platePartialC/dt:0.;
 double loadR=s.rp,loadB=supply;
 auto solve=[&](double grid,double fixedCath,bool bypass){
 double lo=0,hi=std::max(0.,(loadB-(bypass?fixedCath:0.))/(loadR+(bypass?0.:s.rk)));
 auto residual=[&](double cur){double k=bypass?fixedCath:cur*s.rk;return (koren?marshallKoren(loadB-cur*loadR-k,grid-k):triodeCurrent(loadB-cur*loadR-k,grid-k))-cur;};
 constexpr double K=.0012/(1.125*1.0606601717798212);
 double k=bypass?fixedCath:0.;
 double u=std::max(0.,1.125+grid-k+2+(loadB-k-250)/100);
 double a=K*(loadR/100+(bypass?0.:s.rk*1.01));
 const double slopeFactor=loadR/100+(bypass?0.:s.rk*1.01);const double plateResistance=loadR+(bypass?0.:s.rk);
 double cur=std::clamp(lastCurrent,lo,hi);
 if(eco && std::abs(residual(cur))>2e-5)cur=std::clamp(K*triodeLoad.get(u,a),lo,hi);
 for(int n=0;n<24;++n){
 if((topologyOptTrial&4)&&koren){
  const double cathode=bypass?fixedCath:cur*s.rk;
  const double vp=loadB-cur*loadR-cathode;
  const KorenTerms terms(vp,grid-cathode);
  const double f=(vp<=0.?0.:2.*korenPower<true>(vp/600.*terms.L)/1060.)-cur;
  if(std::abs(f)<(eco?1e-8:1e-10))break;
  if(f>0)lo=cur;else hi=cur;
  const double d=vp<=0.?-1.:terms.derivative(plateResistance,bypass?0.:s.rk);
  const double next=d<0.?cur-f/d:(lo+hi)*.5;
  cur=next>lo&&next<hi?next:(lo+hi)*.5;
  continue;
 }
 double f=residual(cur);if(std::abs(f)<(eco?1e-8:1e-10))break;
 if(f>0)lo=cur;else hi=cur;
 double next;
 {
 double k=bypass?fixedCath:cur*s.rk;
 double vp=loadB-cur*loadR-k;
 double u=std::max(0.,1.125+grid-k+2+(vp-250)/100);
 double slope=1.5*K*std::sqrt(u)*slopeFactor*std::clamp(vp/10.,0.,1.);
 if(vp>0&&vp<10)slope+=K*u*std::sqrt(u)*plateResistance/10.;

 next=cur+f/(1+slope);if(koren){double eps=1e-8;double d=(residual(cur+eps)-f)/eps;next=d<0.?cur-f/d:(lo+hi)*.5;}
 }
 cur=(next>lo&&next<hi)?next:(lo+hi)*.5;
 }
 lastCurrent=cur;return cur;};
 if(!init){cath=solve(0,0,false)*s.rk;partialV=lastCurrent*s.platePartialR;init=true;}
 if(partial){loadR=s.rp-s.platePartialR+partialZ;loadB=supply-partialHistory*partialV;}
 const double gd=1./68000., threshold=cath+.5;
 // Separate pot wiper and grid; eliminate upstream series companions.
 const double shunt=inputShunt+(peaveyPot?1e-6:rectoStage==3?1./330000.:rectoGain?1./2200000.:0.);
 // Rectifier shunt belongs before the pot; eliminate that node first.
 const double upstream=1./(zc+(peakerAfterPot?0.:zp)+sourceR);
 const double upper=postInputSeries>0.?1./(zb+postInputSeries):upperConductance;
 // The extra resistor follows the shunt but precedes the pot and its
 // bright capacitor. Reduce that series branch with its history source.
 const double brightNorton=postInputSeries>0.?upper*zb*cb*brightHistory:cb*brightHistory;
 const double e0=in-coupling-(peakerAfterPot?0.:cp*peak*zp);
 const double d0=upstream+upper+shunt;
 const double wfeed=upper*(upstream+shunt)/d0;
 // Equivalent Norton source: upper capacitor history enters opposite nodes.
 const double rhsW=upper*(upstream*e0+brightNorton)/d0-brightNorton+gstop*postHistory;
 // Eliminate physical pad junction between wiper and original stopper.
 const bool wp=s.wiperPadR>0.&&s.wiperPadShunt>0.;
 const double gseries=wp?1./s.wiperPadR:0.,gshunt=wp?1./s.wiperPadShunt:0.;
 const double junction=gseries+gshunt+gstop;
 const double mutual=wp?gseries*gstop/junction:gstop;
 const double wload=wp?gseries*(gshunt+gstop)/junction:gstop;
 const double gridload=wp?gstop*(gseries+gshunt)/junction:gstop;
 const double rhsPadW=rhsW+(mutual-gstop)*postHistory;
 const double dw=wfeed+sc[8]+wload+wiperShunt;
 const double gg=extraGridLoad+(rectoStage==3||marshallStage==1?0.:1./s.rg)+cm+gridload-mutual*mutual/dw;
 const double rhsG=cm*gridHistory+mutual*rhsPadW/dw-gridload*postHistory;
 double vg=rhsG/gg;
 if(vg>threshold)vg=(rhsG+gd*threshold)/(gg+gd);
 const double w=(rhsPadW+mutual*vg)/dw;
 const double n=(upstream*e0+upper*w+brightNorton)/d0;
 const double current=upstream*(e0-n);
 coupling+=current*zc;
 const double padNode=wp?(gseries*w+gstop*(vg+postHistory))/junction:w;
 peak=((peakerAfterPot?gstop*(padNode-vg-postHistory):current)+cp*peak)*zp;
 brightHistory=postInputSeries>0.?n-w-postInputSeries*(upper*(n-w)-brightNorton):n-w;
 gridHistory=vg;
 // Experimental: reuse previous current as the implicit solver seed rather than solving fixed cathode first.
 double i=((topologyOptTrial&8)&&s.ck>0&&!eco&&unifiedCathode)?lastCurrent:solve(vg,cath,s.ck>0);
 if(s.ck>0 && eco){
 // Eliminate the implicit capacitor unknown analytically: cath = base + effectiveR * current.
 const double h=dt/s.ck, den=1+h/s.rk, base=cath/den, effectiveR=h/den;
 const double R=loadR+effectiveR;
 constexpr double K=.0012/(1.125*1.0606601717798212);
 const double u=1.125+vg-base+2+(loadB-base-250)/100;
 const double slopeU=loadR/100+1.01*effectiveR;
 double lo=0,hi=std::max(0.,(loadB-base)/R);i=std::clamp(i,lo,hi);
 for(int n=0;n<24;++n){
 double vp=loadB-base-R*i,w=std::max(0.,u-slopeU*i),root=std::sqrt(w),knee=std::clamp(vp/10.,0.,1.);
 double f=K*w*root*knee-i;if(std::abs(f)<1e-8)break;
 if(f>0)lo=i;else hi=i;
 double derivative=1+1.5*K*root*slopeU*knee;
 if(vp>0&&vp<10)derivative+=K*w*root*R/10.;
 double trial=i+f/derivative;i=(trial>lo&&trial<hi)?trial:(lo+hi)*.5;
 }
 cath=base+effectiveR*i;lastCurrent=i;
 }else if(s.ck>0 && unifiedCathode){
   const double h=dt/s.ck, den=1+h/s.rk, base=cath/den, cr=h/den, R=loadR+cr;
   double lo=0.,hi=std::max(0.,(loadB-base)/R);
   i=std::clamp(lastCurrent,lo,hi);
   for(int n=0;n<24;++n){
     double vp=loadB-base-R*i, g=vg-base-cr*i;
     const bool reuseKoren=(stageOptTrial&1)&&koren&&vp>0.;
     double qShared=0.,xShared=0.,zShared=0.,lShared=0.;
     double current;
     if(reuseKoren){qShared=std::sqrt(300.+vp*vp);xShared=600.*(.01+g/qShared);if(quadraticKoren)lShared=korenSoftplus(xShared,zShared);else{zShared=std::exp(-std::abs(xShared));lShared=std::max(0.,xShared)+std::log1p(zShared);}current=2.*korenPower<true>(vp/600.*lShared)/1060.;}
     else current=koren?marshallKoren(vp,g):triodeCurrent(vp,g);
     double f=current-i;
     if(std::abs(f)<1e-10)break;
     if(f>0)lo=i;else hi=i;
     double d=-1.;
     if(koren&&vp>0){
       double q=reuseKoren?qShared:std::sqrt(300.+vp*vp),x=reuseKoren?xShared:600.*(.01+g/q);
       double L=reuseKoren?lShared:std::max(0.,x)+std::log1p(std::exp(-std::abs(x)));
       double sig=reuseKoren?((quadraticKoren)?zShared:x>=0?1./(1.+zShared):zShared/(1.+zShared)):(x>=0?1./(1.+std::exp(-x)):std::exp(x)/(1.+std::exp(x)));
       double e=vp*L/600.;
       double de=(-R*L+vp*sig*600.*(-cr/q+g*vp*R/(q*q*q)))/600.;
       d+=2.8/1060.*korenPower<false>(e)*de;
     }else if(!koren){
       constexpr double K=.0012/(1.125*1.0606601717798212);
       double u=std::max(0.,1.125+g+2+(vp-250)/100),root=std::sqrt(u);
       d-=1.5*K*root*(cr+R/100)*std::clamp(vp/10.,0.,1.);
       if(vp>0&&vp<10)d-=K*u*root*R/10.;
     }
     double next=d<0?i-f/d:(lo+hi)*.5;
     i=next>lo&&next<hi?next:(lo+hi)*.5;
   }
   cath=base+cr*i;lastCurrent=i;
  }else if(s.ck>0){
 // Implicit cathode capacitor update; monotonic current decreases with cathode voltage.
 double h=dt/s.ck, old=cath, lo=0,hi=std::max(old,loadB);
 const double cathDen=1+h/s.rk;double next=std::clamp((old+h*i)/cathDen,lo,hi);
 for(int n=0;n<16;++n){
 i=solve(vg,next,true);double f=old+h*i-next*cathDen;
 if(std::abs(f)<1e-7)break;
 if(f>0)lo=next;else hi=next;
 double trial=(old+h*i)/cathDen;
 next=(trial>lo&&trial<hi)?trial:(lo+hi)*.5;
 }
 cath=next;i=solve(vg,cath,true);
 }else cath=i*s.rk;
 double plate=loadB-i*loadR;if(partial)partialV=partialZ*i+partialHistory*partialV;lastPlate=plate;const double plateTau=s.plateC>0.? (s.rp*62000./(s.rp+62000.))*s.plateC : (s.rk==39000&&s.rp==100000&&!s.suppressImplicitColdPlate?100000*1e-9:0.);if(plateTau>0.){if(plateFiltered==0)plateFiltered=plate;plateFiltered+=(dt/(dt+plateTau))*(plate-plateFiltered);return s.plateTapUpper>0.?supply+(plateFiltered-supply)*s.plateTapUpper/s.rp:plateFiltered;}return s.plateTapUpper>0.?supply+(plate-supply)*s.plateTapUpper/s.rp:plate;
 }
};
// AC50 OS/072-inspired circuit, independent implementation. Custom/Hot are provisional modifications.
struct AC50Controls {int clean=1,solver=0,architecture=0,order=0,coupling=3,coupling2=2,tight=0,peak=0,extraR=2,extraC=2,smooth=2;int finalTightMode=0;bool brilliance=false,masterBypass=true,lateTight=false,saturate=true,turbo=false;int lowMidDrive=0;std::array<int,2> bright{0,2},shift{1,1},depth{2,2},eq{0,0},bypass{0,0};int strayTone=5;double strayEdge=.5,strayLevel=.5,boutiqueMidR=10000.;double masterPosition=.25,bass2=.5,treble2=.5,trialSeries=0.,trialFinalSeries=0.;bool trialBypassNormal=false,trialOriginalOff=false,trialDiamondDrive=true,trialDiamondV1=true,trialDiamond10Pct=true;};
struct AC50EQ {
 double h[3]{};
 bool eliminationReady=false;double eliminationKey[11]{},divisors[6]{},factors[6][6]{};int swaps[6]{};
 double process(double in,double dt,double bass,double treble,int shift,int depth,int mode,double bassCap=22e-9,double slopeR=100000.,double outputSeries=0.,int midBoost=0,double masterPos=-1.,double boutiqueMidR=-1.){
 const double pot=mode==5?100000.:1e6,series=mode==5?220000.:470000.;
 const double pos=masterPos<0.?1.:(mode==5?masterPos:audioPot(masterPos)),lo=std::max(1.,pot*pos),hi=std::max(1.,pot*(1.-pos)),sh=lo*1e6/(lo+1e6);
 const double outputLoad=masterPos<0.?(mode>=5?1e6:1.47e6):series+hi+sh,masterRatio=masterPos<0.?1.:sh/outputLoad;
 if(mode==3)return in*outputLoad/(outputLoad+outputSeries)*masterRatio;
 const double ct[]={33e-12,47e-12,56e-12,68e-12},rm[]={5600,6800,8200,10000,12000};
 const double trebleCap=midBoostCap(ct[std::clamp(shift,0,3)],midBoost,true);
 const double midR=mode==5&&boutiqueMidR>0.?std::clamp(boutiqueMidR,100.,25000.):rm[std::clamp(depth,0,4)];
 double a[6][7]{};
 const bool replay=(realtimeOptTrial&4)!=0;
 double key[]={dt,bass,treble,trebleCap,double(depth),double(mode),bassCap,slopeR,outputSeries,outputLoad,midR};
 if(replay&&eliminationReady&&std::equal(key,key+11,eliminationKey)){
  // On a cache hit only the source and capacitor histories change.
  const double it=(1./(68000.+dt/trebleCap))*h[0];
  const double ib=(bassCap/dt)*h[1],im=(22e-9/dt)*h[2];
  a[5][6]=in/600.-it;
  a[1][6]=it;
  a[0][6]=ib+im;
  a[2][6]=-ib;
  a[3][6]=-im;
  for(int k=0;k<6;++k){std::swap(a[k][6],a[swaps[k]][6]);a[k][6]/=divisors[k];for(int i=0;i<6;++i)if(i!=k)a[i][6]-=factors[k][i]*a[k][6];}
 }else{
  if(replay)eliminationReady=false;
 auto stamp=[&](int i,int j,double g,double rhs=0.){if(i>=0){a[i][i]+=g;a[i][6]+=rhs;}if(j>=0){a[j][j]+=g;a[j][6]-=rhs;}if(i>=0&&j>=0){a[i][j]-=g;a[j][i]-=g;}};
 auto cap=[&](int i,int j,double c,int k,double src=0.){double g=c/dt;stamp(i,j,g,g*(h[k]+src));};
 stamp(5,-1,1./600.,in/600.);stamp(0,5,1./slopeR);{double g=1./(68000.+dt/trebleCap);stamp(1,5,g,g*h[0]);}cap(0,2,bassCap,1);cap(0,3,22e-9,2);
 double b=audioPot(bass);stamp(2,3,1./(100+1e6*b));if(mode==0||mode>=4)stamp(3,-1,1./(100+1e6*(1-b)+(mode>=4?10000.:0.)));if(mode!=2)stamp(3,-1,1./midR);else if(mode==2) {const double hotDepth[]={15000.,20000.,26000.,33000.,42000.};stamp(3,-1,1./hotDepth[std::clamp(depth,0,4)]);}if(mode==1)stamp(2,-1,1./1e6);
 stamp(1,4,1./(100+1e6*(1-treble)));stamp(4,2,1./(100+1e6*treble));stamp(4,-1,1./(outputLoad+outputSeries));
  for(int k=0;k<6;++k){int p=k;for(int j=k+1;j<6;++j)if(std::abs(a[j][k])>std::abs(a[p][k]))p=j;for(int j=k;j<7;++j)std::swap(a[k][j],a[p][j]);double d=a[k][k];if(std::abs(d)<1e-15)return 0.;if(replay){swaps[k]=p;divisors[k]=d;}for(int j=k;j<7;++j)a[k][j]/=d;for(int i=0;i<6;++i)if(i!=k){double f=a[i][k];if(replay)factors[k][i]=f;for(int j=k;j<7;++j)a[i][j]-=f*a[k][j];}}
  if(replay){std::copy(key,key+11,eliminationKey);eliminationReady=true;}
 }
 {double z=dt/trebleCap;h[0]+=(a[1][6]-a[5][6]-h[0])*z/(68000.+z);}h[1]=a[0][6]-a[2][6];h[2]=a[0][6]-a[3][6];return a[4][6]*outputLoad/(outputLoad+outputSeries)*masterRatio;
 }
};
// AC50-specific coupling and volume network. Backward Euler, explicit source and shunt loads.
struct AC50Link {
 struct Network {
  double gp,gb,geCap,z0,z1,z2,z3,zu,gu,zup,zt,g,gw,ge,cm;
 } network{};
 std::array<double,17> networkKey{};
 bool networkReady=false;
 double charge=0,brightCharge=0,peakCharge=0,gridHistory=0,upBrightCharge=0,edgeCharge=0;bool ready=false;
 double process(double in,double dt,double cap,double pos,double bright,double series,double shunt,double gridLeak,double cath,double peaker=0.,double potR=470000.,double sourceR=38000.,double miller=153e-12,double upPos=-1.,double upBright=0.,double trackShunt=0.,double edgeR=0.,double edgeC=0.,double gridStop=33000.){
 if(!ready){charge=in;ready=true;}
 // Source -> coupling cap -> source resistance -> series resistor (peaker)
 // -> volume upper leg (bright cap) -> grid, lower pot and grid leak.
 // Rebuild on any component, wiper, source impedance or time-step change.
 const std::array<double,17> key{dt,cap,pos,bright,series,shunt,gridLeak,peaker,potR,
                                  sourceR,miller,upPos,upBright,trackShunt,edgeR,edgeC,gridStop};
 if(!networkReady || std::memcmp(networkKey.data(),key.data(),key.size()*sizeof(double))!=0){
  double gc=cap/dt,gp=peaker/dt,gb=bright/dt;
  double gs=1./std::max(1.,sourceR),gr=1./std::max(1.,series),gt=1./std::max(1.,potR*(1-pos));
  const double geCap=edgeC>0.?1./(std::max(1.,edgeR)+dt/edgeC):0.;
  double gl=1./std::max(1.,potR*pos)+1./gridLeak+(shunt>0?1./shunt:0.)+geCap;
  // Reduce series companion branches to equivalent Norton source.
  double z0=1./gc,z1=1./gs,z2=1./(gr+gp),z3=1./(gt+gb);
  const double zu=upPos>=0.?1./(1./std::max(1.,potR*(1-upPos))+upBright/dt):0.;
  const double gu=upPos>=0.?1./std::max(1.,potR*upPos):0.;
  const double zup=z0+z1+zu;
  const bool shunted=trackShunt>0.&&upPos<0.;
  const double zt=shunted?1./(1./(z0+z1+z2)+1./trackShunt):0.;
  const double g=shunted?1./(zt+z3):1./((upPos>=0.?1./(1./zup+gu):z0+z1)+z2+z3);
  const double gw=g+gl;
  network={gp,gb,geCap,z0,z1,z2,z3,zu,gu,zup,zt,g,gw,1./(gridStop+1./gw),miller/dt};
  networkKey=key;
  networkReady=true;
 }
 const auto& [gp,gb,geCap,z0,z1,z2,z3,zu,gu,zup,zt,g,gw,ge,cm]=network;
 double emf=in-charge-gp*peakCharge*z2-gb*brightCharge*z3;
 // Optional upstream passive volume: reduce its loaded wiper to Thevenin form.
 double eu=0.,eup=0.;
 if(upPos>=0.){double bu=upBright/dt;eup=in-charge-bu*upBrightCharge*zu;double a=1./zup+gu;eu=(eup/zup)/a;emf=eu-gp*peakCharge*z2-gb*brightCharge*z3;}
 // Fixed outer-terminal shunt: reduce source and track-input node before upper pot leg.
 if(trackShunt>0.&&upPos<0.){
 const double z=z0+z1+z2, e=in-charge-gp*peakCharge*z2;
 const double et=e*zt/z;
 const double drive=g*(et-gb*brightCharge*z3)+geCap*edgeCharge;
 const double stop=gridStop,rhs=ge*drive/gw+cm*gridHistory,den=ge+cm,threshold=cath+.5;
 double v=rhs/den;
 if(v>threshold){double lo=threshold,hi=v;for(int j=0;j<16;++j){double u=std::max(0.,v-threshold),root=std::sqrt(u),f=den*v+u*root/102000.-rhs;if(std::abs(f)<1e-11)break;if(f>0)hi=v;else lo=v;double next=v-f/(den+1.5*root/102000.);v=next>lo&&next<hi?next:(lo+hi)*.5;}}
 const double w=(drive+v/stop)/(gw+1./stop),i=g*(et-gb*brightCharge*z3-w),top=et-i*zt,inputI=(e-top)/z;
 if(edgeC>0.)edgeCharge+=geCap*(w-edgeCharge)*dt/edgeC;
 charge+=inputI*z0;peakCharge=(inputI+gp*peakCharge)*z2;brightCharge=(i+gb*brightCharge)*z3;gridHistory=v;return v;
 }
 double drive=g*emf+geCap*edgeCharge;
 // Separate wiper and grid nodes; provisional nonlinear grid current.
 const double stop=gridStop, vw=drive/gw;
 const double rhs=ge*vw+cm*gridHistory, den=ge+cm, threshold=cath+.5;
 double v=rhs/den;
 if(v>threshold){
   double lo=threshold,hi=v;
   for(int j=0;j<16;++j){
     double u=std::max(0.,v-threshold), root=std::sqrt(u);
     double ig=u*root/102000., f=den*v+ig-rhs;
     if(std::abs(f)<1e-11)break;
     if(f>0)hi=v;else lo=v;
     double next=v-f/(den+1.5*root/102000.);
     v=(next>lo&&next<hi)?next:(lo+hi)*.5;
   }
 }
 const double w=(drive+v/stop)/(gw+1./stop);
 if(edgeC>0.)edgeCharge+=geCap*(w-edgeCharge)*dt/edgeC;
 double i=g*(emf-w);double inputI=i;if(upPos>=0.){double wu=eu-i/(1./zup+gu);inputI=(eup-wu)/zup;upBrightCharge=(inputI+(upBright/dt)*upBrightCharge)*zu;}charge+=inputI*z0;peakCharge=(i+gp*peakCharge)*z2;brightCharge=(i+gb*brightCharge)*z3;gridHistory=v;return v;
 }
};
struct AC50Triode { AuditAA aa;
 double cath=0,plate=0,follower=0,current=0;bool ready=false;
 // Warm-started safeguarded Newton solve, with analytic derivative of the existing triode law.
 bool useKoren=false;
 double solveCurrent(double grid,double supply,double base,double resistance,double cathR,double guess){
 if(useKoren){
  double lo=0.,hi=std::max(0.,(supply-base)/resistance),i=std::clamp(guess,lo,hi);
  for(int j=0;j<24;++j){
   const double vp=supply-base-resistance*i,vg=grid-base-cathR*i;
   const KorenTerms terms(vp,vg);
   // Preserve marshallKoren's operation order for the current.
   const double f=(vp<=0.?0.:2.*korenPower<true>(vp/600.*terms.L)/1060.)-i;
   if(std::abs(f)<1e-10)break;
   if(f>0)lo=i;else hi=i;
   const double slope=vp<=0.?-1.:terms.derivative(resistance,cathR);
   const double next=i-f/slope;
   i=next>lo&&next<hi?next:(lo+hi)*.5;
  }
  return i;
 }
 constexpr double K=.0012/(1.125*1.0606601717798212);
 double lo=0,hi=std::max(0.,(supply-base)/resistance),i=std::clamp(guess,lo,hi);
 for(int n=0;n<16;++n){double vp=supply-base-resistance*i,vg=grid-base-cathR*i,u=std::max(0.,1.125+vg+2+(vp-250)/100),root=std::sqrt(u),knee=std::clamp(vp/10.,0.,1.);double f=K*u*root*knee-i;if(std::abs(f)<1e-10)break;if(f>0)lo=i;else hi=i;double d=1+1.5*K*root*(cathR+resistance/100)*knee;if(vp>0&&vp<10)d+=K*u*root*resistance/10.;double next=i+f/d;i=next>lo&&next<hi?next:(lo+hi)*.5;}return i;
 }
 double process(double grid,double supply,double dt,double rk,double ck,bool driveFollower=false,bool coupled=false,double rp=100000.,double followerR=56000.,double eqG=0.,double eqHistory=0.,double eqDC=0.,bool coupledKoren=false){
 grid=aa.run(grid,dt,aaStageFc());if(!ready){current=solveCurrent(0,supply,0,rp+rk,rk,0);cath=current*rk;plate=supply-current*100000.;follower=plate;ready=true;}
 double base=0,cr=rk;if(ck>0){double h=dt/ck,den=1+h/rk;base=cath/den;cr=h/den;}
 // Default: original independent gain-stage and follower approach.
 current=solveCurrent(grid,supply,base,rp+cr,cr,current);
 double p=supply-rp*current;
 if(driveFollower){
 auto tube=[&](double vp,double vg){return coupledKoren?marshallKoren(vp,vg):triodeCurrent(vp,vg);};
 auto follow=[&](double v,double guess){double lo=0,hi=supply,k=std::clamp(guess,lo,hi);for(int j=0;j<12;++j){double gi=coupled?std::max(0.,v-k-.5)/68000.:0.;double f=tube(supply-k,v-k)+gi-k/followerR-eqG*(k-eqDC)-eqHistory;if(std::abs(f)<1e-10)break;if(f>0)lo=k;else hi=k;double eps=.01,d=(tube(supply-k-eps,v-k-eps)-tube(supply-k,v-k))/eps-1./followerR-eqG-(gi>0?1./68000.:0.);double next=k-f/d;k=next>lo&&next<hi?next:(lo+hi)*.5;}return k;};
 follower=follow(p,follower);
 if(coupled){ // Solve plate KCL including follower grid current, warm-started.
 double lo=0,hi=supply;
 for(int j=0;j<12;++j){follower=follow(p,follower);double ig=std::max(0.,p-follower-.5)/68000.;double k=base+cr*current;double ip=tube(p-k,grid-k);double residual=(supply-p)/rp-ip-ig;if(std::abs(residual)<1e-9){current=ip;break;}if(residual>0)lo=p;else hi=p;double eps=.01;double f2=follow(std::min(supply,p+eps),follower);double ig2=std::max(0.,p+eps-f2-.5)/68000.;double d=-1./rp-(tube(p+eps-k,grid-k)-ip)/eps-(ig2-ig)/eps;double next=p-residual/d;p=next>lo&&next<hi?next:(lo+hi)*.5;current=ip;}follower=follow(p,follower);current=std::max(0.,(supply-p)/rp-std::max(0.,p-follower-.5)/68000.);
 }
 }
 cath=base+cr*current;plate=p;return driveFollower?follower:plate;
 }
};
// Dual-channel passive tone networks with a shared 470k mixer and 1M termination.
struct AC50PassiveMixer {
 double h[2][3]{}, inverse[15][15]{}, key[10]{}; bool ready=false;
 double process(double x,double y,double dt,double b1,double t1,double b2,double t2,const AC50Controls& c,int boost){
  const double ct[]={33e-12,47e-12,56e-12,68e-12}, rm[]={5600,6800,8200,10000,12000}, hot[]={15000,20000,26000,33000,42000};
  double tc[2]={midBoostCap(ct[std::clamp(c.shift[0],0,3)],boost,true),midBoostCap(ct[std::clamp(c.shift[1],0,3)],boost,true)};
  const double pos=audioPot(c.masterPosition),lo=std::max(1.,1e6*pos),hi=std::max(1.,1e6*(1.-pos)),sh=lo*1e6/(lo+1e6);
  double k[]={dt,b1,t1,b2,t2,tc[0],tc[1],double(c.depth[0]+8*c.eq[0]),double(c.depth[1]+8*c.eq[1]),c.masterBypass?-1.:pos};
  bool rebuild=!ready||!std::equal(k,k+10,key);
  double rhs[15]{},v[15]{};
  if(!rebuild){
   // The inverse already includes both channel loads and the master.
   // Rebuild just the two input sources and six capacitor companions.
   rhs[0]=x/600.;rhs[7]=y/600.;
   for(int n=0;n<2;++n)if(c.eq[n]!=3){
    const int o=n*7;
    const double it=tc[n]/dt*h[n][0],ib=22e-9/dt*h[n][1],im=22e-9/dt*h[n][2];
    rhs[o+6]=it;rhs[o+2]=-it;rhs[o+1]=ib+im;rhs[o+3]=-ib;rhs[o+4]=-im;
   }
  }else{
  double a[15][15]{};
  auto stamp=[&](int i,int j,double g,double z=0.){if(i>=0)rhs[i]+=z;if(j>=0)rhs[j]-=z;if(i>=0)a[i][i]+=g;if(j>=0)a[j][j]+=g;if(i>=0&&j>=0){a[i][j]-=g;a[j][i]-=g;}};
  auto res=[&](int i,int j,double r){stamp(i,j,1./r);};
  double src[]={x,y},bass[]={audioPot(b1),audioPot(b2)},treble[]={t1,t2};
  for(int n=0;n<2;++n){int o=n*7,mode=c.eq[n];stamp(o,-1,1./600.,src[n]/600.);
   if(mode==3){res(o,14,470000.);for(int j=1;j<7;++j)res(o+j,-1,1.);continue;}
   res(o,o+1,100000.);res(o,o+6,0.01);
   stamp(o+6,o+2,tc[n]/dt,tc[n]/dt*h[n][0]);stamp(o+1,o+3,22e-9/dt,22e-9/dt*h[n][1]);stamp(o+1,o+4,22e-9/dt,22e-9/dt*h[n][2]);
   res(o+3,o+4,100.+1e6*bass[n]);if(mode==0)res(o+4,-1,100.+1e6*(1.-bass[n]));if(mode==1)res(o+3,-1,1e6);
   // Resolve the index before selecting the table. GCC 14 can miscompile the conditional array subscript.
   const int depth=std::clamp(c.depth[n],0,4);
   res(o+4,-1,mode==2?hot[depth]:rm[depth]);
   res(o+2,o+5,100.+1e6*(1.-treble[n]));res(o+5,o+3,100.+1e6*treble[n]);res(o+5,14,470000.);
  }
  res(14,-1,c.masterBypass?1e6:hi+sh);
  double m[15][30]{};for(int i=0;i<15;++i){for(int j=0;j<15;++j)m[i][j]=a[i][j];m[i][15+i]=1.;}
   for(int i=0;i<15;++i){int p=i;for(int j=i+1;j<15;++j)if(std::abs(m[j][i])>std::abs(m[p][i]))p=j;for(int j=0;j<30;++j)std::swap(m[i][j],m[p][j]);double d=m[i][i];if(std::abs(d)<1e-18)return 0.;for(int j=0;j<30;++j)m[i][j]/=d;for(int j=0;j<15;++j)if(j!=i){double f=m[j][i];for(int l=0;l<30;++l)m[j][l]-=f*m[i][l];}}
   for(int i=0;i<15;++i)for(int j=0;j<15;++j)inverse[i][j]=m[i][15+j];std::copy(k,k+10,key);ready=true;
  }
  for(int i=0;i<15;++i)for(int j=0;j<15;++j)v[i]+=inverse[i][j]*rhs[j];
  for(int n=0;n<2;++n)if(c.eq[n]!=3){int o=n*7;h[n][0]=v[o+6]-v[o+2];h[n][1]=v[o+1]-v[o+3];h[n][2]=v[o+1]-v[o+4];}return v[14]*(c.masterBypass?1.:sh/(hi+sh));
 }
};
// EF86 reduced-order pentode law calibrated to DC30 nominal 320V rail,
// 125V plate, ~60V screen, 0.59mA plate. Screen/cathode capacitors
// are solved implicitly; measured tube curves remain a validation target.
struct EF86Stage {
 AuditAA aa; double cath=0.,screen=0.,current=0.;bool ready=false;
 double process(double grid,double rail,double dt){
  grid=aa.run(grid,dt,aaStageFc());
  constexpr double rp=330000.,rs=2200000.,rk=2200.,ck=25e-6,cs=.1e-6;
  const double kc=ready?dt/ck:rk*1e6,ks=ready?dt/cs:rs*1e6;
  const double kR=kc/(1.+kc/rk),sR=ks/(1.+ks/rs);
  const double kb=cath/(1.+kc/rk),sb=(screen+ks*rail/rs)/(1.+ks/rs);
  double lo=0.,hi=std::max(0.,rail/rp);
  for(int j=0;j<24;++j){
   double i=(lo+hi)*.5,k=kb+kR*1.2*i,g2=std::max(0.,sb-sR*.2*i-k);
   double p=std::max(0.,rail-rp*i-k),u=std::max(0.,grid-k+g2/20.);
   double law=.00034*u*std::sqrt(u)*std::clamp(p/std::max(8.,g2*.25),0.,1.);
   if(law>i)lo=i;else hi=i;
  }
  current=(lo+hi)*.5;cath=kb+kR*1.2*current;screen=std::max(0.,sb-sR*.2*current);ready=true;
  return rail-rp*current;
 }
};
// AC-coupled passive output volume: separate cap and bright-cap histories,
// no spurious ground-referenced triode grid clamp before a biased PI.
struct BoutiqueOutput {
 double charge=0.,brightCharge=0.;bool ready=false;
 double process(double input,double dt,double cap,double pos,double pot,double source,double bright,double load,double shunt=0.){
  if(!ready){charge=input;ready=true;}
  const double z=source+dt/cap,gb=bright/dt,up=1./(1./std::max(1.,pot*(1.-pos))+gb);
  const double down=1./(1./std::max(1.,pot*pos)+1./load+(shunt>0.?1./shunt:0.));
  const double i=(input-charge-gb*brightCharge*up)/(z+up+down);
  charge+=i*dt/cap;brightCharge=(i+gb*brightCharge)*up;return i*down;
 }
};
struct AC50Preamp {
 EF86Stage ef86;BoutiqueOutput boutiqueOut,normalOut;SupplyNetwork<3> boutiqueHT;
 AC50PassiveMixer passiveMixer;
 SupplyNetwork<2> normalHT; SupplyNetwork<1> brilliantHT;
 std::array<AC50Triode,5> s{};std::array<AC50Link,5> links{};std::array<AC50EQ,2> eq{};double dc[2]{},mixDC=0,extraPlate=0,strayNormal=0;bool satActive=true;int midActive=0;int active=-1,order=-1,solver=-1;
 double process(double input,double supply,double dt,double g1,double g2,double b1,double t1,const AC50Controls& c,bool eco,int korenMask=0,int midBoost=0){
 (void)eco;if(active!=c.architecture||order!=c.order||solver!=c.solver||(c.architecture==2&&(satActive!=c.saturate||midActive!=c.lowMidDrive))){*this=AC50Preamp{};active=c.architecture;order=c.order;solver=c.solver;satActive=c.saturate;midActive=c.lowMidDrive;}
 for(int j=0;j<5;++j)s[j].useKoren=(korenMask&(1<<j))!=0;
 const double caps[]={0,47e-12,100e-12,120e-12,220e-12,470e-12,680e-12,1e-9,2.2e-9,4.7e-9,5e-9},cc[]={470e-12,1e-9,2.2e-9,4.7e-9,10e-9,22e-9,47e-9},ck[]={0,0,.68e-6,4.7e-6,22e-6},r[]={820,1500,2700,3000,10000},ec[]={0,.68e-6,1e-6,4.7e-6,22e-6},pk[]={0,220e-12,470e-12,680e-12,1e-9,2.2e-9};
 // Separate nominal rail nodes; scale together with existing preamp supply.
 // OS/072 branch resistances; filter capacitances provisional pending drawing verification.
 const double upstream=supply;
 auto idle=[&](int slot,double rail,double rk,double rp){return s[slot].solveCurrent(0.,rail,0.,rp+rk,rk,0.);};
 auto inputLoad=[&](int slot,double rp=100000.){return s[slot].ready?s[slot].current:idle(slot,300.,(c.architecture==0&&slot==1)?1500.:2700.,rp);};
 auto driverLoad=[&](int slot){return s[slot].ready?s[slot].current+s[slot].follower/56000.:idle(slot,390.,1500.,100000.)+250./56000.;};
 const bool boutique=c.architecture==3;const bool dual=c.architecture==0,skip=c.architecture==2&&(c.trialBypassNormal||!c.saturate);
 double low=boutique?2.*(s[0].ready?s[0].current:idle(0,300.,1500.,440000.)):inputLoad(0,c.architecture==2&&c.trialDiamondV1?220000.:100000.)+(skip?0.:inputLoad(1,c.architecture==2?(c.trialDiamondV1?100000.:82000.):c.architecture==0?220000.:100000.));
 double extra=c.architecture==2?(s[4].ready?s[4].current:s[4].solveCurrent(0.,390.,0.,100000.+r[c.extraR],r[c.extraR],0.)):0.;
 normalHT.advance(upstream,dt,{10000.,22000.},{16e-6,16e-6},{driverLoad(2)+extra,low});
 brilliantHT.advance(upstream,dt,{10000.},{16e-6},{dual?driverLoad(3):0.});
 double rail1=std::max(50.,normalHT.voltage[1]),rail2=std::max(50.,normalHT.voltage[0]);
 auto inputStage=[&](int slot,int n,double v){const bool classicBrilliant=dual&&n==1;return s[slot].process(v,rail1,dt,classicBrilliant?1500.:2700.,(classicBrilliant||(c.architecture==2&&c.trialDiamondV1))&&c.bypass[n]==0?25e-6:ck[c.bypass[n]],false,false,(classicBrilliant||(c.architecture==2&&c.trialDiamondV1))?220000.:100000.);};
 auto driver=[&](int slot,double v){return s[slot].process(v,slot==3?std::max(50.,brilliantHT.voltage[0]):rail2,dt,1500.,c.architecture!=2?25e-6:0.,true,c.solver==1);};
 // Final Tight alone releases the post-EQ ladder (Trial 7).
 const int finalPosition=std::clamp(c.finalTightMode,0,3);
 const double outputSeries=c.architecture==2?(250000.-50000.*finalPosition):0.;
 auto tone=[&](int n,double v,double b,double t){if(dc[n]==0)dc[n]=v;dc[n]+=dt/(.022+dt)*(v-dc[n]);return eq[n].process(v-dc[n],dt,b,t,c.shift[n],c.depth[n],c.eq[n],c.architecture==2?(c.finalTightMode==3?47e-9:c.finalTightMode==2?39e-9:c.finalTightMode==1?33e-9:27e-9):22e-9,c.architecture==2?(c.finalTightMode>=2?86000.:c.finalTightMode==1?91000.:95000.):100000.,outputSeries,midBoost,c.masterBypass?-1.:c.masterPosition);};
 auto diamondTaper=[&](double p){return c.architecture==2&&c.trialDiamond10Pct?audioPot(p):ac50AudioPot(p);};
 auto link=[&](int slot,double v,double cap,double pot,double bright,double series,double shunt,double leak,int dest,double peaker=0.){return links[slot].process(v,dt,cap,(c.architecture==0?audioPot(pot):diamondTaper(pot)),bright,series,shunt,leak,s[dest].cath,peaker);};
 if(c.architecture==3||c.architecture==4){
  for(auto& tube:s)tube.useKoren=true;
  const bool hot=c.architecture==4;
  // Separate RC rails based on DZ30 and Stray Cat layouts.
  const double i0=s[0].ready?s[0].current:.001,i1=s[1].ready?s[1].current:.001;
  const double i2=s[2].ready?s[2].current:.001,i3=s[3].ready?s[3].current:.001;
  boutiqueHT.advance(upstream,dt,{22000.,22000.,22000.},{33e-6,22e-6,22e-6},
   {hot?i3+s[3].follower/56000.:i2+s[2].follower/56000.,hot?i1+i2:ef86.current*1.2,hot?i0+s[4].current:2.*i0});
  const double a=std::max(50.,boutiqueHT.voltage[2]),b=std::max(50.,boutiqueHT.voltage[1]),d=std::max(50.,boutiqueHT.voltage[0]);
  if(hot){
   double p=s[0].process(input,a,dt,1500.,25e-6,false,false,220000.);
   // Stray Cat gain: 470k across the track, 1.5nF from wiper to ground, 470k series grid stopper.
   double g=links[0].process(p,dt,1.5e-9,audioPot(g1),0.,0.,0.,1e6,s[1].cath,0.,250000.,38000.,153e-12,-1.,0.,470000.,0.,1.5e-9,470000.);
   p=s[1].process(g,b,dt,1500.,.1e-6,false,false,220000.);
   // Edge is a capacitor and rheostat to ground, not another volume pot.
   g=links[1].process(p,dt,22e-9,1.,0.,470000.,0.,470000.,s[2].cath,0.,1e12,38000.,153e-12,-1.,0.,0.,1e6*audioPot(c.strayEdge),10e-9,150000.);
   p=s[2].process(g,b,dt,1500.,1e-6,false,false,100000.);
   g=links[2].process(p,dt,10e-9,c.strayLevel,0.,470000.,270000.,1e6,s[3].cath,0.,1e6,38000.,153e-12,-1.,0.,0.,0.,0.,150000.);
   double f=s[3].process(g,d,dt,1000.,0.,true,true,100000.,56000.,0.,0.,0.,true);
   if(dc[0]==0.)dc[0]=f;dc[0]+=dt/(.022+dt)*(f-dc[0]);
   double normal=s[4].process(input,a,dt,1500.,25e-6,false,false,220000.);
   strayNormal=normalOut.process(normal,dt,1.5e-9,audioPot(g2),1e6,38000.,180e-12,1e6);
   return eq[0].process(f-dc[0],dt,b1,t1,1,3,5,22e-9,100000.,0.,0,c.masterBypass?-1.:c.masterPosition,c.boutiqueMidR);
  }
  double p=s[0].process(input,a,dt,1500.,25e-6,false,false,440000.);
  double g=links[0].process(p,dt,560e-12,audioPot(g1),180e-12,0.,0.,1e6,s[2].cath,0.,470000.,38000.);
  double f=s[2].process(g,d,dt,1500.,25e-6,true,true,100000.,56000.,0.,0.,0.,true);
  if(dc[0]==0.)dc[0]=f;dc[0]+=dt/(.022+dt)*(f-dc[0]);
  const double toneCaps[]={360e-12,560e-12,1e-9,2.2e-9,4.7e-9,10e-9};
  double pentode=ef86.process(input,b,dt);
  strayNormal=boutiqueOut.process(pentode,dt,toneCaps[std::clamp(c.strayTone,0,5)],audioPot(g2),1e6,330000.,180e-12,1e6,470000.);
  return eq[0].process(f-dc[0],dt,b1,t1,1,2,6,22e-9,100000.,220000.,0,-1.);
 }
 if(c.architecture==0){double a=inputStage(0,0,input),b=inputStage(1,1,input);a=driver(2,link(0,a,c.brilliance?500e-12:22e-9,g1,caps[c.bright[0]],0,0,1e6,2));b=driver(3,link(1,b,500e-12,g2,caps[c.bright[1]],0,0,1e6,3));for(int n=0;n<2;++n){double v=n?b:a;if(dc[n]==0)dc[n]=v;dc[n]+=dt/(.022+dt)*(v-dc[n]);}return passiveMixer.process(a-dc[0],b-dc[1],dt,b1,t1,c.bass2,c.treble2,c,midBoost);}
 // Approved moderate Early Tight and separate passive compensation (Trial 7).
 const int early=std::clamp(c.tight,0,3),final=std::clamp(c.finalTightMode,0,3);
 const double earlyCap[]={1.,.75,.50,.40};
 const double earlyFactor=earlyCap[early];
 const double earlyShuntValues[]={0.,1000000.,680000.,330000.};
 const double earlyShunt=earlyShuntValues[early];
 const double finalCap=1.5e-9+(final<3?1.8e-9:0.)+(final<2?3.3e-9:0.)+(final<1?15e-9:0.);
 const double earlyDriverSeries=350000.-70000.*early-(early==3?22000.:0.);
 const double earlySatSeries[]={570000.,550000.,520000.,470000.};
 const double earlyTurboSeries[]={117000.,107000.,97000.,77000.};
 const double revisedSatSeries[]={200000.,180000.,150000.,100000.};
 const double finalSeries=330000.+(final>=1?100000.:0.)+(final>=2?120000.:0.)+(final>=3?270000.:0.);
 const bool skipNormal=c.architecture==2&&(c.trialBypassNormal||!c.saturate);int n=skipNormal?1:(c.order?1:0);double v=inputStage(0,n,input);double shunt=c.architecture==2?earlyShunt:0.;
 if(!skipNormal){v=link(0,v,c.architecture==2?cc[std::max(0,c.coupling-2)]*earlyFactor:(c.coupling==3?3.3e-9:cc[c.coupling]),g1,caps[c.bright[n]],c.architecture==2&&!(c.trialDiamondDrive&&c.turbo&&c.saturate)?330000.:0.,shunt,470000.,1,pk[c.peak]);v=(c.architecture==2&&c.lowMidDrive)?s[1].process(v,rail1,dt,2700.,c.lowMidDrive==2?1.e-6:0.56e-6,false,false,c.trialDiamondV1?100000.:82000.):c.architecture==2?s[1].process(v,rail1,dt,2700.,c.bypass[1-n]?ck[c.bypass[1-n]]:(c.trialDiamondV1?2.2e-6:0.),false,false,c.trialDiamondV1?100000.:82000.):inputStage(1,1-n,v);}
 if(c.architecture==2&&(c.saturate||skipNormal)){if(skipNormal&&!c.trialOriginalOff){auto taper=diamondTaper;v=links[1].process(v,dt,cc[c.coupling2]*earlyFactor,taper(g2),caps[c.bright[1-n]],c.trialSeries>0?c.trialSeries:0.,shunt,220000.,s[4].cath,0.,470000.,38000.,153e-12,taper(g1),caps[c.bright[n]]);}else v=link(1,v,cc[c.coupling2]*(skipNormal?earlyFactor:(c.tight==1?1.20:c.tight>1?1.35:1.)),skipNormal?g1:g2,caps[c.bright[skipNormal?n:1-n]],c.trialSeries>0?c.trialSeries:(skipNormal?(c.lowMidDrive?270000.:390000.):(c.turbo?(c.trialDiamondDrive?0.:earlyTurboSeries[early]-(c.lowMidDrive==2?22000.:0.)):(c.trialDiamondDrive?revisedSatSeries[early]:earlySatSeries[early])-(c.lowMidDrive==2?50000.:0.))),skipNormal?shunt:0.,220000.,4);v=s[4].process(v,rail2,dt,r[c.extraR],c.extraR==4?0.:(c.lowMidDrive==2?0.62e-6:c.lowMidDrive?0.68e-6:ec[c.extraC]));const double smoothCaps[]={0,250e-12,500e-12,1000e-12};double tau=38000.*(smoothCaps[std::clamp(c.smooth,0,3)]+(c.lowMidDrive==2?1.e-9:c.lowMidDrive?680e-12:0.)+(c.finalTightMode>0?100e-12:0.)+(skipNormal?(early==3?470e-12:early==2?270e-12:early==1?120e-12:0.):(early==3?680e-12:early==2?390e-12:early==1?220e-12:0.)));if(extraPlate==0)extraPlate=v;extraPlate+=(dt/(dt+tau))*(v-extraPlate);v=links[2].process(extraPlate,dt,finalCap,1.,0,c.trialFinalSeries>0?c.trialFinalSeries:(finalSeries+earlyDriverSeries-((c.trialDiamondDrive&&c.turbo&&!skipNormal)?180000.:0.)),0,470000.,s[2].cath,0.,1e12);}
 else v=link(1,v,cc[c.coupling2],g2,caps[c.bright[1-n]],c.architecture==2?(c.trialSeries>0?c.trialSeries:500000.):0.,0,c.architecture==2?220000.:1e6,2);
 return tone(0,driver(2,v),b1,t1);
 }
};
struct Preamp {
 std::array<int,12> topologyKey{};PreampSpec topologyBase{};bool topologyReady=false;
 double kongBoostLevel=.5;
 int kongSlope=0;bool eqShift=false;int kongSmooth=0;// Default listening configuration: untapped plate + partial 500pF + Leviathan EQ + 10nF warm coupling.
 unsigned titanTrial=563u,titanTrialActive=563u;bool hybridActive=false;bool kongCrunch=false,kongCrunchActive=false,kongTitan=false,kongTitanActive=false;bool kongLowHT=false,kongLowHTActive=false;
 ForkSupply roadHT; bool roadSupplyActive=false; double rectoPiRail=0.;
 ForkSupply rectoHT; double rectoFollowerCurrent=.00216;
 SupplyNetwork<2> htLadder; bool circuitSupply=false;
 PreampStage postRecovery; double postFollowerDC=0.,postRecoveryDC=0.;
 double peaveyInCap=0.,peaveyFbCap=0.,peaveyCath=0.; bool peaveyConditionReady=false;
 double peaveyCondition(double input,double supply,double dt,int peaveyKorenMask){
  // AC-coupled local plate-to-grid feedback, 1M/1M network per 1992 reconstruction.
  constexpr double ri=1e6,rf=1e6,rp=100e3,rk=2200.,ci=22e-9,cf=22e-9,rg=1e6;
  if(!peaveyConditionReady){double lo=0.,hi=supply/(rp+rk);for(int j=0;j<32;++j){double i=(lo+hi)*.5;if(((peaveyKorenMask&64)?marshallKoren(supply-i*(rp+rk),-i*rk):triodeCurrent(supply-i*(rp+rk),-i*rk))>i)lo=i;else hi=i;}double i=(lo+hi)*.5;peaveyCath=i*rk;peaveyInCap=input;peaveyFbCap=supply-i*rp;peaveyConditionReady=true;}
  double zi=ri+dt/ci,zf=rf+dt/cf,gi=1./zi,gf=1./zf,gg=gi+gf+1./rg;
  auto grid=[&](double plate){double v=(gi*(input-peaveyInCap)+gf*(plate-peaveyFbCap))/gg;double th=peaveyCath+.5;return v>th?(gg*v+th/68000.)/(gg+1./68000.):v;};
  double lo=0.,hi=supply;for(int j=0;j<28;++j){double p=(lo+hi)*.5,g=grid(p),k=peaveyCath;double ip=((peaveyKorenMask&64)?marshallKoren(p-k,g-k):triodeCurrent(p-k,g-k));double f=(supply-p)/rp-ip-(p-peaveyFbCap-g)*gf;if(f>0)lo=p;else hi=p;}
  double p=(lo+hi)*.5,g=grid(p);peaveyInCap+=(input-peaveyInCap-g)*gi*dt/ci;peaveyFbCap+=(p-peaveyFbCap-g)*gf*dt/cf;peaveyCath+=(dt/(.01+dt))*(rk*((peaveyKorenMask&64)?marshallKoren(p-peaveyCath,g-peaveyCath):triodeCurrent(p-peaveyCath,g-peaveyCath))-peaveyCath);return p;
 }
 PreampStage frontBoost;
 std::array<PreampStage,5> stages{}; ToneStack tone; JoseClip jose; KongEraClip kongEra,sharedFollower; PreampModel active=PreampModel::BritishGold80s; AmericanWhiteModernVoice evhActive=AmericanWhiteModernVoice::Blue; bool initialized=false; bool joseCoupledActive=false; int stageModeActive=2; bool extraActive=true,addActive=false,lowActive=false,gain2Ready=false; double gain1DC=0; bool gain1Ready=false; double gain2DC=0; double outputDC=0, followerDC=0; union{double godzillaRail=0.;double hbeRail;};union{double godzillaDriverRail=0.;double hbeDriverRail;};union{double godzillaFollowerCurrent=.001;double hbeFollowerCurrent;}; BritishGoldArchitecture archActive=BritishGoldArchitecture::Legacy; ColdBias biasActive=ColdBias::Native; CathodeBypass bypassActive=CathodeBypass::Native;
 // Common decoupled-rail and loaded follower solvers used by distinct circuit configurations.
 void advanceCoupledRails(double supply,double dt,double early,double late,bool stockMarshall,double feedR=10000.,double dropR=10000.,double filterC=50e-6){
  if(circuitSupply){
   htLadder.advance(supply,dt,{feedR,dropR},{filterC,filterC},{late,early});
   godzillaDriverRail=htLadder.voltage[0];godzillaRail=htLadder.voltage[1];
  }else{
  if(godzillaDriverRail==0.)godzillaDriverRail=std::max(50.,supply-(stockMarshall?30.:40.));if(godzillaRail==0.)godzillaRail=std::max(50.,godzillaDriverRail-20.);
  // Two cascaded 10k/50uF nodes, including upstream current draw; host rail is the boundary.
  const double g=1./dropR, gf=1./feedR, cap=filterC/dt, a=cap+gf+g,b=cap+g, rhs1=cap*godzillaDriverRail+gf*supply-late,rhs2=cap*godzillaRail-early;
  godzillaDriverRail=std::max(50.,(b*rhs1+g*rhs2)/(a*b-g*g));godzillaRail=std::max(50.,(rhs2+g*godzillaDriverRail)/b);
  }
 }
 // Evaluate only the input port of the loaded tone stack at zero drive.
 // process() on a copy remains the reference for a new matrix. On cache
 // hits only row 5 is needed. Advance charge exactly once, with real drive.
 double tonePort(double dt,double b,double mid,double treble,const PreampSpec& p,
                 double presenceR,double midPot,double shunt,double cap,double load,
                 double tr=0.,double tc=0.,double rr=0.,double rc=0.,bool split=false){
  const double key[]={dt,b,mid,treble,p.slope,p.ct,p.cb,p.cm,1.,presenceR,midPot,shunt,cap,load,0.,tr,tc,rr,rc,double(split)};
  if(!tone.cached||!std::equal(key,key+20,tone.key)){
   auto probe=tone;double i0=0.;
   probe.process(0.,dt,b,mid,treble,p.slope,p.ct,p.cb,p.cm,1.,presenceR,midPot,shunt,cap,load,false,&i0,tr,tc,rr,rc,split);
   std::copy(key,key+20,tone.key);
   for(int j=0;j<6;++j)std::copy(probe.inverse[j],probe.inverse[j]+6,tone.inverse[j]);
   tone.cached=true;
   return i0;
  }
  const double it=p.ct/dt*tone.history[0],ib=p.cb/dt*tone.history[1],im=p.cm/dt*tone.history[2];
  const double ip=presenceR>0.?1./(presenceR+dt/cap)*tone.presenceCharge:0.;
  const double ix=tc>0.?1./(tr+dt/tc)*tone.trebleBranchCharge:0.;
  const double ir=rc>0.?1./(rr+dt/rc)*tone.reverbCharge:0.;
  const double rhs[]={ib+im,it+ix,-ib,-im,ip+ir,-it-ix};
  double v=0.;
  for(int j=0;j<6;++j)v+=tone.inverse[5][j]*rhs[j];
  return -v;
 }
 double processCoupledFollower(double v,double dt,double bass,double mid,double treble,const PreampSpec& p,JoseEra era,double masterPosition,bool eco,bool post,double followerR,bool soft,bool joseThresholds,double volumeScale,double series=10000.,double midPot=25000.,double outputCap=3e-9,double termination=1e6){
  const double b=audioPot(bass);
  constexpr double portR=1.;
  const double i0=tonePort(dt,b,mid,treble,p,0.,midPot,0.,outputCap,termination);
  const double eqG=std::max(0.,1.-tone.inverse[5][5]);
  double follower=0.;const double position=masterPosition>=0.?masterPosition:1.;
  const double w=kongEra.loaded(v,godzillaDriverRail,dt,era,position,eqG,i0,[&](double vp,double vg){return eco?marshallKoren(vp,vg):triodeCurrent(vp,vg);},follower,godzillaFollowerCurrent,series,0.,0.,post,followerR,soft,joseThresholds,post?0.:33000.);
  return tone.process(w,dt,b,mid,treble,p.slope,p.ct,p.cb,p.cm,portR,0.,midPot,0.,outputCap,termination)*(post?position:1.)*volumeScale;
 }
 VelociraptorControls velociraptor{};
 VelociraptorCircuit veloCircuit{VelociraptorControls{}};
 bool veloReady=false,veloSmooth=false;
 bool velociraptorBoostActive=false; VelociraptorVoicing velociraptorVoiceActive=VelociraptorVoicing::Modded80s;
 double processVelociraptor(double input,double supply,double dt,double gain,double bass,double mid,double treble,double masterPosition,bool eco){
  const auto c=velociraptor;
  if(!initialized||active!=PreampModel::BritishGold||archActive!=BritishGoldArchitecture::Velociraptor||velociraptorBoostActive!=c.boost||velociraptorVoiceActive!=c.voicing){
   *this=Preamp{};velociraptor=c;initialized=true;active=PreampModel::BritishGold;
   archActive=BritishGoldArchitecture::Velociraptor;velociraptorBoostActive=c.boost;velociraptorVoiceActive=c.voicing;
  }
  // Boost and voice changes reset Preamp above. Smooth changes only
  // the circuit values. Both bright switches are evaluated live below.
  if(!veloReady||veloSmooth!=c.smooth){
   veloCircuit=VelociraptorCircuit(c);
   auto& spec=veloCircuit.spec;
   if(c.voicing==VelociraptorVoicing::Modded80s)
    spec.stages[spec.count-1].rg=std::max(1.,2e6*audioPot(VelociraptorCircuit::saturationTrim));
   veloSmooth=c.smooth;
   veloReady=true;
  }
  const auto& circuit=veloCircuit;
  const auto& p=circuit.spec;const int recovery=p.count-1;
  double early=0.,late=godzillaFollowerCurrent+stages[recovery].lastCurrent;
  for(int i=0;i<recovery;++i)early+=stages[i].lastCurrent;
  advanceCoupledRails(supply,dt,early,late,false,VelociraptorCircuit::railFeed,VelociraptorCircuit::railDrop,VelociraptorCircuit::railFilter);
  double v=input;
  for(int i=0;i<p.count;++i){
   const auto& n=circuit.nodes[i];using Pot=VelociraptorCircuit::Pot;
   // The same knob drives actual 1M 10% and 20% tracks; no second UI gain or digital pad.
   const double pos=n.pot==Pot::GainA?audioPot(gain):n.pot==Pot::GainB?ac50AudioPot(gain):n.pot==Pot::BoostLevel?VelociraptorCircuit::boostLevel:1.;
   const double bright=circuit.brightCap(i,c);
   const double source=(i?stages[i-1].plateSource(p.stages[i-1]):0.)+n.series;
   v=stages[i].process(v,i<recovery?godzillaRail:godzillaDriverRail,dt,p.stages[i],pos,bright,n.pot!=Pot::None,eco,1.,false,false,VelociraptorCircuit::gainTrack,-1,-1,false,false,true,source,0.,true,n.peakerAfterPot,n.wiperShunt,n.inputShunt,n.postInputSeries);
  }
  return processCoupledFollower(v,dt,bass,mid,treble,p,JoseEra::Open,masterPosition,eco,true,0.,true,false,1.,VelociraptorCircuit::followerSeries,VelociraptorCircuit::midPot,VelociraptorCircuit::outputCap,VelociraptorCircuit::eqTermination);
 }
 double process(double input,double supply,double dt,PreampModel model,double gain,double bass,double mid,double treble,JoseEra era=JoseEra::Zener20,bool extraStage=true,double gain2=.7,BritishGoldArchitecture arch=BritishGoldArchitecture::Legacy,ColdBias bias=ColdBias::Native,CathodeBypass bypass=CathodeBypass::Native,AmericanDiamondVoice recto=AmericanDiamondVoice::EarlyRed,AmericanWhiteModernVoice evh=AmericanWhiteModernVoice::Blue,bool eco=false,double volume=1.,bool postEQ=false,int brightMode=1,double presence=.5,bool pittHi=true,bool pittBoost=false,bool pittEdge=false,bool pittShift=false,bool joseAdd=false,bool lowInput=false,int stageMode=2,double masterPosition=-1.,bool kongTight=false,int peaveyKorenMask=255,double kongTrim=.67,int kongBright2=8,int rectoPresenceMode=-1,bool stockGainPlus=false,bool stockV2Boost=false,bool joseCoupledClip=false,int midBoost=0,bool hybrid=false){
 bool evhFamily=model==PreampModel::AmericanWhiteModern; if(!evhFamily)evh=model==PreampModel::AmericanWhiteModernRed?AmericanWhiteModernVoice::Red:AmericanWhiteModernVoice::Blue; model=resolveEVH(model,evh);
 model=resolveRecto(model,recto);
 if(model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Velociraptor)return processVelociraptor(input,supply,dt,gain,bass,mid,treble,masterPosition,eco);
 if(arch==BritishGoldArchitecture::Legacy)arch=extraStage?BritishGoldArchitecture::Godzilla:BritishGoldArchitecture::JoseClassic;
 if(!initialized||hybridActive!=hybrid||joseCoupledActive!=joseCoupledClip||kongCrunchActive!=kongCrunch||kongTitanActive!=kongTitan||titanTrialActive!=titanTrial||kongLowHTActive!=(model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Godzilla&&kongLowHT)||stageModeActive!=stageMode||(model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Godzilla&&extraActive!=extraStage)||addActive!=joseAdd||lowActive!=lowInput||active!=model||evhActive!=evh||(biasActive!=bias||bypassActive!=bypass||(model==PreampModel::BritishGold && archActive!=arch))){const bool lowHT=kongLowHT,crunch=kongCrunch,titan=kongTitan;const int smooth=kongSmooth,slope=kongSlope;const bool shift=eqShift;const unsigned tt=titanTrial;const double boostLevel=kongBoostLevel;*this=Preamp{};hybridActive=hybrid;kongBoostLevel=boostLevel;kongSlope=slope;eqShift=shift;kongCrunch=kongCrunchActive=crunch;kongTitan=kongTitanActive=titan;titanTrial=titanTrialActive=tt;kongLowHT=lowHT;kongLowHTActive=model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Godzilla&&lowHT;kongSmooth=smooth;active=model;evhActive=evh;extraActive=extraStage;stageModeActive=stageMode;addActive=joseAdd;lowActive=lowInput;archActive=arch;biasActive=bias;bypassActive=bypass;initialized=true;joseCoupledActive=joseCoupledClip;}
 const bool godzilla=model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Godzilla&&stageMode!=-1;
 const int peakerMode=godzilla?std::max(0,kongSmooth-1):kongSmooth;
 const bool boostRequested=godzilla&&(stageMode==1||(stageMode==2&&extraStage));
 const bool inserted=boostRequested, redesign=inserted, earlyGain=inserted, front=false;
 const bool lateBoost=godzilla&&stageMode==3;
 auto makeSpec=[&](){return model==PreampModel::BritishGold?joseSpec(arch,bias,bypass,joseAdd,godzilla?false:extraStage,godzilla?0:stageMode,kongLowHT,godzilla&&kongCrunch,godzilla&&kongTitan):(evhFamily?evhSpec(evh,bias,bypass):modifiedSpec(model,bias,bypass));};
 PreampSpec p;
 if(topologyOptTrial&1){const std::array<int,12> key={int(model),int(arch),int(bias),int(bypass),int(joseAdd),int(extraStage),stageMode,int(kongLowHT),int(kongCrunch),int(kongTitan),int(evhFamily),int(evh)};if(!topologyReady||topologyKey!=key){topologyBase=makeSpec();topologyKey=key;topologyReady=true;}p=topologyBase;}else p=makeSpec();
 // Test-only overlays, after topology-cache retrieval and before boost routing.
 if(godzilla&&kongTitan){auto& a=p.stages[0];auto& b=p.stages[1];
  if(titanTrial&1u)a.plateTapUpper=0.;
  if(titanTrial&2u){a.plateC=0.;a.platePartialR=100e3;a.platePartialC=500e-12;}
  if((titanTrial&4u)&&!joseAdd)b.ck=680e-9;
  // Lower first plate load; retain the partial 100k/500pF branch, now with 120k in series.
  if(titanTrial&512u){a.rp=220e3;a.plateTapUpper=0.;b.rp=100e3;p.stages[2].rp=100e3;p.stages[2].seriesR=220e3;p.stages[2].peakC=500e-12;}
  // Focused trial 3: one warm-stage component change at a time.
  if(!joseAdd){if(titanTrial&32u)b.cc=10e-9;if(titanTrial&64u)b.cc=22e-9;if(titanTrial&128u)b.ck=1e-6;if(titanTrial&256u)b.ck=4.7e-6;}
 }
 // Hybrid replaces the same triode as Cold Vintage/Modern, before boost routing.
 if(hybrid&&model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Godzilla){auto& h=p.stages[stageMode==-1?0:1];h.rk=6800.;h.ck=680e-9;}
 double v=input;
 if(inserted){p.stages[3]=p.stages[2];p.stages[2]=p.stages[1];p.stages[1]=StageSpec{100e3,2700.,680e-9,2.2e-9,1e6,1.,0.};p.stages[1].stopR=470000.;p.stages[1].seriesR=470e3;p.stages[1].peakC=470e-12;p.stages[2].seriesR=470e3;p.stages[2].peakC=0.;p.count=4;}
 // Boost II: preserve the normal Gain 2, peaker and saturation-trim network before the added triode; independent Boost Level feeds recovery.
 if(lateBoost){p.stages[3]=p.stages[2];p.stages[2]=StageSpec{100e3,2700.,680e-9,2.2e-9,1e6,1.,0.};const auto original=p.stages[3];auto& boost=p.stages[2];boost.cc=original.cc;boost.seriesR=original.seriesR;boost.peakC=original.peakC;boost.stopR=original.stopR;boost.gridC=original.gridC;boost.rg=original.rg;auto& recovery=p.stages[3];recovery.cc=2.2e-9;recovery.seriesR=1.;recovery.peakC=0.;recovery.rg=1e6;p.count=4;}
 // Original 5150 switched input: two 22k jack resistors form the normal pad.
 // Preserve existing high-input calibration; digital source is ideal.
 if(model==PreampModel::AmericanWhite&&lowInput){v*=.5;}
 // Post-EQ Jose: add a front triode, leaving the original 800 cascade intact.
 // Added-stage component values retain the previous Jose triode's plate/cathode specification.
 // Input has 1M grid return and no series stopper; original 68k stays at original V1A grid.
 const bool joseFront=model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Jose&&joseAdd;
 if(joseFront&&p.count==3){
  for(int k=p.count;k>0;--k)p.stages[k]=p.stages[k-1];
  p.stages[0]=StageSpec{100e3,820.,4.7e-6,22e-9,1e6,1.,0.};
  p.stages[0].seriesR=1.;p.stages[0].stopR=1.;
  p.stages[1].seriesR=1.;p.stages[1].stopR=68000.;p.stages[1].rg=1e6;
  ++p.count;p.gainAfter=1;
 }else if(model==PreampModel::BritishGold&&joseAdd&&arch!=BritishGoldArchitecture::BritishGold80s&&arch!=BritishGoldArchitecture::Godzilla&&arch!=BritishGoldArchitecture::Chemistry&&p.count==3){
 for(int k=p.count;k>1;--k)p.stages[k]=p.stages[k-1];
 p.stages[1]=preampSpec(PreampModel::BritishGold).stages[1];
 // Both master positions: pad the input and output of the optional triode.
 // Nominal 6 dB unloaded divider reduction per side; actual loading is solved.
 // These local stage specs are modified only while the optional triode is inserted.
 p.stages[1].atten*=0.5;
 p.stages[2].atten*=0.5;
 // Optional triode only: modest bass tightening before clipping, HF smoothing after it.
 p.stages[1].cc=22e-9;
 p.stages[1].ck=4.7e-6;
 p.stages[1].peakC=0.;
 p.stages[1].plateC=0.;
 ++p.count;
 }
 // Standard Boost II Smooth II retains the original second peaker after Gain 2; snubbers and early divider handle smoothing.
 if(godzilla&&(inserted||peakerMode>0)&&!(lateBoost&&peakerMode==1&&!kongTitan&&!kongCrunch&&!kongLowHT)){int last=lateBoost?2:p.count-1,target=inserted?2:1;double cap=p.stages[last].peakC;double resistor=p.stages[last].seriesR;p.stages[last].peakC=0.;if(peakerMode==2)p.stages[last].seriesR=1.;if(peakerMode==1||(inserted&&peakerMode==0)){p.stages[last].seriesR=1.;p.stages[target].seriesR=resistor;p.stages[target].peakC=cap;}if(inserted&&peakerMode>=1){p.stages[1].peakC=0.;p.stages[1].seriesR=1.;}if(inserted&&peakerMode==2){p.stages[target].peakC=0.;p.stages[target].seriesR=1.;}}
 const bool low=lowInput&&(model==PreampModel::BritishGold80s||(model==PreampModel::BritishGold&&(arch==BritishGoldArchitecture::BritishGold80s||arch==BritishGoldArchitecture::Jose||arch==BritishGoldArchitecture::Chemistry)));
 const int firstStage=low?(joseFront?2:1):0;
 if(model==PreampModel::AmericanTight){if(!pittHi){p.stages[2]=p.stages[3];p.count=3;}if(pittBoost)p.stages[1].atten*=1.7;if(pittEdge)p.stages[1].peakC=470e-12;if(pittShift){p.ct*=1.5;p.cb*=1.5;p.cm*=1.5;}}
 // Shared gain stages: avoid artificial channel gain differences. Treble capacitor values are secondary schematic reports; Multi-Watt follows mode.
 if(model==PreampModel::AmericanDiamondOrange)p.ct=500e-12;
 if(model==PreampModel::AmericanDiamondRed)p.ct=680e-12;
 if(model==PreampModel::AmericanDiamondMulti){const bool road=recto==AmericanDiamondVoice::MultiChannel3Vintage||recto==AmericanDiamondVoice::MultiChannel3Modern||recto==AmericanDiamondVoice::MultiChannel4Vintage||recto==AmericanDiamondVoice::MultiChannel4Modern;p.ct=road?500e-12:(rectoModern(recto)?680e-12:500e-12);
 // Restore historical provisional channel differentiation without reverting shared circuit corrections.
 p.stages[1].cc=road?22e-9:10e-9;
 // RKII RK8/RK9 sheets 5/6 (2006): high-gain peaker, 250k gain pot,
 // 475k stopper and 20pF grid shunt. Multi-Watt uses this reference provisionally.
 // Preserve the existing Raw mode network until its relay state is traced.
 if(!rectoRaw(recto)){
  p.stages[1].seriesR=1./(1./2200000.+1./680000.);
  p.stages[1].peakC=82e-12+2.2e-9;
  p.stages[1].rg=475000.; // post-pot grid return per RKII R23
  p.stages[1].stopR=1.;p.stages[1].gridC=20e-12;
  p.stages[2].seriesR=475000.;p.stages[2].stopR=1.;
  p.stages[2].plateC=1e-9;
  p.stages[3].seriesR=1.;p.stages[3].stopR=220000.;
 }
 }
 const bool traditional=model==PreampModel::BritishGold&&(arch==BritishGoldArchitecture::JoseClassic||arch==BritishGoldArchitecture::Jose);
 const bool postJose=model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Jose;
 const bool stockMarshall=model==PreampModel::BritishGold80s||(model==PreampModel::BritishGold&&(arch==BritishGoldArchitecture::BritishGold80s||arch==BritishGoldArchitecture::Jose));
 const bool modernJose=model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Godzilla;
 const bool chemistry=model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Chemistry;
 const bool coupledJose=modernJose||chemistry;
 if(stockMarshall||traditional){p.stages[p.count-1].ck=0.;p.stages[p.count-1].peakC=470e-12;}
 // Stock 2203/2204 fixed peakers and treble cap; selectable gain bright cap remains unchanged.
 if(stockMarshall){const int cold=postJose&&joseAdd?2:1, recovery=p.count-1;
  p.stages[cold].peakC=500e-12;p.stages[recovery].peakC=500e-12;p.ct=500e-12;
  if(stockGainPlus){p.stages[cold].seriesR=1.;p.stages[cold].peakC=0.;}
  if(stockV2Boost)p.stages[recovery].ck=680e-9;
  // Optional Jose triode keeps its existing local attenuation; base stages retain their reference peakers.
  if(postJose&&joseAdd){if(!stockGainPlus)p.stages[cold].seriesR=470000.;p.stages[recovery].seriesR=470000.;p.stages[cold].stopR=1.;p.stages[recovery].stopR=1.;}
 }
 if(coupledJose||stockMarshall){ // Reduced-order 10k/50uF decoupled input-stage rail; upstream rail remains host supplied.
  int earlyCount=(stockMarshall||chemistry)?(postJose&&joseAdd?3:2):(stageMode==-1?1:2)+(inserted?1:0);double early=0.,late=godzillaFollowerCurrent;for(int j=firstStage;j<earlyCount;++j)early+=stages[j].lastCurrent;for(int j=earlyCount;j<p.count;++j)late+=stages[j].lastCurrent;
  if(front)early+=frontBoost.lastCurrent;
  advanceCoupledRails(supply,dt,early,late,stockMarshall);
 }
 const bool revFSupply=model==PreampModel::AmericanDiamondOrange||model==PreampModel::AmericanDiamondRed;
 const bool rectoSupply=isRecto(model)
#ifdef UHG_LEGACY_RECTO_SUPPLY
 &&false
#endif
 ;
 const bool roadSupply=rectoSupply&&model==PreampModel::AmericanDiamondMulti&&(recto==AmericanDiamondVoice::MultiChannel3Vintage||recto==AmericanDiamondVoice::MultiChannel3Modern||recto==AmericanDiamondVoice::MultiChannel4Vintage||recto==AmericanDiamondVoice::MultiChannel4Modern);
 if(roadSupply!=roadSupplyActive){roadHT={};rectoHT={};roadSupplyActive=roadSupply;}
 if(roadSupply){
  // RKII: B -> C (2k7), C -> D (15k), C -> EL (22k).
  // ER (56k/10uF) is unloaded in CH3/4 and carries no signal-stage load.
  // C also powers PI, reverb recovery and loop triodes; D also powers unused V2A.
  // Fixed auxiliary currents estimated from factory CH1 voltage annotations.
  const double b= supply*(469./471.);
  roadHT.advance(b,dt,2700.,15000.,22000.,30e-6,20e-6,10e-6,
   stages[3].lastCurrent+rectoFollowerCurrent+.0082,
   stages[1].lastCurrent+stages[2].lastCurrent+.0013,stages[0].lastCurrent);
  rectoPiRail=roadHT.c;
 }else if(rectoSupply){
  // Multi-Watt uses 2000-2009 three-channel reference as authorized proxy.
  rectoHT.advance(supply,dt,2700.,revFSupply?15000.:22000.,revFSupply?22000.:15000.,30e-6,30e-6,30e-6,
   stages[3].lastCurrent+rectoFollowerCurrent+.006,
   stages[1].lastCurrent+stages[2].lastCurrent,stages[0].lastCurrent);
  rectoPiRail=rectoHT.c;
 }
 if(front){StageSpec boost{100e3,2700.,680e-9,22e-9,1e6,1.,0.};boost.stopR=68000.;v=frontBoost.process(v,godzillaRail,dt,boost,1.,0.,false,eco,1.,false,false,1e6,-1,-1,false,false,true);p.stages[0].cc=2.2e-9;p.stages[0].seriesR=470e3;p.stages[0].rg=1./(1./1e6+1./270e3); /* switched grid leak shunt with Extra engaged */}
 for(int i=firstStage;i<p.count;++i){
 if(chemistry&&i==1){p.stages[i].gridC=kongTight?470e-12:1000e-12;if(low){p.stages[i].seriesR=1.;p.stages[i].peakC=0.;}}
 if(low&&i==(joseFront?2:1)&&!chemistry){p.stages[i].atten=1.;p.stages[i].peakC=0.;p.stages[i].rg=1e6;if(joseFront)p.stages[i].seriesR=1.;}
 bool first=modernJose?(stageMode!=-1&&i==1):i==p.gainAfter+1;
 bool second=model==PreampModel::BritishGold && arch!=BritishGoldArchitecture::BritishGold80s && arch!=BritishGoldArchitecture::Chemistry && (!postJose||joseAdd) && (modernJose?(i==(stageMode==-1?1:2)):i==2);
 if(postJose)second=joseFront&&i==1;
 if(inserted)second=i==2;
 // Approximate audio taper: 10% resistance at half rotation.
 double pos=first?audioPot(gain):second?audioPot(gain2):1.;
 // Ascending capacitance order; additional values are generic modification options.
 const double caps[]={0.,100e-12,220e-12,470e-12,1e-9,2.2e-9,4.7e-9,5e-9};
 const double native=stockMarshall?470e-12:0.; // provisional until individual layouts are traced
 double bright=first&&(model==PreampModel::BritishGold80s||model==PreampModel::BritishGold)?(brightMode==9?270e-12:brightMode==8?native:caps[std::clamp(brightMode,0,7)]):0.;
 const bool revF=isRecto(model)&&(model==PreampModel::AmericanDiamondOrange||model==PreampModel::AmericanDiamondRed);
 if(rectoRaw(recto)&&first){p.stages[i].seriesR=1100000.;p.stages[i].peakC=82e-12;}
 if((revF||model==PreampModel::AmericanDiamondMulti||rectoRaw(recto)||model==PreampModel::AmericanWhite)&&first)bright=1e-9;
 if(chemistry&&first)bright=brightMode==4?1e-9:brightMode==5?2.2e-9:0.;
 if(modernJose&&(first||second)){const int selection=second?kongBright2:brightMode;bright=selection==10?750e-12:selection==9?270e-12:selection==8?1000e-12:selection==5?2700e-12:caps[std::clamp(selection,0,7)];}
 double sourceR=front&&i==0?nominalTriodeSource(100e3,2700.,680e-9):0.; if((model==PreampModel::AmericanWhite||coupledJose||stockMarshall||traditional||(model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::CustomHighGain))&&i>0&&!(chemistry&&low&&i==1)&&!(joseFront&&low&&i==2)){const auto& prev=p.stages[i-1];sourceR=(model==PreampModel::BritishGold80s||model==PreampModel::BritishGold)?stages[i-1].plateSource(prev):nominalTriodeSource(prev.rp,prev.rk,prev.ck);}
 if(front&&first)sourceR+=1e6; // one 1M series resistor before Gain 1
 const bool titanRevised=godzilla&&kongTitan&&(titanTrial&512u);
 if(godzilla&&(redesign?i==p.count-1:second))sourceR+=titanRevised?(joseAdd?68000.:100000.):(joseAdd?100000.:180000.);
#ifdef UHG_VELOCIRAPTOR_TRIAL
 if(godzilla&&joseAdd&&!redesign&&second)sourceR+=velociraptorTrialSeries-100000.;
#endif
 // Original interstage attenuation restored; Modern retains the higher recovery plate load.
 if(godzilla&&joseAdd&&bias==ColdBias::Soldano&&i==p.count-1&&!titanRevised)p.stages[i].rp=220e3;
 // Cold voicing selects only the cold triode's dedicated grid stopper; Boost routing unchanged.
 if(godzilla&&joseAdd&&i==(inserted?2:1)){p.stages[i].stopR=titanRevised?68000.:(bias==ColdBias::Soldano?91000.:110000.);p.stages[i].suppressImplicitColdPlate=true;}
 if(titanRevised&&i==(inserted?2:1))p.stages[i].stopR=68000.;
#ifdef UHG_VELOCIRAPTOR_TRIAL
 if(godzilla&&joseAdd&&i==(inserted?2:1))p.stages[i].stopR=velociraptorTrialStop;
#endif
  // Feel loads Gain 1 wiper before 150k stopper; final grid return is the rear 2M trim.
  // Gain 2 normally precedes the peaker; Smooth moves it ahead of Gain 2 when they share an interstage network.
  // Cumulative three-way Smooth; retain intrinsic circuit caps and Titan partial branch.
  if(godzilla&&kongSmooth>0){
   const int role=i==0?0:i==p.count-1?3:i==(inserted?2:1)?1:2;
   double cap=role==0?220e-12:role==1?500e-12:role==2?(kongSmooth==1?470.:680.)*1e-12:role==3&&kongSmooth>=2?(kongSmooth==2?470.:1000.)*1e-12:0.;
   if(cap>0.)p.stages[i].plateC=kongTitan?std::max(p.stages[i].plateC,cap):cap;
  }
  const double feelLoad=modernJose&&first?1./(kongTight?(godzilla?164000.:82000.):10000000.):0.;
  const bool kongFinal=modernJose&&i==p.count-1;
  // Revised Titan: late plate snubber reduces high-order harmonics without changing upstream peakers.
  if(titanRevised&&kongFinal)p.stages[i].plateC=std::max(p.stages[i].plateC,470e-12);
  const bool trimNode=modernJose&&(lateBoost?i==2:kongFinal);
  if(trimNode){const double trim=std::max(1.,2e6*audioPot(kongTrim));p.stages[i].rg=(joseAdd&&!(arch==BritishGoldArchitecture::Godzilla&&(p.count==3||inserted||lateBoost)&&stageMode!=-1))?1./(1./trim+1./470000.):trim;}
  const bool fixedRecoveryPot=(inserted||lateBoost)&&kongFinal, fixedEarlyPot=false;
  // No extra early boost pad; Gain 1, Gain 2 and Boost Level regulate stage drive.
  // Linear 1M track, 22k permanent lower resistor; preserve the previous nominal maximum ratios with switched upper resistors. Nonzero floor, nominal 33.34 dB sweep.
  if(fixedRecoveryPot){pos=std::clamp(kongBoostLevel,0.,1.);p.stages[i].potTrackOverride=1e6;p.stages[i].potBottomFixed=22e3;p.stages[i].potTopFixed=lateBoost?(joseAdd?1022e3:1533e3):(joseAdd?0.:255.5e3);}
  // The reported 68k/100k divider belongs before Gain 1, not across the tube grid.
  // Standard Boost I/II: peaker active in Off/I; resistive divider only in II/III.
  const bool boost220=godzilla&&!kongTitan&&!kongCrunch&&!kongLowHT&&(inserted||lateBoost)&&first&&peakerMode==0;
  if(boost220){p.stages[i].seriesR=220000.;p.stages[i].peakC=220e-12;}
  // Smooth II/III retain a resistive divider before Gain 1, independent of the relocated peaker.
  const bool smoothDivider=godzilla&&!kongTitan&&!kongCrunch&&!kongLowHT&&(inserted||lateBoost)&&first&&peakerMode>0;
  if(smoothDivider)sourceR+=100000.;
  const bool titanDivider=godzilla&&kongTitan&&first;
  if(titanDivider){p.stages[i].seriesR=68000.;p.stages[i].peakC=0.;}
  const bool afterPot=!boost220&&!titanDivider&&(godzilla&&(inserted||peakerMode>0)?((peakerMode==1||(inserted&&peakerMode==0))&&i==(inserted?2:1))||(inserted&&first?false:fixedRecoveryPot||first||second):fixedEarlyPot?true:fixedRecoveryPot?!peakerMode:(!(inserted&&first)&&((modernJose&&(first||(second&&!(peakerMode&&kongFinal))))||(chemistry&&first))));
 v=stages[i].process(v,roadSupply?(i==0?roadHT.e:i<3?roadHT.d:roadHT.c):rectoSupply?(i==0?rectoHT.e:i<3?rectoHT.d:rectoHT.c):(coupledJose||stockMarshall)?(i<((stockMarshall||chemistry)?(postJose&&joseAdd?3:2):((stageMode==-1?1:2)+(inserted?1:0)))?godzillaRail:godzillaDriverRail):supply,dt,p.stages[i],pos,bright,first||second||fixedRecoveryPot||fixedEarlyPot,eco,1.,false,revF&&first,(revF||model==PreampModel::AmericanDiamondMulti||rectoRaw(recto))&&first?250000.:1000000.,(revF||(model==PreampModel::AmericanDiamondMulti&&!rectoRaw(recto)&&i==3))?i:-1,(stockMarshall||(traditional&&!joseAdd))?(joseFront?(i==0?-1:i-1):i):-1,low,model==PreampModel::AmericanWhite&&first,model!=PreampModel::AmericanWhite||(peaveyKorenMask&(1<<i)),sourceR,0.,model!=PreampModel::AmericanWhiteModernRed,afterPot,feelLoad,smoothDivider?1./220000.:boost220?1./220000.:titanDivider?1./(titanRevised?220000.:100000.)+(peakerMode?1./470000.:0.):modernJose&&first&&peakerMode?1./470000.:chemistry&&i==1&&!low?1./500000.:0.);
 }

 if(godzilla){p.slope=kongSlope==1?56000.:kongSlope==2?18000.:39000.;if(kongTitan&&(titanTrial&24u)){if(kongSlope==0)p.slope=33000.;p.ct=(titanTrial&16u)?1000e-12:500e-12;}if(kongTitan&&(titanTrial&512u))p.cb=220e-9;}
 if(traditional||chemistry){if(kongSlope==1)p.slope=56000.;else if(kongSlope==2)p.slope=18000.;}
 if((modernJose||traditional||chemistry)&&eqShift){p.cm=10e-9;p.ct=390e-12;}
 p.ct=midBoostCap(p.ct,midBoost);
 // Kong-specific coupled follower, era node, loaded master and tone stack.
 // Probe the linear EQ port without advancing its real capacitor state.
 if(coupledJose||(postJose&&joseCoupledClip&&era!=JoseEra::Open)){
  return processCoupledFollower(v,dt,bass,mid,treble,p,era,masterPosition,eco,godzilla||postJose,postJose?100000.:godzilla&&kongCrunch?100000.:0.,model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Godzilla,postJose,postJose?volume:1.);
 }
 // Reduced cathode follower: unity-ish gain with asymmetric headroom, DC removed.
 if(model==PreampModel::AmericanWhite)v=peaveyCondition(v,supply,dt,peaveyKorenMask);
 const double trialDriverGrid=v; const double followerSupply=roadSupply?roadHT.c:rectoSupply?rectoHT.c:(modernJose||stockMarshall)?godzillaDriverRail:supply; double follower=v; const bool legacyFollower=eco||!(isRecto(model)||stockMarshall); if(legacyFollower&&model!=PreampModel::AmericanWhite&&!(model==PreampModel::BritishGold && arch==BritishGoldArchitecture::CustomHighGain)){{double lo=0,hi=followerSupply;for(int j=0;j<22;++j){double k=(lo+hi)*.5; if((eco?marshallKoren(followerSupply-k,v-k):triodeCurrent(followerSupply-k,v-k))>k/100000.)lo=k;else hi=k;} follower=(lo+hi)*.5;}}if(legacyFollower&&rectoSupply)rectoFollowerCurrent=follower/100000.;if(legacyFollower&&(modernJose||stockMarshall))godzillaFollowerCurrent=follower/100000.;if(followerDC==0)followerDC=follower;followerDC+=dt/(.02+dt)*(follower-followerDC);v=(follower-followerDC); if(model==PreampModel::BritishGold && arch==BritishGoldArchitecture::CustomHighGain)v=(follower-followerDC);
 const bool clipping=model==PreampModel::BritishGold && arch!=BritishGoldArchitecture::BritishGold80s;
 if(clipping&&!postEQ)v=modernJose?kongEra.process(v,dt,era,volume,model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Godzilla):jose.process(v,dt,era,volume);
 const bool rectoFamily=isRecto(model);const bool modern=rectoFamily&&(rectoPresenceMode<0?(rectoModern(recto)||rectoRaw(recto)):rectoPresenceMode!=0);
 const bool narrow=recto==AmericanDiamondVoice::EarlyOrangeModern||recto==AmericanDiamondVoice::EarlyOrange||recto==AmericanDiamondVoice::MultiChannel3Modern||recto==AmericanDiamondVoice::MultiChannel3Vintage;
 const bool rk3=recto==AmericanDiamondVoice::MultiChannel3Modern||recto==AmericanDiamondVoice::MultiChannel3Vintage;
 const bool rk4=recto==AmericanDiamondVoice::MultiChannel4Modern||recto==AmericanDiamondVoice::MultiChannel4Vintage;
 const double presenceR=modern?22000.+(rk3?10000.*(1.-audioPot(1.-std::clamp(presence,0.,1.))):((narrow||recto==AmericanDiamondVoice::EarlyRed||recto==AmericanDiamondVoice::EarlyRedVintage)?25000.:100000.)*std::clamp(presence,0.,1.)):0.;
 if(rectoFamily){p.cb=20e-9;p.cm=20e-9;}
 // Native master is a loaded divider terminating the tone stack.
 const bool nativeMaster=masterPosition>=0.&&(stockMarshall||modernJose||rectoFamily||model==PreampModel::AmericanWhite);
 const double t=std::clamp(masterPosition,0.,1.);
 const double pot=1e6, load=model==PreampModel::AmericanWhite?10e6:stockMarshall?2e6:1e6;
 const double lower=std::max(1.,pot*t), upper=std::max(1.,pot*(1.-t));
 const double shunt=lower*load/(lower+load);
 const double termination=nativeMaster?upper+shunt:1e6;
 const double wiper=nativeMaster?(t==0.?0.:shunt/termination):1.;
 // Solve actual tone-stack input current against cathode follower KCL.
 // Restore legacy follower for the stock 800 and shared Jose base; retain coupled clipping path above.
 if(!stockMarshall&&traditional&&postEQ){
  constexpr double portR=1.;
  const double b=audioPot(bass);
  const double i0=tonePort(dt,b,mid,treble,p,0.,25000.,0.,3e-9,termination);
  const double eqG=std::max(0.,1.-tone.inverse[5][5]);
  const double dc=followerDC;
  double lo=0.,hi=followerSupply;
  for(int j=0;j<36;++j){
   double k=(lo+hi)*.5;
   double current=eco?marshallKoren(followerSupply-k,trialDriverGrid-k):triodeCurrent(followerSupply-k,trialDriverGrid-k);
   if(current>k/100000.+eqG*(k-dc)+i0)lo=k;else hi=k;
  }
  double k=(lo+hi)*.5;
  if(stockMarshall)godzillaFollowerCurrent=eco?marshallKoren(followerSupply-k,trialDriverGrid-k):triodeCurrent(followerSupply-k,trialDriverGrid-k);
  double result=tone.process(k-dc,dt,b,mid,treble,p.slope,p.ct,p.cb,p.cm,portR,0.,25000.,0.,3e-9,termination);
  if(postJose){if(era!=JoseEra::Open)result=jose.process(result,dt,era,volume);else result*=volume;}else if(traditional&&postEQ)result=jose.process(result,dt,era,volume);
  return result*wiper;
 }
 if(model==PreampModel::AmericanWhite){
  v=tone.process(v,dt,audioPot(bass),mid,treble,p.slope,p.ct,p.cb,p.cm,470000.,47000.,50000.,33000.,10e-9,termination,true)*wiper;
  if(!nativeMaster)return v;
  // Provisional AC-coupled follower and return triode, matching the diagnostic topology.
  double lo=0.,hi=supply;for(int j=0;j<22;++j){double k=(lo+hi)*.5;if(((peaveyKorenMask&32)?marshallKoren(supply-k,100.+v-k):triodeCurrent(supply-k,100.+v-k))>k/100000.)lo=k;else hi=k;}
  double f=(lo+hi)*.5;if(postFollowerDC==0.)postFollowerDC=f;postFollowerDC+=dt/(.02+dt)*(f-postFollowerDC);
  const StageSpec recovery{68000.,3300.,4.7e-9,47e-9,1e6,1.,0.};
  double p=postRecovery.process(f-postFollowerDC,supply,dt,recovery,1.,0.,false,false,1.,false,false,1e6,-1,-1,false,false,(peaveyKorenMask&128)!=0);
  if(postRecoveryDC==0.)postRecoveryDC=p;postRecoveryDC+=dt/(.02+dt)*(p-postRecoveryDC);return p-postRecoveryDC;
 }
 const bool revFStack=model==PreampModel::AmericanDiamondOrange||model==PreampModel::AmericanDiamondRed;
 // Shared loaded follower: keep native circuit values and post-EQ clipping.
 if(!eco&&(rectoFamily||stockMarshall)){
  const double b=audioPot(bass);
  const double i0=tonePort(dt,b,mid,treble,p,presenceR,25000.,revFStack?1100000.:0.,3e-9,termination,
                          rk4?(modern?1.:1e7):0.,rk4?180e-12:0.,(rk3||rk4)?220000.:0.,(rk3||rk4)?100e-12:0.,rectoFamily);
  const double eqG=std::max(0.,1.-tone.inverse[5][5]);
  const double rs=stages[p.count-1].plateSource(p.stages[p.count-1]);
  double k=0.,ip=0.;
  const double w=sharedFollower.loaded(trialDriverGrid,followerSupply,dt,JoseEra::Open,1.,eqG,i0,[](double vp,double vg){return marshallKoren(vp,vg);},k,ip,0.,0.,0.,true,100000.,false,true,0.,0.,rs,1e-4);
  if(rectoFamily)rectoFollowerCurrent=ip;else godzillaFollowerCurrent=ip;
  double result=tone.process(w,dt,b,mid,treble,p.slope,p.ct,p.cb,p.cm,1.,presenceR,25000.,revFStack?1100000.:0.,3e-9,termination,false,nullptr,rk4?(modern?1.:1e7):0.,rk4?180e-12:0.,(rk3||rk4)?220000.:0.,(rk3||rk4)?100e-12:0.,rectoFamily);
  if(postJose){if(era!=JoseEra::Open)result=jose.process(result,dt,era,volume);else result*=volume;}
  else if(clipping&&postEQ)result=jose.process(result,dt,era,volume);
  return result*wiper;
 }

 // Rev F R215: approximate deselected stack by its nominal 100k AC input impedance in series with 1M. No second solver.
 v=tone.process(v,dt,(stockMarshall||traditional||modernJose||rectoFamily)?audioPot(bass):bass,mid,treble,p.slope,p.ct,p.cb,p.cm,model==PreampModel::BritishGold && arch==BritishGoldArchitecture::CustomHighGain?38000.:600.,presenceR,25000.,revFStack?1100000.:0.,3e-9,termination,false,nullptr,rk4?(modern?1.:1e7):0.,rk4?180e-12:0.,(rk3||rk4)?220000.:0.,(rk3||rk4)?100e-12:0.,rectoFamily);
 if(postJose){if(era!=JoseEra::Open)v=jose.process(v,dt,era,volume);else v*=volume;}else if(clipping&&postEQ)v=modernJose?kongEra.process(v,dt,era,volume,model==PreampModel::BritishGold&&arch==BritishGoldArchitecture::Godzilla):jose.process(v,dt,era,volume);return v*wiper;
 }
};
}


