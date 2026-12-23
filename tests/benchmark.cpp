#include "../TridentDSP.h"
#include <chrono>
#include <iostream>
#include <iomanip>
#include <memory>
using namespace uhg;
using namespace uhg::trident;
volatile double sink=0;
int main(int argc,char** argv){
 const int rate=argc>1?atoi(argv[1]):48000,fac=argc>2?atoi(argv[2]):1,n=rate/8;
 std::vector<double> x(n*2);std::cout<<"lane,rate,factor,input,variant,ns_sample,realtime_pct,rms,peak\n"<<std::setprecision(10);
 for(int lane=0;lane<3;++lane)for(double level:{.025,.15}){
  for(int i=0;i<n*2;++i)x[i]=level*(.8*std::sin(i*2*processing::pi*110/rate)+.2*std::sin(i*2*processing::pi*191/rate));
  std::array<std::array<double,3>,3> ns{},rms{},peak{};
  for(int k=0;k<3;++k)for(int j=0;j<3;++j){
   int v=(j+k)%3;Settings s;s.presence=lane==2?0.:.5;
   auto a=std::make_unique<AmpLane>();auto b=std::make_unique<processing::Split<LightEngine>>();
   if(v==0){b->pre.controls=b->power.controls=ampControls(lane,s,false);b->prepare(rate,fac,1,false);}
   else a->prepare(rate,lane,s,fac,v==2);
   AmpLane::AAScope aa;
   auto tick=[&](double z){if(v!=0)return a->tickScoped(z);double q[16]{};b->first(z,q);return b->second(q);};
   if(v==0)for(int i=0;i<int(rate*.025);++i)tick(0.);
   for(int i=0;i<n;++i)tick(x[i]);
   double ss=0,pk=0;auto t=std::chrono::steady_clock::now();
   for(int i=0;i<n;++i){const double y=tick(x[n+i]);if(!std::isfinite(y))return 1;ss+=y*y;pk=std::max(pk,std::abs(y));}
   ns[v][k]=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/n;rms[v][k]=std::sqrt(ss/n);peak[v][k]=pk;sink+=ss;
  }
  for(int v=0;v<3;++v){std::sort(ns[v].begin(),ns[v].end());std::cout<<lane<<','<<rate<<','<<fac<<','<<level<<','<<v<<','<<ns[v][1]<<','<<ns[v][1]*rate/1e7<<','<<rms[v][0]<<','<<peak[v][0]<<'\n';}
 }
}
