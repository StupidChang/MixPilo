#pragma once
#include "Strip.h"
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>
struct Meter {
 static constexpr unsigned N=8192;
 struct Frame {float l,r,outL,outR;};
 std::array<Frame,N*4> buf{};
 std::atomic<unsigned> write{0},read{0};
 std::atomic<bool> stale{false};
 bool discardStale(){
  if(!stale.exchange(false,std::memory_order_acq_rel))return false;
  read.store(write.load(std::memory_order_acquire),std::memory_order_release);
  return true;
 }
 Strip strip;
 bool first=true;
 double gain=1,coef=1;
 void prepare(double rate){strip.prepare(rate);coef=1-std::exp(-1/(.015*rate));first=true;stale.store(true,std::memory_order_release);}
 void process(float* l,float* r,int n,double db,Controls c={},const float* keyL=nullptr,const float* keyR=nullptr){
  strip.set(c,first);
  const double target=std::pow(10.,std::clamp(db,-12.,6.)/20.);
  if(first && n>0){gain=target;first=false;}
  unsigned pos=write.load(std::memory_order_relaxed);
  const unsigned start=pos;
  const auto limit=read.load(std::memory_order_acquire)+unsigned(buf.size());
  for(int i=0;i<n;++i){
   float a=l[i],b=r[i];
   gain+=coef*(target-gain);
   l[i]=float(a*gain);r[i]=float(b*gain);
   strip.tick(l[i],r[i],a,b,keyL?keyL[i]:a,keyR?keyR[i]:b);
   if(pos!=limit)buf[pos++%buf.size()]={a,b,l[i],r[i]};
  }
  write.store(pos,std::memory_order_release);
  if(pos-start<unsigned(n))stale.store(true,std::memory_order_release);
 }
 template<class F> unsigned drain(F f){
  unsigned start=read.load(std::memory_order_relaxed),end=write.load(std::memory_order_acquire);
  for(unsigned i=start;i!=end;++i)f(buf[i%buf.size()]);
  read.store(end,std::memory_order_release);return end-start;
 }
};

