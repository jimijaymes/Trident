#include "../TridentDSP.h"
#include <iostream>
#include <iomanip>
#include <memory>
using namespace uhg;
using namespace uhg::trident;
int main(){
 std::cout<<"test,rate,frequency,setting,fundamental_db,thd_pct,rms\n"<<std::setprecision(8);
 for(int rate:{48000,96000})for(double f:{82.,160.,330.,660.,1000.,2000.,4000.,8000.})for(double m:{0.,.25,.5,.75,1.}){
  AC50EQ eq;double sinSum=0,cosSum=0,ss=0;int n=rate/2;
  for(int i=0;i<2*n;++i){
   double a=2*processing::pi*f*i/rate,x=std::sin(a);
   realtimeOptTrial=4;const double y=eq.process(x,1./rate,.5,.5,1,3,5,22e-9,100000.,0.,0,.35,boutiqueMidResistance(m));
   if(i>=n){sinSum+=y*std::sin(a);cosSum+=y*std::cos(a);ss+=y*y;}
  }
  double amp=2*std::hypot(sinSum,cosSum)/n;
  std::cout<<"mid_stack,"<<rate<<','<<f<<','<<m<<','<<20*std::log10(amp)<<",0,"<<std::sqrt(ss/n)<<'\n';
 }
 // Full amplifier: input amplitude low/high, native mid, cut, boost.
 for(int lane:{1,2})for(int variant=0;variant<3;++variant)for(double level:{.025,.15}){
  Settings s;s.presence=lane==2?0.:.5;s.master=.35;
  if(lane==1){if(variant==2)s.boost=true;else if(variant==1)continue;}
  else if(variant==0)s.mid=0.;else if(variant==2)s.mid=1.;
  const int rate=48000,n=9600;const double f=330.;
  auto a=std::make_unique<AmpLane>();a->prepare(rate,lane,s);
  double hsin[10]{},hcos[10]{},ss=0;
  for(int i=0;i<2*n;++i){const double th=2*processing::pi*f*i/rate,y=a->tick(level*std::sin(th));if(!std::isfinite(y))return 1;if(i>=n){for(int k=1;k<10;++k){hsin[k]+=std::sin(k*th)*y;hcos[k]+=std::cos(k*th)*y;}ss+=y*y;}}
  double fundamental=std::hypot(hsin[1],hcos[1]),sum=0;for(int k=2;k<10;++k)sum+=hsin[k]*hsin[k]+hcos[k]*hcos[k];
  std::cout<<(lane==1?"velociraptor_boost_":"boutique_mid_")<<level<<','<<rate<<','<<f<<','<<variant<<','<<20*std::log10(2*fundamental/n)<<','<<100*std::sqrt(sum)/fundamental<<','<<std::sqrt(ss/n)<<'\n';
 }
}
