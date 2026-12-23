#pragma once
#include "Amp.h"
#include <vector>
#include <algorithm>
#include <thread>
#include <atomic>
#include <array>
#include <chrono>
namespace uhg::processing {
constexpr double pi=3.141592653589793;
struct FIR {
  std::vector<double> h,z; size_t pos=0;
  FIR(int factor){int half=32*factor;h.resize(2*half+1);z.resize(h.size());double sum=0;for(int i=-half;i<=half;++i){double fc=.45/factor;double w=.42+.5*cos(pi*i/half)+.08*cos(2*pi*i/half);double v=(i?sin(2*pi*fc*i)/(pi*i):2*fc)*w;h[i+half]=v;sum+=v;}for(double &v:h)v/=sum;}
  double tick(double x){z[pos]=x;double y=0;size_t j=pos;for(double v:h){y+=v*z[j];j=j?j-1:z.size()-1;}pos=(pos+1)%z.size();return y;}
};
struct Half {
  std::array<double,129> h{}; double z[129]{},mirror[258]{}; int pos=0;
  bool mirrorValid=false;
  void put(double x){z[pos]=x;if(stageOptTrial&4){if(!mirrorValid){std::copy(z,z+129,mirror);std::copy(z,z+129,mirror+129);mirrorValid=true;}else mirror[pos]=mirror[pos+129]=x;}else mirrorValid=false;}
  Half(){double sum=0;for(int i=-64;i<=64;++i){double w=.42+.5*cos(pi*i/64)+.08*cos(2*pi*i/64);h[i+64]=(i?sin(pi*i/2)/(pi*i):.5)*w;sum+=h[i+64];}for(auto &v:h)v/=sum;}
  double oddSum() const {double y=0;if(stageOptTrial&4){const double* v=mirror+pos+129;for(int k=1;k<129;k+=2)y+=h[k]*v[-k];}else if(realtimeOptTrial&8){int j=pos-1;if(j<0)j+=129;for(int k=1;k<129;k+=2){y+=h[k]*z[j];j-=2;if(j<0)j+=129;}}else for(int k=1;k<129;k+=2)y+=h[k]*z[(pos-k+129)%129];return y;}
  double push(double x,bool output){put(x);double y=0;if(output){y=oddSum();y+=h[64]*z[(pos-64+129)%129];}pos=(pos+1)%129;return y;}
  template<class F> void up(double x,F emit){put(2*x);double a=h[64]*z[(pos-64+129)%129];pos=(pos+1)%129;put(0.);double b=oddSum();pos=(pos+1)%129;emit(a);emit(b);}
  template<class F> void down(double a,double b,F emit){push(a,false);emit(push(b,true));}
};
struct AP {double x=0,y=0;double tick(double v,double a){double o=a*(v-y)+x;x=v;y=o;return o;}};
struct Resampler {
  Half fir; AP a[3],b[3]; bool iir=false;
  double branch(double x,bool odd){static constexpr double c[]={.036681502163648,.274631759379454,.561098969787919,.769741833862266,.892260818003879,.962094548378084};for(int k=0;k<3;++k)x=(odd?b[k]:a[k]).tick(x,c[2*k+odd]);return x;}
  template<class F> void up(double x,F emit){if(iir){emit(branch(x,false));emit(branch(x,true));}else fir.up(x,emit);}
  template<class F> void down(double x,double y,F emit){if(iir)emit(.5*(branch(x,true)+branch(y,false)));else fir.down(x,y,emit);}
};
template<class E> struct Split {
  E pre,power; std::thread worker; std::atomic<bool> quit{false}, pending{false}; std::atomic<int> ready{0}; const float* input=nullptr; int count=0, filter=0; std::vector<double> volts;
 ~Split(){stopBuffered();stop();}
 void stop(){if(worker.joinable()){quit.store(true,std::memory_order_release);worker.join();}quit.store(false,std::memory_order_relaxed);pending.store(false,std::memory_order_relaxed);}
 void start(int capacity){stop();volts.resize(size_t(capacity)*16);worker=std::thread([this]{for(;;){if(quit.load(std::memory_order_acquire))return;if(!pending.exchange(false,std::memory_order_acquire)){std::this_thread::sleep_for(std::chrono::microseconds(50));continue;}aaTrial=filter;for(int i=0;i<count;++i){first(input[i],&volts[size_t(i)*16]);ready.store(i+1,std::memory_order_release);}aaTrial=0;}});}
 bool parallel(float* x,int n,int aa){if(!worker.joinable()||size_t(n)*16>volts.size())return false;input=x;count=n;filter=aa;ready.store(0,std::memory_order_relaxed);pending.store(true,std::memory_order_release);for(int i=0;i<n;++i){while(ready.load(std::memory_order_acquire)<=i)std::this_thread::yield();double y=second(&volts[size_t(i)*16]);x[i]=std::isfinite(y)?float(y):0.f;}return true;}
 using Control=decltype(pre.controls);
 struct Job {std::vector<float> in,out;std::vector<double> voltage;Control controls;int n=0,aa=0;};
 std::array<Job,32> jobs; std::thread preWorker,powerWorker; std::atomic<bool> ending{false};std::atomic<unsigned long long> submitted{0},preDone{0},powerDone{0};unsigned long long consumed=0,epochStart=0;int capacity=0;std::atomic<unsigned long long> underruns{0};
 void stopBuffered(){ending.store(true);if(preWorker.joinable())preWorker.join();if(powerWorker.joinable())powerWorker.join();}
 void reserveBuffered(int cap){outputBlock.resize(cap);for(auto& j:jobs){j.in.resize(cap);j.out.resize(cap);j.voltage.resize(size_t(cap)*16);}}
 void startBuffered(int cap){stopBuffered();if(cap<=0||size_t(cap)>jobs[0].in.size())return;capacity=cap;submitted=preDone=powerDone=0;consumed=epochStart=0;offset=0;ending=false;
 preWorker=std::thread([this]{unsigned long long k=0;while(!ending.load()){if(k>=submitted.load(std::memory_order_acquire)){std::this_thread::sleep_for(std::chrono::microseconds(50));continue;}auto& j=jobs[k%32];pre.controls=j.controls;aaTrial=j.aa;for(int i=0;i<j.n;++i)first(j.in[i],&j.voltage[size_t(i)*16]);aaTrial=0;preDone.store(++k,std::memory_order_release);}});
 powerWorker=std::thread([this]{unsigned long long k=0;while(!ending.load()){if(k>=preDone.load(std::memory_order_acquire)){std::this_thread::sleep_for(std::chrono::microseconds(50));continue;}auto& j=jobs[k%32];power.controls=j.controls;for(int i=0;i<j.n;++i){double y=second(&j.voltage[size_t(i)*16]);j.out[i]=std::isfinite(y)?float(y):0.f;}powerDone.store(++k,std::memory_order_release);}});}
 bool drained() const {return powerDone.load(std::memory_order_acquire)==submitted.load(std::memory_order_acquire);}
 void beginEpoch(){offset=0;consumed=epochStart=submitted.load(std::memory_order_relaxed);}
 // Host callbacks may cut a worker block anywhere, even between two
 // consecutive samples. Keep the job size and reported latency constant.
 std::vector<float> outputBlock;
 int offset=0;
 bool canSubmit=false;
 bool bufferedSamples(float* x,int n,int frames,int aa,int delay,const Control& c){
  if(n<=0||frames<=0||frames>capacity||!preWorker.joinable())return false;
  while(n>0){
   const auto k=submitted.load(std::memory_order_relaxed);
   auto& j=jobs[k%jobs.size()];
   if(offset==0){
    const auto done=powerDone.load(std::memory_order_acquire);
    if(k-epochStart<(unsigned)delay){
     std::fill_n(outputBlock.begin(),frames,0.f);
    }else{
     const auto target=k-delay;
     if(target>=consumed&&target<done){
      std::copy_n(jobs[target%jobs.size()].out.begin(),frames,outputBlock.begin());
      consumed=target+1;
     }else{
      ++underruns;
      std::fill_n(outputBlock.begin(),frames,0.f);
     }
    }
    // Never overwrite a slot still owned by the worker threads.
    if(k-consumed>=jobs.size()&&done>consumed)consumed=done;
    canSubmit=k-consumed<jobs.size();
    if(canSubmit){j.n=frames;j.aa=aa;j.controls=c;}
   }
   const int take=std::min(n,frames-offset);
   if(canSubmit)std::copy_n(x,take,j.in.begin()+offset);
   std::copy_n(outputBlock.begin()+offset,take,x);
   x+=take;n-=take;offset+=take;
   if(offset==frames){
    if(canSubmit)submitted.store(k+1,std::memory_order_release);
    offset=0;
   }
  }
  return true;
 }
 bool buffered(float* x,int n,int aa,int delay,const Control& c){
  return bufferedSamples(x,n,n,aa,delay,c);
 }
 Resampler up[3],mid[3],midSecond[3],out[3]; int pf,wf; double dc=0,alpha;
  Split()=default;
 void prepare(double rate,int p,int w,bool iir){pf=p;wf=w;alpha=1-exp(-2*pi*8/rate);dc=0;for(int j=0;j<3;++j){up[j]=Resampler{};mid[j]=Resampler{};midSecond[j]=Resampler{};out[j]=Resampler{};up[j].iir=mid[j].iir=midSecond[j].iir=out[j].iir=iir;}pre.prepare(rate*pf);power.prepare(rate*wf);}
   void first(double x,double* dst){realtimeOptTrial=15u;stageOptTrial=7u;double u[8]{x},v[8]{},tmp[8]{};for(int n=1,j=0;n<pf;n*=2,++j){int k=0;for(int i=0;i<n;++i)up[j].up(u[i],[&](double a){tmp[k++]=a;});std::copy(tmp,tmp+2*n,u);}const bool dual=pre.controls.preamp==PreampModel::BritishDiamond&&pre.controls.ac50.architecture>=3&&!pre.controls.vintage.enabled;for(int i=0;i<pf;++i){u[i]=pre.step(u[i],false,true);v[i]=dual?pre.ac50Preamp.strayNormal:0.;}for(int n=pf,j=0;n>wf;n/=2,++j){int k=0;for(int i=0;i<n;i+=2)mid[j].down(u[i],u[i+1],[&](double a){tmp[k++]=a;});std::copy(tmp,tmp+n/2,u);k=0;for(int i=0;i<n;i+=2)midSecond[j].down(v[i],v[i+1],[&](double a){tmp[k++]=a;});std::copy(tmp,tmp+n/2,v);}std::copy(u,u+wf,dst);std::copy(v,v+wf,dst+8);}
  double second(const double* src){realtimeOptTrial=15u;stageOptTrial=7u;double u[8]{},tmp[8]{};for(int i=0;i<wf;++i){power.ac50Preamp.strayNormal=src[8+i];u[i]=power.step(src[i],true);}for(int n=wf,j=0;n>1;n/=2,++j){int k=0;for(int i=0;i<n;i+=2)out[j].down(u[i],u[i+1],[&](double a){tmp[k++]=a;});std::copy(tmp,tmp+n/2,u);}dc+=alpha*(u[0]-dc);return u[0]-dc;}

};

}

