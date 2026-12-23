#pragma once
#include <algorithm>
namespace jj::pedals {
// Backward-Euler nodal reduction of the second op amp. The two inputs
// see the same voltage in the linear region. The tone wiper's RC current
// splits between the input node and feedback branch with the pot position.
struct ActiveTone {
 double node=0,wiperCap=0,feedbackCap=0;
 double tick(double x,double tone,bool sd,double rate,double c6Scale=1.,double bright=0.){
  const double t=std::clamp(tone,0.,1.);
  const double g=1./(sd?10000.:1000.),gc=rate*(sd?18e-9:220e-9)/(1.+bright*.5);
  const double zc=1./(rate*(sd?27e-9:220e-9));
  const double gw=1./(zc+(sd?470.:220.)+20000.*t*(1.-t));
  const double gf=1./(sd?10000.:1000.),gcf=sd?rate*10e-9*c6Scale:0.;
  node=(g*x+gc*node+(1.-t)*gw*wiperCap)/(g+gc+(1.-t)*gw);
  const double current=(node-wiperCap)*gw;
  wiperCap+=zc*current;
  feedbackCap=(current*t+gcf*feedbackCap)/(gf+gcf);
  return node+feedbackCap;
 }
};
}
