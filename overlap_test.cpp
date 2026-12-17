#include "Overlap.h"
#include <cassert>
#include <cstdio>
int main(){
 static Spectrum a,b;
 for(float sr:{44100.f,48000.f,96000.f,192000.f}){
  a.ready=b.ready=true;
  a.output.fill(-160);b.output.fill(-160);
  int i=int(std::round(670*Spectrum::N/sr));
  a.output[i]=-20;b.output[i]=-23;
  PairHistory h;
  auto step=[&](double t,int group=1){
   a.dataTime=b.dataTime=t;h.update(a,b,sr,t,6,5,group);
  };
  for(int t=0;t<750;t+=50){step(t);assert(!h.best.role);}
  step(750);
  assert(h.best.role==5&&h.best.lo==500&&h.best.hi==710&&h.best.delta==3);
  step(800,2);assert(!h.best.role);
  for(int t=850;t<=1600;t+=50)step(t,2);
  assert(h.best.role==5);
  h.update(a,b,sr,1800,6,5,2);assert(!h.best.role);
  for(int t=1900;t<=2800;t+=50){
   a.dataTime=t;b.dataTime=1900;
   h.update(a,b,sr,t,6,5,1);assert(!h.best.role);
  }
  for(float v:{-160.f,-35.f,-49.f}){
   b.output[i]=v;
   for(int t=3000;t<4200;t+=50){step(t);assert(!h.best.role);}
  }
  a.output[i]=b.output[i]=-50;
  for(int t=4200;t<5200;t+=50){step(t);assert(!h.best.role);}
  b.output[i]=a.output[i]=-20;
  for(int t=5200;t<6400;t+=50){step(t,0);assert(!h.best.role);}
  for(int t=6400;t<7600;t+=50){b.output[i]=t%300?-20:-160;step(t);assert(!h.best.role);}
 }
 puts("Overlap duration, silence, level, gap, stale peer and group tests passed at 4 rates");
}
