#include "UniformRack.h"
#include <memory>
#include <iostream>
#include <iomanip>
using namespace uhg;using namespace uhg::trident;using namespace uhg::processing;
int main(){
 constexpr int sr=48000,N=4800,fac=2;
 for(bool classic:{false,true})for(double master:{.2,.75})for(int hz:{100,330,1000,4000})for(int r:{80000,115000,200000}){
  Settings s;s.emeraldBoutique=classic;s.gain=.6;s.master=master;s.presence=.5;s.resonance=.5;s.emeraldLoose=r==200000;
  auto a=std::make_unique<UniformAmp>();a->prepare(sr,2,s,fac,RateFilter::ShortFIR);a->power.controls.diamondFeedbackR=r;
  RateCascade up;up.prepare(RateFilter::ShortFIR);AmpLane::AAScope aa;
  std::array<double,11> re{},im{};double peak=0,sq=0;
  for(int n=0;n<3*N;n++){
   double x[8]{.05*std::sin(2*pi*hz*n/sr)};up.up(x,fac);double y=a->tick(x);
   if(!std::isfinite(y)||std::abs(y)>10)return 1;
   if(n>=2*N){peak=std::max(peak,std::abs(y));sq+=y*y;for(int h=1;h<=10&&h*hz<sr/2;h++){double ang=2*pi*hz*h*n/sr;re[h]+=y*std::cos(ang);im[h]+=y*std::sin(ang);}}
  }
  double f=2*std::hypot(re[1],im[1])/N,dist=0;
  for(int h=2;h<=10&&h*hz<sr/2;h++){double t=2*std::hypot(re[h],im[h])/N;dist+=t*t;}
  std::cout<<classic<<','<<master<<','<<hz<<','<<r<<','<<20*std::log10(f)<<','<<100*std::sqrt(dist)/f<<','<<peak<<','<<std::sqrt(sq/N)<<'\n';
 }
}
