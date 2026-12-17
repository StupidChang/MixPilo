#pragma once
#include <cmath>
#include <algorithm>
struct Pilot {
 struct Band {
 double low=0,high=0;
 double run(double x,double a,double b){
 low+=a*(x-low); high+=b*(x-high); return high-low;
 }
 } music[2],voice[2];
 double a,b,smooth,attack,release,m=0,v=0,cut=0,suggest=0;
 void prepare(double rate){
 *this=Pilot{};
 auto coeff=[rate](double hz){return 1-std::exp(-6.283185307*hz/rate);};
 a=coeff(1500); b=coeff(4000);
 smooth=coeff(3);attack=coeff(10);release=coeff(0.85);
 }
 // mode 0 automatic, 1 approved, 2 listen only. source 0 instrumental, 1 guide, 2 vocal
 void tick(float& l,float& r,float vl,float vr,int mode,int source,bool approved,double amount){
 double x=music[0].run(l,a,b),y=music[1].run(r,a,b);
 double p=voice[0].run(vl,a,b),q=voice[1].run(vr,a,b);
 m+=smooth*(0.5*(x*x+y*y)-m);
 v+=smooth*(0.5*(p*p+q*q)-v);
 auto activity=[](double e){return std::clamp((e-1e-6)/0.000099,0.,1.);};
 suggest=(source==2?2.:source==1?1.:0.)*activity(m)*activity(v)*amount;
 double target=(mode==0||(mode==1&&approved))?suggest:0.;
 cut+=(target>cut?attack:release)*(target-cut);
 // compensate for the peak response of the difference of two low passes
 double gain=(1-std::pow(10.,-cut/20.))*2.2;
 l-=float(gain*x);r-=float(gain*y);
 }
};
