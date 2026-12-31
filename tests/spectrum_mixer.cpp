#include "audio/mixer.hpp"
#include "audio/stream_ring.hpp"
#include "audio/spectrum.hpp"
#include <cassert>
using namespace hui::audio;
int main(){
    Mixer mixer;
    StreamRing ring;
    mixer.attach_stream(1,&ring);
    Spectrum spectrum;
    float input[1600];
    std::int16_t output[1600];
    for(int frame=0;frame<100;++frame){
        for(int i=0;i<800;++i)
            input[2*i]=input[2*i+1]=.4f*std::sin((frame*800+i)*6.2831853*750/48000);
        if(frame<30) assert(ring.write(input,800)==800);
        mixer.render(output,800);
        spectrum.tick(1.f/60,true);
        if(frame==29) assert(spectrum.level[30]>.5f);
    }
    assert(*std::max_element(spectrum.level.begin(),spectrum.level.end())<.01f);
}
