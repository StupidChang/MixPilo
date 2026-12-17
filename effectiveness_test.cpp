#include <vector>
#include "GroupVotes.h"
#include <cstdio>
#include <cassert>

// Paired cases intentionally use identical audio with opposite musical intent.
int run(float hz, float second, int onFrames, bool moving=false){
    Spectrum a,b;
    GroupVotes vote;
    double pa=0,pb=0;
    for(int frame=0;frame<140;++frame){
        const float f=moving?hz*std::pow(2.,(frame/14%5)*.25):hz;
        for(int i=0;i<2048;++i){
            float u=.25f*std::sin(pa),v=frame<onFrames?.17f*std::sin(pb):0;
            pa+=6.28318530718*f/48000;
            pb+=6.28318530718*(moving?f:second)/48000;
            a.push({u,u,u,u});b.push({v,v,v,v});
        }
        a.analyze();b.analyze();
        a.dataTime=b.dataTime=frame*2048./48;
        vote.observe(a,48000,{&a,&b});
    }
    return vote.suggestion();
}
int main(){
    int same=run(750,750,140);
    int brief=run(750,750,12),bass=run(90,90,140);
    int moving=run(375,375,140,true),apart=run(750,1500,140);
    printf("48k: persistent 750=%d, brief=%d, bass 90=%d, moving=%d, separated=%d Hz\n",
        same,brief,bass,moving,apart);
    assert(same==750 && !brief && !bass && !moving && !apart);
    // The same -1.5 dB cut improves one intended balance and worsens the other.
    Strip strip;strip.prepare(48000);Controls c;c.extra[2]={double(same),4,-1.5};
    strip.set(c,true);
    double before=0,after=0;
    for(int i=0;i<48000;++i){
        float u=.25f*std::sin(6.28318530718*750*i/48000),l=u,r=u;
        strip.tick(l,r,u,u,u,u);
        if(i>=24000){before+=u*u;after+=l*l;}
    }
    double d=10*std::log10(after/before);
    printf("Lead minus backing change: lead on louder bus %+.3f dB, lead on quieter bus %+.3f dB\n",d,-d);
    assert(std::abs(d+1.5)<.001);
}
