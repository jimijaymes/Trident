#include "UniformRack.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <memory>
using namespace uhg; using namespace uhg::trident; using namespace uhg::processing;
int main(int argc,char**argv){
 std::ofstream raw(argv[1],std::ios::binary);std::cout<<std::setprecision(16)<<"lane,config,setting,noise,feedback_calls,limits,max_feedback_residual,max_primary_residual,max_screen_residual,peak,rms\n";
 constexpr int B=128,N=4096;
 for(int lane=0;lane<3;lane++)for(int config=0;config<3;config++)for(int setting=0;setting<(lane==0?1:lane==1?2:4);setting++)for(bool noise:{false,true}){
  const int rate=config==0?44100:config==1?48000:96000,factor=config==0?1:4;
  auto filter=config==2?RateFilter::Allpass:RateFilter::ShortFIR;
  Settings s;s.gain=.65;s.master=.45;s.boost=lane==1&&setting;s.emeraldBoutique=setting&1;s.emeraldLoose=setting&2;
  auto amp=std::make_unique<UniformAmp>();SharedInput src;src.prepare(B,factor,filter);amp->prepare(rate,lane,s,factor,filter);
  auto& p=amp->power; auto calls=p.auditFeedbackCalls,limits=p.auditFeedbackExhausted;
  unsigned rng=22497;double low=0.,peak=0.,sum=0.,maxFb=0.,maxP=0.,maxS=0.;
  for(int i=0;i<N;i+=B){
   if(i==N/4){s.gain=.9;s.presence=.85;s.resonance=.9;s.master=.75;amp->set(lane,s);}
   if(i==N/2){s.boost=!s.boost;s.emeraldLoose=!s.emeraldLoose;s.emeraldBoutique=!s.emeraldBoutique;amp->set(lane,s);}
   if(i==3*N/4){s.master=.3;amp->set(lane,s);}
   float x[B]{};
   for(int j=0;j<B;j++){int k=i+j;rng=1664525u*rng+1013904223u;low+=.17*((double(rng)/4294967296.-.5)*2.-low);
    const double level=i>=N/4&&i<N/2?.7:i>=N/2&&i<3*N/4?0.:.13;
    x[j]=float(level*(noise?low:.8*std::sin(2*pi*997*k/rate)+.2*std::sin(2*pi*2701*k/rate)));}
   src.process(x,x,B,false);
   AmpLane::AAScope aa;
   for(int j=0;j<B;j++){double y=amp->tick(src.get(Input::Mono,false)+size_t(j)*factor);
    if(!std::isfinite(y)||std::abs(y)>10.||!std::isfinite(p.fb))return 2;
    peak=std::max(peak,std::abs(y));sum+=y*y;maxFb=std::max(maxFb,p.auditFeedbackResidual);maxP=std::max(maxP,p.testPrimaryResidual);maxS=std::max(maxS,p.testScreenResidual);raw.write(reinterpret_cast<const char*>(&y),sizeof y);}
  }
  std::cout<<lane<<','<<config<<','<<setting<<','<<noise<<','<<p.auditFeedbackCalls-calls<<','<<p.auditFeedbackExhausted-limits<<','<<maxFb<<','<<maxP<<','<<maxS<<','<<peak<<','<<std::sqrt(sum/N)<<'\n';
 }
}
