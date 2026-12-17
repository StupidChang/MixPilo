#include "Pilot.h"
#include <cassert>
#include <cstdio>
int main(){
for(int rate:{44100,48000,96000}){
for(int mode:{0,1,2})for(int source:{0,1,2})for(bool ok:{false,true})for(bool vocal:{false,true}){
 Pilot f; f.prepare(rate);
 double in=0,out=0;
 for(int i=0;i<rate;i++){
 float s=float(.1*sin(6.283185307*2400*i/rate)),l=s,r=-s;
 f.tick(l,r,vocal?s:0,0,mode,source,ok,1);
 assert(l==-r);
 if(i>rate/2){in+=s*s;out+=l*l;}
 }
 double db=10*log10(in/out);
 double expected=vocal&&(mode==0||(mode==1&&ok))?source:0;
 assert(fabs(db-expected)<.12);
 for(int i=0;i<rate*2;i++){float l=0,r=0;f.tick(l,r,0,0,mode,source,ok,1);}
 assert(f.cut<.001);
}}
puts("108 cases passed");
}
