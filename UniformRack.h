#pragma once
#include "TridentDSP.h"
#include "ChannelWorker.h"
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
// Render active lanes only. No extra hand-off for solo or an empty rack.
class LaneWorkers {
 processing::ChannelWorker helpers[2];
public:
 void start(){for(auto& h:helpers)h.start();}
 void stop(){for(auto& h:helpers)h.stop();}
 template<class F> void dispatch(const std::array<UniformAmp*,3>& amps,bool parallel,F& fn){
  int active[3],count=0;
  for(int i=0;i<3;++i)if(amps[i])active[count++]=i;
  if(!parallel||count<2){for(int i=0;i<count;++i)fn(active[i]);return;}
  // The callback owns the last audible amp, normally Emerald.
  for(int i=0;i<count-1;++i)helpers[i].offer(fn,active[i]);
  fn(active[count-1]);
  for(int i=0;i<count-1;++i)helpers[i].finish();
 }
 void run(const std::array<UniformAmp*,3>& a,const std::array<const double*,3>& x,const std::array<float*,3>& y,int n,bool parallel){
  auto process=[&](int i){a[i]->process(y[i],x[i],n);};
  dispatch(a,parallel,process);
 }
};
}
