#pragma once
#include <algorithm>
#include <cmath>

namespace uhg {
// Provisional primary-referred core parameters. Flux linkage is V*s, L in H.
// Odd anhysteretic magnetisation: i = lambda/L * (1 + k*(lambda/knee)^2).
// No claim of measured iron data or hysteresis. A positive incremental L
// gives a passive, stateful magnetising branch (not output waveshaping).
struct TransformerCoreSpec { double inductance, knee, saturation; double peakInductance=0., transition=0.; };
// Primary-referred lumped capacitance and core losses are provisional.
// Copper losses are distinct from the parallel magnetising branch.
struct TransformerParasitics {double primaryR,secondaryR,capacitance,coreR;};
inline TransformerParasitics transformerParasitics(int id){
 switch(id){
  case 1:return {100.,.4,240e-12,80000.};
  case 2:return {52.,.25,260e-12,65000.};
  case 3:return {75.,.25,150e-12,220000.};
  case 4:return {95.,.35,210e-12,110000.};
  // Hammond 1750U: primary DCR 31.92R, measured full 16-ohm tap 0.32R;
  // 8-ohm tap .226 estimated from winding length; capacitance assumed.
  // Rcore fitted to 1k/1V open-circuit series-L/|Z| data.
  case 5:return {31.92,.22627417,260e-12,144078.01570127};
  // SLO-like sensitivity trial: DCR, C, Rcore not measured.
  case 6:case 7:return {40.,.25,180e-12,150000.};
  // Exploratory values, not measured transformer specs.
  case 8:case 9:return {150.,.35,220e-12,100000.};
  case 10:case 11:return {100.,.40,250e-12,95000.};
  default:return {0.,0.,0.,0.};
 }
}
struct TransformerCompanion {
 double conductance, history, flux, dt, resistance;
 double current(double voltage) const { return history+conductance*voltage; }
 double nextFlux(double voltage) const {
  return flux+dt*(voltage-resistance*current(voltage));
 }
};
inline double magnetizingCurrent(TransformerCoreSpec s,double flux){
 const double x=flux/s.knee;
 if(s.peakInductance>s.inductance&&s.transition>0.){
  const double u=flux/s.transition;
  return flux*((1.+s.saturation*x*x)/s.peakInductance+(1./s.inductance-1./s.peakInductance)/std::sqrt(1.+u*u));
 }
 return flux/s.inductance*(1.+s.saturation*x*x);
}
inline TransformerCompanion transformerCompanion(TransformerCoreSpec s,double flux,double dt,double resistance=100.){
 const double x=flux/s.knee;
 double slope=(1.+3.*s.saturation*x*x)/s.inductance;
 if(s.peakInductance>s.inductance&&s.transition>0.){
  const double u=flux/s.transition,z=1.+u*u;
  slope=(1.+3.*s.saturation*x*x)/s.peakInductance+(1./s.inductance-1./s.peakInductance)/(z*std::sqrt(z));
 }
 const double g=dt*slope,den=1.+resistance*g;
 return {g/den,magnetizingCurrent(s,flux)/den,flux,dt,resistance};
}
}

