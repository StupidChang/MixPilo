#pragma once
#include "Spectrum.h"
#include <map>
#include <vector>
#include <cstdint>

// Message-thread observations only. A frame can vote once per band,
// irrespective of how many peers or FFT bins coincide.
struct Arrangement {
    using Id = std::uint64_t;
    using Sources = std::map<Id,const Spectrum*>;
    static constexpr int length=96;
    static constexpr int edges[]={60,160,350,800,2000,5000,12000};
    struct Counts {
        int active=0, together=0, shared=0, louder=0;
        std::array<int,6> bands{};
        Counts& operator+=(const Counts& x){
            active+=x.active; together+=x.together; shared+=x.shared; louder+=x.louder;
            for(int i=0;i<6;++i)bands[i]+=x.bands[i];
            return *this;
        }
        int percent(int n)const{return active?int(std::round(100.*n/active)):0;}
        int peak()const{return int(std::max_element(bands.begin(),bands.end())-bands.begin());}
    };
    struct Result {
        int frames=0;
        Counts total;
        std::map<Id,Counts> peers;
        Id top()const{
            Id best=0;
            for(auto& p:peers)
                if(!best || p.second.shared>peers.at(best).shared ||
                   (p.second.shared==peers.at(best).shared && p.second.together>peers.at(best).together))
                    best=p.first;
            return best;
        }
    };
    Result live,before,after;
    enum Mode { monitor, captureA, captureB, review } mode=monitor;
    std::array<Result,length> ring;
    int cursor=0;
    double last=-1;
    std::map<Id,double> times;
    std::vector<Id> lineup;
    void clearLive(){
        live={};cursor=0;last=-1;times.clear();
    }
    void cancel(){
        mode=monitor;clearLive();
    }
    void begin(bool second){
        if(second&&!before.frames)return;
        clearLive();after={};
        if(!second)before={};
        mode=second?captureB:captureA;
    }
    static Result analyse(const Spectrum& focus,float rate,const Sources& peers){
        Result r;r.frames=1;
        auto& t=r.total;
        std::vector<std::pair<int,int>> bins;
        int band=0;
        const int end=std::min(int(Spectrum::N/2),int(std::ceil(edges[6]*Spectrum::N/rate)));
        const int start=int(std::ceil(edges[0]*Spectrum::N/rate));
        for(int i=start;i<end;++i){
            if(!(focus.output[i]>=-48))continue;
            while(band<5 && i*rate>=edges[band+1]*Spectrum::N)++band;
            bins.emplace_back(i,band);
        }
        t.active=!bins.empty();
        for(auto& p:peers){
            auto& c=r.peers[p.first];c.active=t.active;
            if(!t.active)continue;
            auto& curve=p.second->output;
            if(*std::max_element(curve.begin()+start,curve.begin()+end)<-48)continue;
            c.together=t.together=1;
            for(auto bin:bins){
                int i=bin.first;
                if(curve[i]<-48 || curve[i]<focus.output[i]-6)continue;
                t.shared=c.shared=1;
                t.bands[bin.second]=c.bands[bin.second]=1;
                if(curve[i]>=focus.output[i]+3)c.louder=t.louder=1;
            }
        }
        return r;
    }
    enum State { waiting, fresh, interrupted, quiet };
    State observe(const Spectrum& focus,float rate,const Sources& peers,double now){
        if(mode==review)return fresh;
        std::vector<Id> ids;
        for(auto& p:peers)ids.push_back(p.first);
        if(last>=0 && (lineup!=ids || now-last>220 || focus.dataTime<last)){
            bool recording=mode!=monitor;
            cancel();
            if(recording)return interrupted;
        }
        auto valid=[&](const Spectrum& s,Id id){
            return s.ready && now-s.dataTime<=125 && s.dataTime>=0 &&
                   (!times.count(id)||times[id]<s.dataTime) &&
                   std::abs(s.dataTime-focus.dataTime)<=65;
        };
        if(rate<8000 || !valid(focus,0))return waiting;
        for(auto& p:peers)if(!valid(*p.second,p.first))return waiting;
        last=focus.dataTime;times[0]=last;lineup=ids;
        for(auto& p:peers)times[p.first]=p.second->dataTime;
        ring[cursor]=analyse(focus,rate,peers);
        cursor=(cursor+1)%length;
        int n=std::min(length,live.frames+1);
        live={};live.frames=n;
        for(int i=0;i<n;++i){
            live.total+=ring[i].total;
            for(auto& p:ring[i].peers)live.peers[p.first]+=p.second;
        }
        if(n==length && mode!=monitor){
            if(live.total.active<12){cancel();return quiet;}
            if(mode==captureA){before=live;mode=monitor;}
            else {after=live;mode=review;}
        }
        return fresh;
    }
};
