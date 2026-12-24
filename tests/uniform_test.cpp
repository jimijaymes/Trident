#include "../UniformRack.h"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace uhg;using namespace uhg::trident;using namespace uhg::processing;
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(){
 try{
  constexpr int n=128;float left[n],right[n],a[3][n],b[3][n];
  for(int factor:{1,2,3,4,8})for(auto filter:{RateFilter::ShortFIR,RateFilter::Allpass}){
   RateCascade up,down;up.prepare(filter);down.prepare(filter);double sum=0,peak=0;int at=0;
   for(int i=0;i<512;i++){double x[8]{i==0?1.:0.};up.up(x,factor);double y=down.down(x,factor);sum+=y;if(std::abs(y)>peak){peak=std::abs(y);at=i;}}
   check(std::abs(sum-1)<1e-5,"converter DC");
   if(filter==RateFilter::ShortFIR||factor==3)check(at==rateLatency(factor,filter),"integer FIR delay");
   for(int rate:{44100,48000,96000}){
    auto serial=std::make_unique<std::array<UniformAmp,3>>(),parallel=std::make_unique<std::array<UniformAmp,3>>();
    SharedInput s; s.prepare(n,factor,filter);LaneWorkers workers;workers.start();
    for(int i=0;i<3;i++){Settings z;z.gain=i==1?.45:.8;z.pedal.enabled=(i==1);(*serial)[i].prepare(rate,i,z,factor,filter);(*parallel)[i].prepare(rate,i,z,factor,filter);}
    double peakAmp=0;
    for(int j=0;j<8;j++){
     for(int i=0;i<n;i++){left[i]=.06f*std::sin((i+j*n)*.17);right[i]=.04f*std::cos((i+j*n)*.133);}
     s.process(left,right,n,true);
     std::array<UniformAmp*,3> ac{},bc{};std::array<const double*,3>x{};std::array<float*,3> ay{},by{};
     for(int i=0;i<3;i++){ac[i]=&(*serial)[i];bc[i]=&(*parallel)[i];x[i]=s.get(static_cast<Input>(i),true);ay[i]=a[i];by[i]=b[i];}
     // All eight active-lane masks, including empty and all solo combinations.
     for(int lane=0;lane<3;lane++)if(!(j&(1<<lane)))ac[lane]=bc[lane]=nullptr;
     workers.run(ac,x,ay,n,false);workers.run(bc,x,by,n,true);
     for(int i=0;i<3;i++)if(ac[i])for(int k=0;k<n;k++){check(std::isfinite(a[i][k])&&a[i][k]==b[i][k],"thread parity");peakAmp=std::max(peakAmp,std::abs(double(a[i][k])));}
    }
    workers.stop();check(peakAmp>1e-8&&peakAmp<10,"amp bounds");
    std::cout<<rate<<','<<factor<<','<<int(filter)<<','<<at<<','<<peakAmp<<",exact parity\n";
   }
  }
  // Exercise the selectable plugin's five preprepared banks and both filter
  // preferences; 1x bypasses either preference.
  auto banks=std::make_unique<std::array<UniformBank,5>>();std::array<Settings,3> settings{};
  for(int i=0;i<5;i++)(*banks)[i].prepare(48000,n,settings,uniformBankFactor(i),uniformBankFilter(i));
  for(int cycle=0;cycle<2;cycle++)for(int f:{1,2,4})for(bool iir:{false,true}){
   auto& bank=(*banks)[uniformBankIndex(f,iir)];check(bank.factor==f,"bank factor");
   check(bank.filter==((iir&&(f==2||f==4))?RateFilter::Allpass:RateFilter::ShortFIR),"bank filter");
   bank.input.process(left,right,n,true);for(int lane=0;lane<3;lane++){
    bank.amps[lane].process(a[lane],bank.input.get(Input::Mono,true),n);
    for(float y:a[lane])check(std::isfinite(y)&&std::abs(y)<10,"bank switch bounds");}
  }
  std::cout<<"Selectable bank switching passed\n";
  // Both voicings, both physical feedback values, every production rate and filter.
  for(int rate:{44100,48000,96000})for(int factor:{1,2,4})for(auto filter:{RateFilter::ShortFIR,RateFilter::Allpass})for(bool classic:{false,true}){
   if(factor==1&&filter==RateFilter::Allpass)continue;
   Settings z;z.emeraldBoutique=classic;UniformAmp amp;SharedInput src;src.prepare(n,factor,filter);amp.prepare(rate,2,z,factor,filter);
   for(bool loose:{false,true,false}){
    z.emeraldLoose=loose;amp.set(2,z);check(amp.power.controls.diamondFeedbackR==(loose?330000.:80000.),"Emerald feedback resistance");
    check(amp.power.controls.diamondPresenceC==330e-9&&amp.power.controls.diamondResonanceC==4.7e-9,"Emerald caps unchanged");
    for(int j=0;j<8;++j){for(int i=0;i<n;++i)left[i]=.08f*std::sin((i+j*n)*.11);src.process(left,left,n,false);
     amp.process(a[0],src.get(Input::Mono,false),n);for(float y:a[0])check(std::isfinite(y)&&std::abs(y)<10,"Emerald damping switch bounds");}
   }
  }
  std::cout<<"Emerald damping: 30 configurations and live switch smoke passed\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
