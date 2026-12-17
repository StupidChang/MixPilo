#include "Strip.h"
#include <cassert>
#include <cstdio>
double measure(Controls c,double sr,float key=0,float polarity=1){
 Strip s;s.prepare(sr);s.set(c,true);
 double sum=0,ref=0;
 for(int i=0;i<int(sr);++i){
  float a=float(.6*std::sin(6.28318530718*1200*i/sr)),l=a,r=a*polarity;
  s.tick(l,r,a,r,key*a,key*a);
  assert(std::isfinite(l)&&std::isfinite(r));
  if(i>sr*.8){sum+=l*l;ref+=a*a;}
 }
 return std::sqrt(sum/ref);
}
int main(){
 for(double sr:{44100.,48000.,96000.,192000.}){
  Controls c;
  assert(measure(c,sr)==1);
  c.extra[0]={1200,4,-3};c.extra[1]={1200,2,-3};
  assert(std::abs(measure(c,sr)-.501187)<.0001);
  c={};c.eq=-6;assert(std::abs(measure(c,sr)-.501187)<.0001);
  c.match=1;assert(std::abs(measure(c,sr)-1)<.001);
  c={};c.dynamic=6;c.key=1;assert(measure(c,sr,1)<.7);assert(measure(c,sr)==1);
  c={};c.compression=80;assert(measure(c,sr)<.95);
  c={};c.width=0;assert(measure(c,sr,0,-1)==0);
  c={};c.drive=100;assert(measure(c,sr)<1);
  c={};c.punch=100;assert(std::abs(measure(c,sr)-1)>.000001);
 }
 puts("Strip DSP checks passed at 4 sample rates");
}


