#pragma once
#include "Spectrum.h"

// One observation per fresh UI spectrum. Each local bin votes at most once
// per frame, regardless of the number of peers sharing that bin.
struct GroupVotes {
    struct Vote {int hits=0;double hz=0;};
    Vote votes[32]{};
    int frames=0;
    double last=-1;
    void observe(const Spectrum& local,float sr,const std::vector<const Spectrum*>& peers){
        if(!local.ready||local.dataTime<=last)return;
        last=local.dataTime;
        ++frames;
        float strongest=-160,hz=0;
        for(int i=6;i<int(Spectrum::N/2)-5;++i){
            const float f=i*sr/Spectrum::N;
            if(f<180||f>12000||f>sr*.4f)continue;
            const auto& curve=local.output;
            float db=curve[i];
            if(db<-42||db<=strongest||db<=curve[i-1]||db<curve[i+1]||
               db-std::max(curve[i-4],curve[i+4])<10)continue;
            for(auto* p:peers){
                if(p==&local||!p->ready||std::abs(last-p->dataTime)>60)continue;
                float diff=db-p->output[i];
                if(diff>=1.5f&&diff<=6&&p->output[i]>=-48){
                    strongest=db;hz=f;break;
                }
            }
        }
        if(hz){
            auto& v=votes[int(4*std::log2(hz/180))];
            v.hits++;v.hz+=hz;
        }
    }
    static constexpr int leadRole=9; // Stable bus parameter index in Plugin.cpp
    int suggestionForRole(int role)const{return role==leadRole?0:suggestion();}
    int suggestion()const{
        Vote best;
        for(auto v:votes)if(v.hits>best.hits)best=v;
        if(frames<60||best.hits<.65*frames)return 0;
        return int(std::round(best.hz/best.hits));
    }
};
