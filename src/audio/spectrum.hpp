#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace hui::audio {
// A single mixer writer and UI reader. Drop excess samples on a slow UI frame.
struct Monitor {
    static constexpr unsigned capacity=8192;
    std::array<float,capacity> pcm{};
    std::atomic<unsigned> head{0},tail{0};
    std::atomic<bool> enabled{false};
    void push(const float *stereo,unsigned frames) {
        if(!enabled.load(std::memory_order_relaxed)) return;
        unsigned h=head.load(std::memory_order_relaxed);
        if(frames>capacity-(h-tail.load(std::memory_order_acquire))) return;
        for(unsigned i=0;i<frames;++i)
            pcm[h++%capacity]=.55f*stereo[2*i]+.45f*stereo[2*i+1];
        head.store(h,std::memory_order_release);
    }
};
static_assert(std::atomic<unsigned>::is_always_lock_free && std::atomic<bool>::is_always_lock_free);
inline Monitor monitor;

struct Spectrum {
    static constexpr int N=2048, bands=64;
    std::array<float,N> pcm{},real{},imag{},window{};
    std::array<float,N/2> cs{},sn{};
    std::array<float,bands> level{},goal{};
    std::array<int,bands+1> edge{};
    unsigned write=0;
    float elapsed=0,phase=0;
    Spectrum(){
        for(int i=0;i<N;++i){
            float a=6.2831853f*i/N;
            window[i]=.5f-.5f*std::cos(a);
            if(i<N/2){cs[i]=std::cos(a);sn[i]=-std::sin(a);}
        }
        edge[0]=2;
        for(int i=1;i<=bands;++i)
            edge[i]=std::max(edge[i-1]+1,int(2*std::pow(380.f,float(i)/bands)));
    }
    void reset(){
        monitor.enabled.store(false);
        monitor.tail.store(monitor.head.load());
        level.fill(0);goal.fill(0);pcm.fill(0);elapsed=phase=0;
    }
    void transform(){
        for(int i=0,j=0;i<N;++i){
            real[j]=pcm[(write+i)%N]*window[i];
            imag[j]=0;
            int bit=N/2;
            while(bit && (j&bit)){j^=bit;bit>>=1;}
            j^=bit;
        }
        for(int span=2;span<=N;span*=2)
            for(int start=0;start<N;start+=span)
                for(int k=0;k<span/2;++k){
                    int a=start+k,b=a+span/2,t=k*N/span;
                    float x=real[b]*cs[t]-imag[b]*sn[t],y=real[b]*sn[t]+imag[b]*cs[t];
                    real[b]=real[a]-x;imag[b]=imag[a]-y;
                    real[a]+=x;imag[a]+=y;
                }
        for(int i=0;i<bands;++i){
            float power=0;
            for(int k=edge[i];k<edge[i+1];++k)
                power=std::max(power,real[k]*real[k]+imag[k]*imag[k]);
            goal[i]=std::clamp((10*std::log10(power/(512*512)+1e-10f)+68+i*.1f)/64,0.f,1.f);
        }
    }
    void tick(float dt,bool playing){
        monitor.enabled.store(playing,std::memory_order_relaxed);
        if(playing) phase+=dt;
        elapsed+=dt;
        if(elapsed>=1.f/30){
            elapsed=0;
            unsigned t=monitor.tail.load(std::memory_order_relaxed),h=monitor.head.load(std::memory_order_acquire);
            if(!playing || h==t){goal.fill(0);pcm.fill(0);}
            else {
                if(h-t>N)t=h-N;
                while(t!=h) pcm[write++%N]=monitor.pcm[t++%Monitor::capacity];
                transform();
            }
            monitor.tail.store(h,std::memory_order_release);
        }
        for(int i=0;i<bands;++i){
            const float target=.62f*goal[i]+.19f*(goal[std::max(i-1,0)]+goal[std::min(i+1,bands-1)]);
            level[i]+=(target-level[i])*std::min(1.f,dt*(target>level[i]?23:6));
        }
    }
};
}
