#pragma once
#include <algorithm>
#include <cmath>
struct BellSettings {double hz=1000,q=1,db=0;};
struct Controls {

 double hz=1200,eq=0,dynamic=0,compression=0,drive=0,width=100,punch=0,match=0,key=0,q=1;
 BellSettings extra[3]{};
};
struct Strip {
 struct Band {
  double x=0,y=0;
  double tick(double a,double g,double k){
   const double v=(x+g*(a-y))/(1+g*(g+k));
   const double low=y+g*v;
   x=2*v-x;y=2*low-y;
   return k*v;
  }
 } left,right,kl,kr;
 struct Bell {
  Band l,r;
  double g=0,k=1,gain=0;
  void tick(double& a,double& b,const BellSettings& t,double step){
   g+=step*(t.hz-g);k+=step*(t.q-k);gain+=step*(t.db-gain);
   if(std::abs(gain-t.db)<1e-10)gain=t.db;
   a+=gain*l.tick(a,g,k);b+=gain*r.tick(b,g,k);
  }
 } bells[3];
 double rate=48000,slow=0,fast=0,band=0,in=0,out=0,atk=0,rel=0,avg=0,slew=0;
 Controls target;
 double g=0,k=1,bell=0,depth=0,ratio=0,wet=0,side=1,attack=0,match=0,external=0;
 void prepare(double sr){
  *this=Strip{};rate=sr;
  auto step=[sr](double sec){return 1-std::exp(-1/(sr*sec));};
  atk=step(.003);rel=step(.1);avg=step(.4);slew=step(.015);
 }
 void set(Controls c,bool first){
  target=c;
  target.hz=std::tan(3.141592653589793*std::min(c.hz/rate,.42));
  target.q=1/c.q;
  target.eq=std::pow(10.,c.eq/20)-1;
  target.dynamic=1-std::pow(10.,-c.dynamic/20);
  target.compression/=100;target.drive/=100;target.width/=100;target.punch/=100;
  for(int i=0;i<3;++i){
   auto& t=target.extra[i];
   t.hz=std::tan(3.141592653589793*std::min(t.hz/rate,.42));
   t.q=1/t.q;t.db=std::pow(10.,t.db/20)-1;
   if(first){bells[i].g=t.hz;bells[i].k=t.q;bells[i].gain=t.db;}
  }
  if(first)smooth(1);
 }
 void smooth(double a){
  auto move=[a](double& x,double t){x+=a*(t-x);if(std::abs(x-t)<1e-10)x=t;};
  move(g,target.hz);move(k,target.q);move(bell,target.eq);move(depth,target.dynamic);
  move(ratio,target.compression);move(wet,target.drive);move(side,target.width);
  move(attack,target.punch);move(match,target.match);move(external,target.key);
 }
 void tick(float& l,float& r,float a,float b,float keyL,float keyR){
  smooth(slew);
  double u=left.tick(l,g,k),v=right.tick(r,g,k);
  double trigger=std::max(std::abs(kl.tick(keyL,g,k)),std::abs(kr.tick(keyR,g,k)));
  double level=std::max(std::abs(u),std::abs(v));
  level+=external*(trigger-level);
  band+=(level>band?atk:rel)*(level-band);
  double change=(1+bell)*(1-depth*std::clamp((band-.04)*6.,0.,1.))-1;
  double x=l+u*change,y=r+v*change;
  for(int i=0;i<3;++i)bells[i].tick(x,y,target.extra[i],slew);
  double peak=std::max(std::abs(x),std::abs(y));
  fast+=atk*(peak-fast);slow+=rel*(peak-slow);
  double gain=(1+attack*std::clamp((fast-slow)/(slow+.03),-.5,.5))/
      (1+ratio*std::max(0.,fast-.25)*2);
  auto colour=[&](double z){z*=gain;return wet?z+wet*(.5*std::tanh(3*z)-z):z;};
  x=colour(x);y=colour(y);
  double delta=(x-y)*.5*(side-1);x+=delta;y-=delta;
  in+=avg*(.5*(double(a)*a+double(b)*b)-in);
  out+=avg*(.5*(x*x+y*y)-out);
  double correction=match?1+match*(std::clamp(std::sqrt((in+1e-7)/(out+1e-7)),.5,2.)-1):1;
  l=float(x*correction);r=float(y*correction);
 }
};
