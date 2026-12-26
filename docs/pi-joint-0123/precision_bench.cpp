#include "UniformRack.h"
#include <chrono>
#include <ctime>
#include <fstream>
#include <iostream>
#include <memory>
using namespace uhg;using namespace uhg::trident;using namespace uhg::processing;
double now(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec*1.e9+t.tv_nsec;}
int main(int argc,char**argv){std::ofstream raw(argv[1],std::ios::binary);
 constexpr int N=2048,B=128;std::cout<<"lane,factor,classic,stimulus,median_ns,worst_ns,feedback_calls,limits\n";
 for(int lane=0;lane<3;lane++)for(int f:{2,4,8})for(bool classic:{false,true})for(int stim:{0,1,2}){if(lane!=2&&classic)continue;
  Settings s;s.gain=.75;s.master=.5;s.emeraldBoutique=classic;s.emeraldLoose=classic;s.pedal.enabled=(stim==1);
  auto amp=std::make_unique<UniformAmp>();SharedInput src;src.prepare(B,f,RateFilter::ShortFIR);amp->prepare(48000,lane,s,f,RateFilter::ShortFIR);
  float x[B],y[B];double noise=0.;unsigned rng=24201;std::vector<double> times;
  unsigned long long oldCalls=0,oldLimits=0;
  for(int k=-N;k<N;k+=B){
   for(int j=0;j<B;j++){int i=k+j;rng=1664525u*rng+1013904223u;noise+=.19*((double(rng)/4294967296.-.5)*2.-noise);
    x[j]=stim==2?.2*noise:.1*std::sin(i*2*pi*1000/48000.)+(stim==1?.05*std::sin(i*2*pi*2700/48000.):0);}
   src.process(x,x,B,false);auto t=now();amp->process(y,src.get(Input::Mono,false),B);double ns=(now()-t)/B;
   for(float v:y)if(!std::isfinite(v))return 2;
   if(k<0){oldCalls=amp->power.auditFeedbackCalls;oldLimits=amp->power.auditFeedbackExhausted;}else{times.push_back(ns);raw.write(reinterpret_cast<char*>(y),sizeof y);}
  }
  std::sort(times.begin(),times.end());std::cout<<lane<<','<<f<<','<<classic<<','<<stim<<','<<times[times.size()/2]<<','<<times.back()<<','<<amp->power.auditFeedbackCalls-oldCalls<<','<<amp->power.auditFeedbackExhausted-oldLimits<<'\n';
 }}
