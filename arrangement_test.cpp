#include "Arrangement.h"
#include <cassert>
#include <cstdio>
int main(){
    static Spectrum a,b,c;
    a.ready=b.ready=c.ready=true;
    Arrangement::Sources peers{{1,&b},{2,&c}};
    for(float rate:{44100.f,48000.f,96000.f,192000.f}){
        int i=int(std::round(750*Spectrum::N/rate));
        a.output.fill(-160);b.output.fill(-160);c.output.fill(-160);
        a.output[i]=-20;b.output[2*i]=-19;
        auto separate=Arrangement::analyse(a,rate,peers);
        assert(separate.total.together && !separate.total.shared);
        b.output[i]=-27;
        assert(!Arrangement::analyse(a,rate,peers).total.shared);
        b.output[i]=-26;c.output[i]=-15;
        auto both=Arrangement::analyse(a,rate,peers);
        assert(both.total.bands[2]==1 && both.total.shared==1 && both.total.louder && both.peers.at(1).shared);
        a.output[i]=-160;
        assert(!Arrangement::analyse(a,rate,peers).total.active);
        a.output[i]=-35;b.output[i]=-41;c.output[i]=-30;
        Arrangement s;
        auto tick=[&](bool extra){
            a.dataTime+=42;b.dataTime=c.dataTime=a.dataTime;
            return s.observe(a,rate,extra?peers:Arrangement::Sources{},a.dataTime);
        };
        s.begin(false);
        for(int j=0;j<96;j++)tick(false);
        assert(s.before.frames==96&&!s.before.total.shared);
        s.begin(true);
        for(int j=0;j<96;j++)tick(true);
        assert(s.mode==Arrangement::review&&s.after.total.shared==96&&s.after.total.louder==96);
        s.begin(true);tick(true);
        assert(tick(false)==Arrangement::interrupted);
        s.begin(true);tick(true);
        assert(s.observe(a,rate,peers,a.dataTime)==Arrangement::waiting&&s.live.frames==1);
        assert(s.observe(a,rate,peers,a.dataTime+300)==Arrangement::interrupted);
        s.begin(true);a.output[i]=-160;
        for(int j=0;j<96;j++)tick(true);
        assert(!s.after.frames&&s.before.frames);
        s.cancel();
        for(int j=0;j<192;j++){
            a.output[i]=j%2?-20:-160;
            b.output[i]=c.output[i]=j%2?-160:-20;b.output[2*i]=-160;
            tick(true);
        }
        assert(s.live.total.active==48&&!s.live.total.together&&!s.live.total.shared);
    }
    puts("Arrangement: overlap, octave, alternation, silence, gain, stale data and A/B passed at 4 rates");
}
