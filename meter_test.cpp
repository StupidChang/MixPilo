#include "Meter.h"
#include <cassert>
#include <cstdio>
int main(){
 for(int rate:{44100,48000,96000,192000})for(int size:{1,64,257,1024}){
 Meter m;m.prepare(rate);
 float l[1024],r[1024];
 auto run=[&](double db){
 std::fill_n(l,size,.5f);std::fill_n(r,size,-.5f);m.process(l,r,size,db);
 assert(l[size-1]==-r[size-1]);};
 run(0);assert(l[0]==.5f);
 for(int i=0;i<rate;i+=size)run(-6);
 assert(std::abs(20*log10(l[size-1]*2)+6)<.001);
 assert(m.drain([](auto x){assert(x.l==.5f&&x.outR==-x.outL);})==m.buf.size());
 run(-6);assert(m.drain([](auto x){assert(x.outL<.251f);})==unsigned(size));
 }
 puts("16 stereo gain and queue tests passed");
}
