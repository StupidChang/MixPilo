#pragma once
#include "Spectrum.h"

// UI-only comparison of observations, never a trigger for audio processing.
struct SharedPeak {
    int lo=0,hi=0,role=0;
    float score=-160,delta=0;
    double seconds=0;
};
struct PairHistory {
    static constexpr int edges[]={60,90,125,180,250,355,500,710,1000,1400,2000,2800,4000,5600,8000,11200,16000};
    static constexpr int count=sizeof(edges)/sizeof(edges[0])-1;
    struct Run {double start=-1;int hits=0;};
    Run runs[count]{};
    int local=0,peer=0,group=0;
    float sr=0;
    double left=-1,right=-1;
    SharedPeak best;
    void update(const Spectrum& a,const Spectrum& b,float rate,double now,int id,int other,int key){
        if(!key||!a.ready||!b.ready||rate<=0||now-a.dataTime>125||now-b.dataTime>125||
           std::abs(a.dataTime-b.dataTime)>80){
            *this={};return;
        }
        if(local!=id||peer!=other||group!=key||sr!=rate||
           a.dataTime-left>125||b.dataTime-right>125||a.dataTime<left||b.dataTime<right)
            *this={};
        if(a.dataTime==left||b.dataTime==right)return;
        local=id;peer=other;group=key;sr=rate;left=a.dataTime;right=b.dataTime;
        best={};
        const double t=std::min(left,right);
        int i=1;
        for(int band=0;band<count;++band){
            float strength=-160,diff=0;
            for(;i<int(Spectrum::N/2)&&i*rate/Spectrum::N<edges[band+1];++i){
                if(i*rate/Spectrum::N<edges[0])continue;
                float x=a.output[i],y=b.output[i];
                if(std::abs(x-y)<=6 && std::min(x,y)>strength){
                    strength=std::min(x,y);diff=x-y;
                }
            }
            auto& run=runs[band];
            if(strength<-48){run={};continue;}
            if(!run.hits++)run.start=t;
            if(run.hits>=10&&t-run.start>=750&&strength>best.score)
                best={edges[band],edges[band+1],other,strength,diff,(t-run.start)*.001};
        }
    }
};
