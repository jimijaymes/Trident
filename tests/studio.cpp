#include "../TridentDSP.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <chrono>
using namespace uhg::trident;
void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
struct Result {double rms,thd,ns;};
Result pedalMeasure(PedalSettings s,double amplitude,double freq,int rate){
 SuperDrive p;p.prepare(rate);p.set(s);
 constexpr int harmonics=12;double sq=0;std::array<double,harmonics> re{},im{};
 for(int i=0;i<rate/10;++i)p.tick(amplitude*std::sin(2*studioPi*freq*i/rate));
 for(int i=0;i<rate;++i){double phase=2*studioPi*freq*i/rate,y=p.tick(amplitude*std::sin(phase));check(std::isfinite(y),"pedal finite");sq+=y*y;
  for(int h=0;h<harmonics;++h){re[h]+=y*std::cos((h+1)*phase);im[h]+=y*std::sin((h+1)*phase);}}
 double fundamental=re[0]*re[0]+im[0]*im[0],over=0;
 for(int h=1;h<harmonics;++h)over+=re[h]*re[h]+im[h]*im[h];
 volatile double acc=0.;auto start=std::chrono::steady_clock::now();
 for(int i=0;i<rate;++i)acc+=p.tick(amplitude*std::sin(2*studioPi*freq*i/rate));
 double ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/rate;
 return {std::sqrt(sq/rate),std::sqrt(over/fundamental),ns};
}
int main(){try{
 for(int rate:{48000,96000}){
  BlackDrive circuit;circuit.set(rate,0.);
  auto verify=[&](BlackDrive::Branch diode,double logB){
   for(int i=0;i<=1800;++i){
    const double vin=i*.01;
    const double v=diode.solve(vin,circuit.source,logB);
    const double current=(vin-v)/circuit.source;
    const double junction=v-current*diode.ohms;
    const double predicted=diode.saturationA*std::expm1(junction/diode.nVt);
    check(v>=0.&&v<=vin&&std::abs(current-predicted)<1e-10,"Black diode current balance");
   }
  };
  verify(circuit.silicon,circuit.logSi);verify(circuit.twoSi,circuit.logPair);
  verify(circuit.red,circuit.logRed);verify(circuit.blue,circuit.logBlue);
  double last=0.;
  for(auto mode:{BlackMode::Stock,BlackMode::Open12,BlackMode::FatLED12}){
   BlackDrive p;p.mode=mode;p.set(rate,0.);
   double peak=0.,mean=0.,sq=0.;
   for(int i=0;i<rate*3;++i){
    const double y=p.tick(.2746*std::sin(2*studioPi*1000*i/rate),1.,rate);
    peak=std::max(peak,p.feedback.out);
    if(i>=2*rate){mean+=y;sq+=y*y;}
   }
   check(peak==(mode==BlackMode::Stock?4.:5.5),"Black supply");
   check(std::abs(mean/rate)<1e-5&&sq>last,"Black AC output and headroom");
   last=sq;
  }
  SuperDrive off;off.prepare(rate);off.set({});for(int i=0;i<1000;++i){double x=.2*std::sin(i*.052);check(off.tick(x)==x,"pedal bypass");}
  PedalSettings s;s.enabled=true;s.drive=.15;s.level=.5;
  auto a=pedalMeasure(s,.01,1000,rate);s.level=1.;auto b=pedalMeasure(s,.01,1000,rate);
  check(std::abs(20*std::log10(b.rms/a.rms)-20*std::log10(2.))<1e-9,"passive level ratio");
  s.level=0.;auto mute=pedalMeasure(s,.01,1000,rate);check(mute.rms==0.,"level zero");
  s.level=1.;s.drive=0.;auto stock=pedalMeasure(s,.03,1000,rate);s.open=true;auto o=pedalMeasure(s,.03,1000,rate);
  std::cout<<rate<<" full vs half level "<<20*std::log10(b.rms/a.rms)<<" dB, stock THD "<<100*stock.thd<<"% open THD "<<100*o.thd<<"%\n";
  check(o.thd<stock.thd,"open cleaner zero drive");
  check(stock.rms>.03/std::sqrt(2.)&&o.rms>stock.rms,"actual zero-drive boost");
  check(std::abs(jj::overdrive::feedbackGain(jj::overdrive::feedbackResistance(true,0.))-8.02127659574468)<1e-10,"SD fixed resistor");
  check(std::abs(jj::overdrive::feedbackGain(jj::overdrive::feedbackResistance(true,1.))-220.7872340425532)<1e-10,"SD maximum feedback");
  std::cout<<rate<<" zero-drive insertion gain stock "<<20*std::log10(stock.rms/(.03/std::sqrt(2.)))<<" dB open "<<20*std::log10(o.rms/(.03/std::sqrt(2.)))<<" dB\n";
  for(bool open:{false,true}){
   s.drive=.15;s.open=open;s.level=1.;
   SuperDrive factory,mod;factory.prepare(rate);mod.prepare(rate);
   factory.outputSeriesR=4700.;factory.outputCapF=1e-6;factory.set(s);mod.set(s);
   for(int i=0;i<rate/5;++i){double x=.1*std::sin(2*studioPi*1000*i/rate);factory.tick(x);mod.tick(x);}
   double sq=0.,stockSq=0.,inSq=0.;for(int i=0;i<rate/5;++i){
    double x=.1*std::sin(2*studioPi*1000*i/rate),y=mod.tick(x),z=factory.tick(x);
    check(std::isfinite(y)&&std::abs(y)<2.,"physical pedal output bounded");
    sq+=y*y;stockSq+=z*z;inSq+=x*x;
   }
   double improvement=10*std::log10(sq/stockSq);
   std::cout<<rate<<" mode "<<open<<" R10/C7 recovery "<<improvement<<" dB; full pot insertion gain "<<10*std::log10(sq/inSq)<<" dB\n";
   check(improvement>2.9&&improvement<3.1&&sq>inSq,"component-derived boost");
  }
  // The Open mod runs at 16V; stock stays at 9V. The rail scale must
  // not change the clipping threshold, low-level gain or Level boost.
  SuperDrive high,old;PedalSettings hot{true,true,0.,.5,1.};
  high.prepare(rate);old.prepare(rate);high.set(hot);old.set(hot);
  check(high.positiveRail==7.6&&high.negativeRail==7.4,"16V open rails");
  old.positiveRail=4.1;old.negativeRail=3.9;
  for(int i=0;i<rate/10;++i){double x=.01*std::sin(2*studioPi*1000*i/rate);check(high.tick(x)==old.tick(x),"unchanged below rail knee");}
  double highSq=0,oldSq=0;int highKnee=0,oldKnee=0;
  for(int i=0;i<rate/10;++i){
   double x=.8*std::sin(2*studioPi*1000*i/rate),a=high.tick(x),b=old.tick(x);
   highSq+=a*a;oldSq+=b*b;
   highKnee+=std::abs(high.bandwidth)>.85*(high.bandwidth>=0?high.positiveRail:high.negativeRail);
   oldKnee+=std::abs(old.bandwidth)>.85*(old.bandwidth>=0?old.positiveRail:old.negativeRail);
  }
  check(highKnee<oldKnee&&highSq>oldSq,"open higher headroom");
  std::cout<<rate<<" hot input: 9V knee "<<100.*oldKnee/(rate/10)<<"%, 16V knee "<<100.*highKnee/(rate/10)<<"%, RMS change "<<10*std::log10(highSq/oldSq)<<" dB\n";
  hot.open=false;high.set(hot);check(high.positiveRail==4.1&&high.negativeRail==3.9,"stock 9V rails");
  PedalSettings black{true,false,.45,0.,1.,true};
  auto bright=pedalMeasure(black,.05,4000,rate);
  black.tone=1.;auto dark=pedalMeasure(black,.05,4000,rate);
  check(dark.rms<bright.rms*.5,"Black filter direction");
  black.open=true;check(pedalMeasure(black,.05,4000,rate).rms==dark.rms,"Black independent of Yellow Open");
  black.level=.5;check(std::abs(pedalMeasure(black,.05,4000,rate).rms/dark.rms-.5)<1e-9,"Black pot");
  std::cout<<rate<<" Black filter change 4k "<<20*std::log10(dark.rms/bright.rms)<<" dB\n";
  SuperDrive live;live.prepare(rate);black.level=1.;black.tone=.5;
  for(auto mode:{BlackMode::Stock,BlackMode::Open12,BlackMode::FatLED12,BlackMode::Stock}){
   black.blackMode=mode;live.set(black);
   for(int j=0;j<rate/40;++j){
    double v=live.tick(.8*std::sin(j*.133));
    check(std::isfinite(v)&&std::abs(v)<2.,"mode switch bounds");
   }
   check(live.modeFade==0.&&live.blackDrive.mode==mode,"mode transition");
   check(live.blackDrive.feedback.lastFat==(mode==BlackMode::FatLED12?1.:0.),"Fat leg");
   auto clean=black;clean.drive=clean.tone=0.;
   const double ratio=pedalMeasure(clean,.05,1000,rate).rms*std::sqrt(2.)/.05;
   check(std::abs(20.*std::log10(ratio))<.15,"Black open filter near unity at zero Drive");
   const auto m=pedalMeasure(black,.05,1000,rate);
   std::cout<<rate<<" Black "<<int(mode)<<" gain "<<20*std::log10(m.rms*std::sqrt(2.)/.05)<<" dB THD "<<100*m.thd<<"% "<<m.ns<<" ns/sample\n";
  }
  // The 100k stock pot drives the silicon pair harder at .13. Both
  // 10k variants overtake it by .20 with substantially lower distortion.
  for(double drive:{.13,.20}){
  black.drive=drive;black.open=false;
  black.blackMode=BlackMode::Stock;
  const auto reference=pedalMeasure(black,.05,1000,rate);
  for(auto mode:{BlackMode::Open12,BlackMode::FatLED12}){
   black.blackMode=mode;
   const auto boost=pedalMeasure(black,.05,1000,rate);
   check(boost.rms>.05*std::sqrt(2.)&&boost.thd<reference.thd*.5,"cleaner boost at low drive");
   if(drive==.20)check(boost.rms>reference.rms,"mod boost exceeds Stock at .20");
   std::cout<<rate<<" drive "<<drive<<" mode "<<int(mode)<<" gain "<<20*std::log10(boost.rms*std::sqrt(2.)/.05)<<" dB THD "<<100*boost.thd<<"%\n";
  }
  }
  ConsoleBus bus;bus.prepare(rate);bus.set({});for(int i=0;i<1000;++i){double x=.2*std::sin(i*.052);check(bus.tick(x,0)==x&&bus.tick(x,1)==x,"console bypass");}
  ConsoleSettings eq;eq.eq=true;eq.iron=true;eq.lowDb=6;eq.midDb=-4;eq.highDb=3;eq.driveDb=6;eq.hp=1;bus.set(eq);
  volatile double acc=0;auto start=std::chrono::steady_clock::now();
  for(int i=0;i<rate;++i){double x=.2*std::sin(i*.052),a=bus.tick(x,0),b=bus.tick(0.,1);check(std::isfinite(a)&&std::abs(a)<10&&b==0,"bus finite/stereo isolation");acc+=a+b;}
  std::cout<<rate<<" stereo bus "<<std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/rate<<" ns/stereo frame\n";
  eq={};bus.set(eq);check(bus.tick(.23,0)==.23,"console disabled");
  ConsoleBus flat;flat.prepare(rate);eq.eq=true;flat.set(eq);check(flat.tick(.23,1)==.23,"flat EQ");
 }
 // Three independent front ends, both sample-rate versions, and both Emerald modes.
 for(int factor:{1,2})for(int lane=0;lane<3;++lane){
  Settings s;s.pedal.enabled=true;s.pedal.open=lane==2;
  auto a=std::make_unique<AmpLane>();a->prepare(48000,lane,s,factor);
  for(int i=0;i<2400;++i){double y=a->tick(.07*std::sin(i*.052));check(std::isfinite(y)&&std::abs(y)<10,"pedal amp integration");}
  s.pedal.black=true;s.pedal.blackMode=static_cast<BlackMode>(lane);a->set(lane,s);
  double peak=0;for(int i=0;i<2400;++i){double y=a->tick(.07*std::sin(i*.052));check(std::isfinite(y)&&std::abs(y)<10,"Black amp integration");if(i>960)peak=std::max(peak,std::abs(y));}
  check(peak>1e-7&&a->pedal.blackMix==1.,"Black selection");
  s.pedal.black=false;a->set(lane,s);for(int i=0;i<960;++i)a->tick(.01);
  check(a->pedal.blackMix==0.,"Yellow reselection");
  s.pedal.enabled=false;a->set(lane,s);for(int i=0;i<480;++i)a->tick(0.);
  check(a->pedal.mix==0.,"pedal bypass fade"); 
 }
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
