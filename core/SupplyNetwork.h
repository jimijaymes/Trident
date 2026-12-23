#pragma once
#include <array>
#include <cstddef>
namespace uhg {
// Backward Euler nodal solve for a series HT ladder. Loads in amperes,
// resistances in ohms, capacitances in farads. No nominal voltage scaling.
template<std::size_t N> struct SupplyNetwork {
 static_assert(N>0,"Supply ladder must have nodes");
 std::array<double,N> voltage{};
 bool initialized=false;
 double sourceCurrent=0.;
 void reset(){*this=SupplyNetwork{};}
 void advance(double source,double dt,const std::array<double,N>& r,
 const std::array<double,N>& c,const std::array<double,N>& load){
  std::array<double,N> d{},b{},g{};
  for(std::size_t i=0;i<N;++i)g[i]=1./r[i];
  for(std::size_t i=0;i<N;++i){
   const double gc=initialized?c[i]/dt:0.;
   d[i]=gc+g[i]+(i+1<N?g[i+1]:0.);
   b[i]=gc*voltage[i]-load[i]+(i==0?g[0]*source:0.);
   if(i){d[i]-=g[i]*g[i]/d[i-1];b[i]+=g[i]*b[i-1]/d[i-1];}
  }
  for(std::size_t j=N;j-->0;)voltage[j]=(b[j]+(j+1<N?g[j+1]*voltage[j+1]:0.))/d[j];
  sourceCurrent=(source-voltage[0])*g[0];initialized=true;
 }
};
// Three-node fork: upstream -> C, C -> D and C -> E.
struct ForkSupply {
 double c=0.,d=0.,e=0.,sourceCurrent=0.; bool initialized=false;
 void advance(double source,double dt,double rc,double rd,double re,double cc,double cd,double ce,double ic,double id,double ie){
  const double gc=1./rc,gd=1./rd,ge=1./re;
  const double ac=initialized?cc/dt:0.,ad=initialized?cd/dt:0.,ae=initialized?ce/dt:0.;
  const double bd=ad*d-id,be=ae*e-ie;
  c=(ac*c+gc*source-ic+gd*bd/(ad+gd)+ge*be/(ae+ge))/(ac+gc+gd+ge-gd*gd/(ad+gd)-ge*ge/(ae+ge));
  d=(bd+gd*c)/(ad+gd);e=(be+ge*c)/(ae+ge);
  sourceCurrent=(source-c)*gc;initialized=true;
 }
};
}

