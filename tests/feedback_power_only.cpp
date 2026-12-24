#include "UniformRack.h"
#include <iostream>
#include <memory>
using namespace uhg;using namespace uhg::trident;using namespace uhg::processing;
int main(){
 constexpr int sr=48000,N=4800,fac=2;
 for(double input:{.5,4.})for(int hz:{100,4000})for(int r:{80000,115000,200000,270000,330000,470000,680000,1000000,0})for(double control:{0.,.5,1.}){
  Settings s;s.presence=hz==4000?control:.5;s.resonance=hz==100?control:.5;
  auto a=std::make_unique<UniformAmp>();a->prepare(sr,2,s,fac,RateFilter::ShortFIR);a->power.controls.diamondFeedbackR=r?r:80000;a->power.controls.disableFeedback=!r;
  AmpLane::AAScope aa;std::array<double,11> re{},im{};double dc=0,alpha=1-std::exp(-2*pi*8/sr);
  for(int n=0;n<2*N;n++){double v[8]{};for(int j=0;j<fac;j++){double x=input*std::sin(2*pi*hz*(n*fac+j)/(sr*fac));v[j]=a->power.step(x,true);}double y=a->out.down(v,fac);dc+=alpha*(y-dc);y-=dc;
   if(!std::isfinite(y)||std::abs(y)>10)return 1;
   if(n>=N)for(int h=1;h<=10&&h*hz<sr/2;h++){double ang=2*pi*hz*h*n/sr;re[h]+=y*std::cos(ang);im[h]+=y*std::sin(ang);}
  }
  double f=2*std::hypot(re[1],im[1])/N,dist=0;for(int h=2;h<=10&&h*hz<sr/2;h++){double t=2*std::hypot(re[h],im[h])/N;dist+=t*t;}
  std::cout<<input<<','<<hz<<','<<r<<','<<control<<','<<20*std::log10(f)<<','<<100*std::sqrt(dist)/f<<std::endl;
 }
}
