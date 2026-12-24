#pragma once
#include "TridentDSP.h"
#include "UniformRate.h"
namespace uhg::trident {
// Preallocated input interpolation bank. Mono is derived from the two
// linearly interpolated stereo channels, so every selected route stays warm.
struct SharedInput {
 processing::RateCascade left,right;std::vector<double> l,r,m;int factor=1;
 void prepare(int n,int f,processing::RateFilter mode){factor=f;l.resize(size_t(n)*f);r.resize(size_t(n)*f);m.resize(size_t(n)*f);left.prepare(mode);right.prepare(mode);}
 void process(const float* a,const float* b,int n,bool stereo){stageOptTrial=7;realtimeOptTrial=15;
  for(int i=0;i<n;++i){double x[8]{a[i]},y[8]{stereo?b[i]:a[i]};left.up(x,factor);if(stereo)right.up(y,factor);else std::copy_n(x,factor,y);
   for(int j=0;j<factor;j++){auto k=i*factor+j;l[k]=x[j];r[k]=y[j];m[k]=.5*(x[j]+y[j]);}}
 }
 const double* get(Input input,bool stereo)const{return !stereo||input==Input::Left?l.data():input==Input::Right?r.data():m.data();}
};
struct UniformAmp {
 LightEngine pre,power;SuperDrive pedal;processing::RateCascade out;double dc=0,alpha=0;int lane=0,factor=1;
 void set(int id,const Settings& s){lane=id;pre.controls=power.controls=ampControls(id,s,true);pedal.set(s.pedal);pre.controls.transformerTrial=false;pre.controls.ironProfileOverride=0;pre.controls.ironParasitics=false;pre.controls.ironLeakageH=-1.;}
 void prepare(double rate,int id,const Settings& s,int f,processing::RateFilter mode){
  factor=f;set(id,s);pedal.prepare(rate*f);pre.prepare(rate*f);power.prepare(rate*f);out.prepare(mode);dc=0;alpha=1-std::exp(-2*processing::pi*8/rate);
  AmpLane::AAScope aa;double zeros[8]{};for(int i=0;i<int(rate*.025);i++)tick(zeros);
 }
 double tick(const double* x){realtimeOptTrial=15;stageOptTrial=7;double v[8]{};
  for(int j=0;j<factor;j++)v[j]=power.step(pre.step(pedal.tick(x[j]),false,true),true);
  double y=out.down(v,factor);dc+=alpha*(y-dc);return std::isfinite(y-dc)?y-dc:0.;
 }
 void process(float* y,const double* x,int n){AmpLane::AAScope aa;for(int j=0;j<n;j++)y[j]=float(tick(x+j*factor));}
};
// Select only one full-rate bank per block. Prepare all audition banks outside
// the callback. Inactive banks do no DSP; switching recalls their earlier state.
struct UniformBank {
 SharedInput input;std::array<UniformAmp,3> amps;int factor=1;processing::RateFilter filter=processing::RateFilter::ShortFIR;
 void prepare(double rate,int n,const std::array<Settings,3>& settings,int f,processing::RateFilter mode){
  factor=f;filter=mode;input.prepare(n,f,mode);
  for(int i=0;i<3;i++)amps[i].prepare(rate,i,settings[i],f,mode);
 }
};
inline int uniformBankIndex(int factor,bool iir){return factor==1?0:factor==2?(iir?3:1):(iir?4:2);}
inline int uniformBankFactor(int index){return index==0?1:index==1||index==3?2:4;}
inline processing::RateFilter uniformBankFilter(int index){return index>=3?processing::RateFilter::Allpass:processing::RateFilter::ShortFIR;}
// Persistent lane workers; callback never locks a mutex, allocates, creates a
// thread or buffers an additional block. If a worker has not claimed a job,
// the callback can take it. Once claimed, it must complete before mixing.
// Host scheduling can still exceed a real-time deadline.
class LaneWorkers{
 struct Job{std::atomic<int> state{0};UniformAmp* amp=nullptr;const double* in=nullptr;float* out=nullptr;int n=0;};
 Job jobs[3];std::thread workers[2];std::atomic<bool> quit{false};std::atomic<unsigned> epoch{0};std::mutex sleepMutex;std::condition_variable wake;
 bool claim(int i){auto& j=jobs[i];int expected=1;if(!j.state.compare_exchange_strong(expected,2,std::memory_order_acq_rel))return false;
  j.amp->process(j.out,j.in,j.n);j.state.store(0,std::memory_order_release);return true;}
public:
 ~LaneWorkers(){stop();}
 void start(){stop();quit=false;epoch=0;for(int k=0;k<2;k++)workers[k]=std::thread([this,k]{unsigned seen=0;while(!quit.load(std::memory_order_acquire)){
  const auto current=epoch.load(std::memory_order_acquire);if(current!=seen){seen=current;claim(k+1);}
  std::unique_lock<std::mutex> lock(sleepMutex);wake.wait_for(lock,std::chrono::milliseconds(2),[&]{return quit.load(std::memory_order_acquire)||epoch.load(std::memory_order_acquire)!=seen;});
 }});}
 void stop(){quit=true;wake.notify_all();for(auto& t:workers)if(t.joinable())t.join();}
 void run(const std::array<UniformAmp*,3>& a,const std::array<const double*,3>& x,const std::array<float*,3>& y,int n,bool parallel){
  if(!parallel){for(int i=0;i<3;i++)if(a[i])a[i]->process(y[i],x[i],n);return;}
  for(int i=0;i<3;i++){auto& j=jobs[i];j.amp=a[i];j.in=x[i];j.out=y[i];j.n=n;j.state.store(a[i]?1:0,std::memory_order_release);}
  epoch.fetch_add(1,std::memory_order_release);wake.notify_all();claim(0);claim(1);claim(2);
  for(int i=0;i<3;i++)while(jobs[i].state.load(std::memory_order_acquire)!=0)std::this_thread::yield();
 }
};
}
