#pragma once
#include "Meter.h"
#include <complex>

// Message thread only. Periodic Hann, coherent amplitude calibration.
// Pack left and right into one complex FFT. Mirrored bin powers cancel
// the cross term, including for antiphase stereo content.
struct Spectrum {
    static constexpr unsigned N = Meter::N;
    using Complex = std::complex<float>;
    using Curve = std::array<float, N/2>;
    std::array<Meter::Frame, N> history{};
    Curve input{}, output{};
    unsigned cursor = 0, filled = 0;
    bool ready = false;

    struct Tables {
        std::array<float, N> window{};
        std::array<Complex, N/2> roots{};
        std::array<unsigned, N> reversed{};
        Tables() {
            for (unsigned i=0; i<N; ++i) {
                const double angle = 6.283185307179586*i/N;
                window[i] = float(.5-.5*std::cos(angle));
                if (i<N/2) roots[i] = {float(std::cos(angle)),float(-std::sin(angle))};
                reversed[i] = (reversed[i/2]>>1) | ((i&1)*(N/2));
            }
        }
    };
    double pollTime=-1, dataTime=-1;
    void refresh(Meter& meter,double now){
        if(pollTime>=0 && now-pollTime<35)return;
        const bool gap=pollTime<0 || now-pollTime>450;
        pollTime=now;
        if(meter.discardStale() || gap){
            meter.drain([](auto){});
            reset();
            return;
        }
        if(now-dataTime>450)reset();
        if(meter.drain([&](auto frame){push(frame);})){
            dataTime=now;
            analyze();
        }
    }
    // Find a local spectral peak, without classifying it as unwanted.
    float prominentHz(float sr) const {
        if(!ready || sr<=0)return 0;
        float best=-160, result=0;
        for(unsigned i=6;i+5<N/2;++i){
            float hz=i*sr/N;
            if(hz<180 || hz>12000 || hz>sr*.4f)continue;
            float level=output[i];
            if(level<-60 || level<=best || level<=output[i-1] || level<output[i+1])continue;
            float shoulders=std::max(output[i-4],output[i+4]);
            if(level-shoulders>=10){best=level;result=std::round(hz);}
        }
        return result;
    }
    void reset() { cursor=filled=0; ready=false; }
    void push(Meter::Frame frame) {
        history[cursor]=frame;
        cursor=(cursor+1)%N;
        if (filled<N) ++filled;
    }
    void analyze() {
        if (filled<N) return;
        transform(false,input);
        transform(true,output);
        ready=true;
    }
    void transform(bool post, Curve& db) const {
        static const Tables t;
        std::array<Complex,N> x;
        for (unsigned i=0;i<N;++i) {
            auto f=history[(cursor+i)%N];
            x[t.reversed[i]]=t.window[i]*(post?Complex(f.outL,f.outR):Complex(f.l,f.r));
        }
        for (unsigned size=2;size<=N;size*=2)
            for (unsigned base=0;base<N;base+=size)
                for (unsigned j=0;j<size/2;++j) {
                    auto& a=x[base+j];
                    auto& b=x[base+j+size/2];
                    const auto v=b*t.roots[j*(N/size)];
                    b=a-v;
                    a+=v;
                }
        db[0]=-160;
        for(unsigned i=1;i<N/2;++i) {
            const float p=(std::norm(x[i])+std::norm(x[N-i]))*(4.f/N/N);
            db[i]=10*std::log10(std::max(p,1e-16f));
        }
    }
};
