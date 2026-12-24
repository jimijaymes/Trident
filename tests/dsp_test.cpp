#include "../TridentDSP.h"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace uhg;
using namespace uhg::trident;
void require(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
struct Reference {
 processing::Split<LightEngine> amp;
 void prepare(double rate,int lane,Settings s,int factor,bool iron){
  amp.pre.controls=amp.power.controls=ampControls(lane,s,iron);
  amp.prepare(rate,factor,1,false);
  for(int i=0;i<int(rate*.025);++i)tick(0);
 }
 double tick(double x){AmpLane::AAScope aa;double v[16]{};amp.first(x,v);return amp.second(v);}
};
int main(){
 try{
  require(route(Input::Mono,1,-1,true)==0&&route(Input::Right,1,-1,true)==-1&&route(Input::Right,1,0,false)==1,"routing");
  auto p=pan(-1,0,true),q=pan(0,0,false);require(p[0]==1&&p[1]==0&&q[0]==1&&q[1]==0,"pan");
  MixRamp mix;mix.prepare(48000);mix.set({1,1});mix.set({0,0});for(int i=0;i<960;++i){float l=0,r=0;mix.mix(1,l,r);}require(!mix.audible(),"mute ramp");
  Settings s;s.delayMs=1.;Post post;post.prepare(48000);post.set(s);
  for(int i=0;i<48;++i)require(post.tick(i==0?1.f:0.f)==0.f,"delay early");
  require(std::abs(post.tick(0.f))>.001f,"delay arrival");
  require(boutiqueMidResistance(0)==100&&boutiqueMidResistance(.5)==10000&&boutiqueMidResistance(1)==20000,"mid law");
  require(!ampControls(1,s).velociraptor.boost,"boost defaults off");s.boost=true;require(ampControls(1,s).velociraptor.boost,"boost wired");s.boost=false;
  // Check the cached nodal solution after control changes, and exact stock midpoint.
  AC50EQ cached,uncached,stock;double maxEq=0,stockError=0;
  for(int i=0;i<12000;++i){
   const double x=std::sin(i*.117),r=i<4000?10000.:i<8000?100.:20000.;
   realtimeOptTrial=4;double a=cached.process(x,1./48000,.5,.5,1,3,5,22e-9,100000.,0.,0,.35,r);
   realtimeOptTrial=0;double b=uncached.process(x,1./48000,.5,.5,1,3,5,22e-9,100000.,0.,0,.35,r);
   maxEq=std::max(maxEq,std::abs(a-b));
   double c=stock.process(x,1./48000,.5,.5,1,3,5,22e-9,100000.,0.,0,.35);
   if(i<4000)stockError=std::max(stockError,std::abs(c-b));
  }
  require(maxEq<1e-10&&stockError==0,"EQ nodal cache/stock midpoint");
  std::cout<<"EQ cache maximum error "<<maxEq<<"; stock midpoint "<<stockError<<'\n';
  for(int rate:{48000,96000})for(int fac:{1,2})for(int lane=0;lane<3;++lane)for(bool iron:{false,true}){
   s.presence=.5;auto a=std::make_unique<AmpLane>();auto b=std::make_unique<Reference>();
   a->prepare(rate,lane,s,fac,iron);b->prepare(rate,lane,s,fac,iron);
   double peak=0,err=0,norm=0;int n=rate/20;
   for(int i=0;i<n;++i){double x=.09*(.8*std::sin(i*2*processing::pi*110/rate)+.2*std::sin(i*2*processing::pi*191/rate));double u=a->tick(x),v=b->tick(x);require(std::isfinite(u)&&std::isfinite(v),"finite");peak=std::max(peak,std::abs(u));err+=(u-v)*(u-v);norm+=v*v;}
   const double rel=std::sqrt(err/std::max(norm,1e-30));std::cout<<rate<<','<<fac<<','<<lane<<','<<iron<<",peak="<<peak<<",split_relative_error="<<rel<<'\n';
   require(peak>1e-8&&peak<10,"non-silent/bounds");require(rel<1e-10,"split parity");
   if(lane==2)require(a->power.selectedPower()==PowerModel::BritishDiamond50&&a->power.diamondModern(),"Emerald modern power");
   if(lane==0)require(a->power.selectedPower()==PowerModel::AmericanDiamondModern,"modern power");
  }
  // Both Emerald voices and the simplified physical feedback controls.
  for(int rate:{48000,96000})for(int factor:{1,2})for(bool voice:{false,true}){
   Settings z;z.emeraldBoutique=voice;z.presence=.5;z.resonance=.5;
   auto a=std::make_unique<AmpLane>();auto b=std::make_unique<Reference>();
   a->prepare(rate,2,z,factor);b->prepare(rate,2,z,factor,true);
   require(a->power.controls.diamondFeedbackR==80000.&&a->power.controls.diamondPresenceC==330e-9&&a->power.controls.diamondResonanceC==4.7e-9,"tight modern feedback");
   double peak=0,error=0;for(int i=0;i<rate/20;++i){double x=.025*std::sin(i*2*processing::pi*330/rate),y=a->tick(x),v=b->tick(x);require(std::isfinite(y),"Emerald finite");peak=std::max(peak,std::abs(y));error=std::max(error,std::abs(y-v));}
   require(peak>1e-7&&peak<10&&error<1e-10,"Emerald split parity");
   z.emeraldBoutique=!voice;z.emeraldLoose=true;z.resonance=1.;z.presence=0.;a->set(2,z);
   require(a->power.controls.diamondFeedbackR==330000.,"loose feedback");
   for(int i=0;i<rate/40;++i){double y=a->tick(.025*std::sin(i*2*processing::pi*330/rate));require(std::isfinite(y)&&std::abs(y)<10,"Emerald switch");}
   std::cout<<"Emerald voice "<<voice<<" rate "<<rate<<" factor "<<factor<<" peak "<<peak<<" max error "<<error<<'\n';
  }
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
