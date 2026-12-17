#include "Spectrum.h"
#include <cassert>
#include <cstdio>
#include <random>
#include <chrono>
#include <vector>
#include <cstring>
int main(){
    Meter m;
    Spectrum s;
    s.ready=true;
    s.output.fill(-100);
    assert(s.prominentHz(48000)==0);
    s.output[200]=-20;
    assert(s.prominentHz(48000)==1172);
    s.output[204]=-21;
    assert(s.prominentHz(48000)==0);
    s.reset();
    for(int rate:{44100,48000,96000,192000}){
        for(double db:{-12.,-6.,6.,0.}){
            m.prepare(rate);
            float a=1,b=-1;
            m.process(&a,&b,0,0);
            m.process(&a,&b,1,db);
            assert(std::abs(a-std::pow(10.,db/20))<1.e-6 && a==-b);
            float c=1,d=-1;
            m.process(&c,&d,1,0);
            assert(std::abs(c-a)<.002 && c==-d);
        }
    }
    m.prepare(48000);
    s.refresh(m,0);
    auto fillWindow=[&](){
        float a[512]{},b[512]{};
        for(int i=0;i<16;++i)m.process(a,b,512,0);
    };
    fillWindow();
    s.refresh(m,2000);
    assert(!s.ready && m.read.load()==m.write.load());
    fillWindow();
    s.refresh(m,2042);
    assert(s.ready);
    fillWindow();
    s.refresh(m,2050);
    assert(m.read.load()!=m.write.load());
    s.refresh(m,2084);
    assert(m.read.load()==m.write.load());
    for(int t=2126;t<=2588;t+=42)s.refresh(m,t);
    assert(!s.ready);
    puts("Startup, smoothing, stale queue and shared refresh checks passed");
    std::mt19937 rng(7);
    for(int rate:{44100,48000,96000,192000}){
        m.prepare(rate);
        for(int size:{1,64,257,1024}){
            float a[1024],b[1024],copy[1024];
            for(int i=0;i<size;++i)copy[i]=a[i]=b[i]=float(int(rng()))/2147483648.f;
            m.process(a,b,size,0);
            assert(!memcmp(copy,a,size*sizeof(float))&&!memcmp(copy,b,size*sizeof(float)));
        }
        for(int bin:{8,127,511,811})for(int polarity:{-1,0,1}){
            s.reset();
            for(unsigned i=0;i<Spectrum::N+73;++i){
                float a=float(.5*sin(6.283185307179586*bin*i/Spectrum::N));
                s.push({a,a*polarity,a*.5f,a*.5f*polarity});
            }
            s.analyze();
            assert(s.ready);
            assert(std::max_element(s.input.begin(),s.input.end())-s.input.begin()==bin);
            assert(std::abs(s.input[bin]+(polarity?6.0206:9.0309))<.001);
            assert(std::abs(s.output[bin]-s.input[bin]+6.0206)<.001);
        }
    }
    s.reset();s.analyze();assert(!s.ready);
    for(unsigned i=0;i<Spectrum::N;++i)s.push({});
    s.analyze();for(auto v:s.input)assert(v==-160);
    assert(m.discardStale());
    float l[512]={},r[512]={};
    for(int i=0;i<65;++i)m.process(l,r,512,0);
    assert(m.discardStale() && !m.drain([](auto){}));
    assert(!m.discardStale());
    m.process(l,r,512,0);
    assert(m.drain([](auto){})==512);
    std::vector<Spectrum> buses(16);
    for(auto& bus:buses)for(unsigned i=0;i<Spectrum::N;++i){
        const float a=float(int(rng()))/2147483648.f;
        bus.push({a,-a,a/2,-a/2});
    }
    auto start=std::chrono::steady_clock::now();
    float check=0;
    for(int j=0;j<50;++j)for(auto& bus:buses){
        bus.analyze();check+=bus.output[j+1]+bus.input[j+1];
    }
    auto seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    printf("16 BUS FFT pairs, average %.2f ms per refresh, checksum %.2f\n",seconds*20,check);
    puts("16 unity null checks, 12 stereo FFT cases repeated at 4 meter rates, reset and silence passed");
}



