#include "audio/spectrum.hpp"
#include <cassert>
#include <cstdio>
using namespace hui::audio;
int main(){
    Spectrum s;
    float samples[1600]{};
    auto peak=[&](){return *std::max_element(s.level.begin(),s.level.end());};
    auto run=[&](int hz,int right){
        s.reset();
        for(int frame=0;frame<60;++frame){
            for(int i=0;i<800;++i){
                float v=.55f*std::sin((frame*800+i)*6.2831853*hz/48000);
                samples[2*i]=right?0:v;
                samples[2*i+1]=right?v:0;
            }
            monitor.push(samples,800);
            s.tick(1.f/60,true);
        }
        auto pos=std::max_element(s.level.begin(),s.level.end())-s.level.begin();
        printf("%d Hz band %ld level %.3f\n",hz,long(pos),peak());
        if(hz) assert(peak()>.5f);
        else assert(peak()==0);
        return pos;
    };
    run(0,0);
    auto bass=run(94,1),voice=run(750,0),high=run(8000,1);
    assert(bass<voice && voice<high);
    for(int i=0;i<80;i++) s.tick(1.f/60,false);
    assert(peak()<.001f);
    s.reset();
    assert(!monitor.enabled && peak()==0);
}
