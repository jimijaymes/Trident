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
  SuperDrive off;off.prepare(rate);off.set({});for(int i=0;i<1000;++i){double x=.2*std::sin(i*.052);check(off.tick(x)==x,"pedal bypass");}
  PedalSettings s;s.enabled=true;s.drive=.25;auto a=pedalMeasure(s,.06,1000,rate);
  s.levelDb=12;auto b=pedalMeasure(s,.06,1000,rate);check(std::abs(20*std::log10(b.rms/a.rms)-12)<1e-9,"true level +12dB");
  s.levelDb=18;auto c=pedalMeasure(s,.06,1000,rate);check(std::abs(20*std::log10(c.rms/a.rms)-18)<1e-9,"true level +18dB");
  s.levelDb=0;s.open=true;auto o=pedalMeasure(s,.06,1000,rate);
  std::cout<<rate<<" pedal level +12="<<20*std::log10(b.rms/a.rms)<<" +18="<<20*std::log10(c.rms/a.rms)<<" stock THD="<<100*a.thd<<"% open THD="<<100*o.thd<<"% stock "<<a.ns<<" ns/sample open "<<o.ns<<" ns/sample\n";
  check(o.thd<a.thd,"open cleaner mid drive");
  for(double drive:{0.,.5,1.})for(bool open:{false,true}){
   s.drive=drive;s.open=open;s.levelDb=18;auto d=pedalMeasure(s,.3,330,rate);check(d.rms<12,"pedal bounded");
  }
  // The Open mod runs at 16V; stock stays at 9V. The rail scale must
  // not change the clipping threshold, low-level gain or Level boost.
  SuperDrive high,old;PedalSettings hot{true,true,.15,.5,0.};
  high.prepare(rate);old.prepare(rate);high.set(hot);old.set(hot);
  check(high.positiveRail==7.6&&high.negativeRail==7.4,"16V open rails");
  old.positiveRail=4.1;old.negativeRail=3.9;
  for(int i=0;i<rate/10;++i){double x=.06*std::sin(2*studioPi*1000*i/rate);check(high.tick(x)==old.tick(x),"unchanged below rail knee");}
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
  s.pedal.enabled=false;a->set(lane,s);for(int i=0;i<480;++i)a->tick(0.);
  check(a->pedal.mix==0.,"pedal bypass fade"); 
 }
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
