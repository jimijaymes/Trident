#pragma once
#include "core/MixedRate.h"
#include <condition_variable>
#include <mutex>
#include <thread>
#include <atomic>
namespace uhg::processing {
enum class RateFilter { LongFIR, Allpass, ShortFIR, StrongFIR };
// Integer-delay symmetric halfband; coefficient generation stored in test documentation.
struct ShortHalf {
 double z[128]{};int pos=0,n=33;const double* h=nullptr;
 static constexpr double a[]={
0,-0.00017430009376125292,0,0.00097174897909694906,0,-0.0033418568830382443,0,0.0089010771338506062,0,-0.020271159189583426,0,0.042541610644675376,0,-0.091958183997022644,0,0.31333106340578265,0.5,0.31333106340578265,0,-0.091958183997022644,0,0.042541610644675376,0,-0.020271159189583426,0,0.0089010771338506062,0,-0.0033418568830382443,0,0.00097174897909694906,0,-0.00017430009376125292,0};
 static constexpr double b[]={
0,-6.8820480392711581e-05,0,0.00027262835514083207,0,-0.00076617923112913609,0,0.0017740980627137953,0,-0.0036153288014962978,0,0.0067246769788765863,0,-0.011707831460378489,0,0.019501985124118448,0,-0.031872972255309759,0,0.053198433463737815,0,-0.099503746245201183,0,0.31606305648932015,0.5,0.31606305648932015,0,-0.099503746245201183,0,0.053198433463737815,0,-0.031872972255309759,0,0.019501985124118448,0,-0.011707831460378489,0,0.0067246769788765863,0,-0.0036153288014962978,0,0.0017740980627137953,0,-0.00076617923112913609,0,0.00027262835514083207,0,-6.8820480392711581e-05,0};
 void configure(bool strong){*this=ShortHalf{};n=strong?49:33;h=strong?b:a;}
 void put(double x){z[pos]=z[pos+64]=x;}
 void next(){pos=(pos+1)&63;}
 double odd()const{const double* x=z+pos+64;double y=0.;
  for(int k=1;k<n/2;k+=2)y+=h[k]*(x[-k]+x[-(n-1-k)]);return y;
 }
 template<class F>void up(double v,F emit){put(2*v);double a=.5*z[(pos-n/2)&63];next();put(0);double b=odd();next();emit(a);emit(b);}
 template<class F>void down(double a,double b,F emit){put(a);double y=odd()+.5*z[(pos-n/2)&63];next();put(b);next();emit(y);}
};
struct RateStage{
 Resampler old;ShortHalf shortFir;RateFilter mode=RateFilter::ShortFIR;
 void prepare(RateFilter f){old=Resampler{};mode=f;old.iir=f==RateFilter::Allpass;shortFir.configure(f==RateFilter::StrongFIR);}
 template<class F>void up(double x,F emit){if(mode==RateFilter::ShortFIR||mode==RateFilter::StrongFIR)shortFir.up(x,emit);else old.up(x,emit);}
 template<class F>void down(double x,double y,F emit){if(mode==RateFilter::ShortFIR||mode==RateFilter::StrongFIR)shortFir.down(x,y,emit);else old.down(x,y,emit);}
};
// 61-tap, integer-delay thirdband for the 3x audition. The two noncentral
// phases sum to 1/3 each. HIIR halfbands cannot implement a factor of three.
struct ThirdFIR {
 static constexpr double h[]={0, -0.00016296430168191725, -0.00026876168896661278, 0, 0.0005939758772566014, 0.00082802118450742417, 0, -0.0014812077764444988, -0.0019197235937068941, 0, 0.0030764342406552408, 0.003820658181384334, 0, -0.005718896584284169, -0.0069115943059289402, 0, 0.0099109485345760303, 0.011787434378924936, 0, -0.016554028787016492, -0.019607662995786708, 0, 0.027767955632229509, 0.033404946775851548, 0, -0.050723905787924128, -0.065348739699506733, 0, 0.13603775542820884, 0.27480268862098595, 0.33333333333333331, 0.27480268862098595, 0.13603775542820884, 0, -0.065348739699506733, -0.050723905787924128, 0, 0.033404946775851548, 0.027767955632229509, 0, -0.019607662995786708, -0.016554028787016492, 0, 0.011787434378924936, 0.0099109485345760303, 0, -0.0069115943059289402, -0.005718896584284169, 0, 0.003820658181384334, 0.0030764342406552408, 0, -0.0019197235937068941, -0.0014812077764444988, 0, 0.00082802118450742417, 0.0005939758772566014, 0, -0.00026876168896661278, -0.00016296430168191725, 0};
 double z[128]{};int pos=0;
 void put(double x){z[pos]=z[pos+64]=x;}
 void next(){pos=(pos+1)&63;}
 double dot(int phase=0,int stride=1)const{const double* x=z+pos+64;double y=0;
  for(int k=phase;k<61;k+=stride)y+=h[k]*x[-k];return y;}
 void up(double* u){put(3*u[0]);u[0]=z[(pos-30)&63]/3.;next();put(0);u[1]=dot(1,3);next();put(0);u[2]=dot(2,3);next();}
 double down(const double* u){put(u[0]);double y=dot();next();put(u[1]);next();put(u[2]);next();return y;}
};
struct RateCascade{
 RateStage stage[3];ThirdFIR third;
 void prepare(RateFilter f){for(auto& x:stage)x.prepare(f);third=ThirdFIR{};}
 void up(double* u,int factor){if(factor==3){third.up(u);return;}double dst[8];for(int n=1,j=0;n<factor;n*=2,++j){int k=0;for(int i=0;i<n;++i)stage[j].up(u[i],[&](double x){dst[k++]=x;});std::copy_n(dst,2*n,u);}}
 double down(double* u,int factor){if(factor==3)return third.down(u);double dst[8];for(int n=factor,j=0;n>1;n/=2,++j){int k=0;for(int i=0;i<n;i+=2)stage[j].down(u[i],u[i+1],[&](double x){dst[k++]=x;});std::copy_n(dst,n/2,u);}return u[0];}
};
inline int rateLatency(int f,RateFilter mode){
 if(f==1)return 0;
 if(f==3)return 20;
 if(mode==RateFilter::Allpass)return f==2?2:3; // approximate DC group delay; nonlinear phase
 const int d=mode==RateFilter::ShortFIR?16:mode==RateFilter::StrongFIR?24:64;
 return f==2?d:f==4?d*3/2:d*7/4;
}
}
