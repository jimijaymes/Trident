#pragma once
#include "Preamp.h"
namespace uhg {
// Experimental shared Emerald gain circuit; values describe a relay-switched
// four-triode cascade followed by a cathode follower. No separate presets or engines.
enum class EmeraldVoice { Boutique, HighGain };
struct EmeraldCircuit {
 bool high;
 double rk1,rp2,rk2,ck2,rk3,rk4,c1,c2,gainAWiperCap,gainAShunt,inter2Series,inter2Leak,edgeR,edgeC,snubber;
 explicit EmeraldCircuit(EmeraldVoice voice):high(voice==EmeraldVoice::HighGain),
  rk1(2000.),rp2(high?100000.:220000.),rk2(high?2700.:1500.),
  ck2(high?2.2e-6:.1e-6),rk3(high?2700.:1100.),rk4(1200.),
  c1(high?470e-12:1.5e-9),c2(high?1.5e-9:22e-9),gainAWiperCap(high?0.:1.5e-9),
  gainAShunt(high?0.:240000.),inter2Series(470000.),inter2Leak(high?220000.:470000.),
  edgeR(high?0.:100000.),edgeC(high?0.:10e-9),snubber(high?680e-12:0.){}
 static constexpr double pot=500000.,driverSeries=470000.,driverCoupling=10e-9,
  driverLeak=470000.,gridStop=100000.,followerR=56000.;
};
struct EmeraldPreamp {
 std::array<AC50Triode,4> stage{};
 std::array<AC50Link,3> link{};
 SupplyNetwork<3> ht;
 ToneStack tone;
 double dc=0.,snubPlate=0.,lastGain=-1.,gainTrack=0.,voiceFade=1.;
 std::array<double,4> plates{},cathodes{};
 EmeraldVoice active=EmeraldVoice::Boutique; bool ready=false;
 double process(double input,double supply,double dt,double gain,double bass,double mid,double treble,double master,EmeraldVoice voice){
  // Relay voice change: fade down before replacing the circuit state, then
  // fade in. Initial instantiation is unchanged from the measured trial.
  const double ramp=dt/.005;
  if(!ready){active=voice;ready=true;}
  if(active!=voice){voiceFade=std::max(0.,voiceFade-ramp);if(voiceFade==0.){*this=EmeraldPreamp{};active=voice;ready=true;voiceFade=0.;}}
  else voiceFade=std::min(1.,voiceFade+ramp);
  voice=active;
  const EmeraldCircuit c(voice);
  // One physical dual 500k audio pot, 7% resistance at midpoint.
  if(gain!=lastGain){lastGain=gain;constexpr double e=93./7.;static const double k=2.*std::log(e);gainTrack=gain<=0.?0.:gain>=1.?1.:std::expm1(k*gain)/(e*e-1.);}
  const double g=gainTrack;
  for(auto& s:stage)s.useKoren=true;
  const auto cur=[&](int i){return stage[i].ready?stage[i].current:.001;};
  ht.advance(supply,dt,{22000.,22000.,22000.},{33e-6,22e-6,22e-6},{cur(3)+stage[3].follower/c.followerR,cur(1)+cur(2),cur(0)});
  const double a=std::max(50.,ht.voltage[2]),b=std::max(50.,ht.voltage[1]),d=std::max(50.,ht.voltage[0]);
  double p=stage[0].process(input,a,dt,c.rk1,25e-6,false,false,220000.);
  // Two mechanically linked 500k audio tracks, permanently after V1 and V2.
  // Both voices share the 470k series attenuator ahead of B.
  // Boutique: wiper-to-ground capacitor and 470k grid stopper; HG unchanged.
  double v=link[0].process(p,dt,c.c1,g,0.,1.,c.high?1e6:0.,1e6,stage[1].cath,0.,c.pot,38000.,153e-12,-1.,0.,c.gainAShunt,0.,c.gainAWiperCap,c.high?c.gridStop:470000.);
  p=stage[1].process(v,b,dt,c.rk2,c.ck2,false,false,c.rp2);
  v=link[1].process(p,dt,c.c2,g,0.,c.inter2Series,0.,c.inter2Leak,stage[2].cath,0.,c.pot,38000.,153e-12,-1.,0.,0.,c.edgeR,c.edgeC,c.gridStop);
  p=stage[2].process(v,b,dt,c.rk3,1e-6,false,false,100000.);
  if(snubPlate==0.)snubPlate=p;
  snubPlate+=dt/(dt+38000.*c.snubber)*(p-snubPlate);
  v=link[2].process(snubPlate,dt,c.driverCoupling,1.,0.,c.driverSeries,c.high?0.:270000.,c.driverLeak,stage[3].cath,0.,1e12,38000.,153e-12,-1.,0.,0.,0.,0.,c.gridStop);
  const double f=stage[3].process(v,d,dt,c.rk4,0.,true,true,100000.,c.followerR,0.,0.,0.,true);
  if(dc==0.)dc=f;
  dc+=dt/(.022+dt)*(f-dc);
  for(int i=0;i<4;++i){plates[i]=stage[i].plate;cathodes[i]=stage[i].cath;}
  // One physical 1M audio master, loaded by the existing 1M PI input.
  const double m=audioPot(master),lo=std::max(1.,1e6*m),hi=std::max(1.,1e6*(1.-m));
  const double loadedLo=1./(1./lo+1./1e6),load=hi+loadedLo;
  // Common passive TMB, not a digital EQ: 68k slope, 150p treble,
  // two 22n caps, 25k linear mid, 1M bass, 250k treble.
  return tone.process(f-dc,dt,audioPot(bass),mid,treble,68000.,150e-12,22e-9,22e-9,600.,0.,25000.,0.,3e-9,load)*(loadedLo/load)*voiceFade;
 }
};
}
