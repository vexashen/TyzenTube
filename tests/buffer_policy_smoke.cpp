#include "yt/buffer_policy.hpp"
#include <cassert>
int main() {
    yt::BufferPolicy b;
    assert(yt::downloaded_seconds(750000,4000000)==1.5);
    assert(yt::downloaded_seconds(1000,0)<0);
    assert(b.initial_ms(false,true,false,1.49)==140);
    assert(b.initial_ms(false,true,false,1.5)==90);
    assert(b.initial_ms(false,false,true,2)==90);
    assert(b.initial_ms(false,false,false,2)==120);
    assert(b.initial_ms(true,true,true,2)==600);
    assert(b.target(false,false,true)==110 && b.target(true,false,true)==600);
    assert(b.target(false,false)==180 && b.target(false,true)==140);
    assert(!b.sample(1,true) && !b.sample(120000,true));
    assert(b.sample(120001,true) && b.target(false,false)==350);
    assert(b.target(false,false,true)==350);
    assert(b.initial_ms(false,true,true,4)==350);
    assert(!b.sample(999999,true));
    b.sample(1000000,false);
    b.sample(1500000,false);
    b.sample(1600000,true);
    assert(b.sample(1720000,true) && b.target(false,true)==550);
    assert(b.target(true,false)==600);
    b.sample(2000000,false);
    b.sample(22000000,false);
    assert(b.level==1);
    b.sample(42000000,false);
    assert(b.level==0);
    assert(yt::sound_first(false,4799,48000));
    assert(!yt::sound_first(false,4800,48000));
    assert(!yt::sound_first(true,0,48000));
    yt::AudioRecovery recovery;
    for (int hour=0;hour<24;++hour) {
        for(int i=0;i<12;++i) assert(recovery.retry());
        assert(!recovery.retry());
        recovery.wrote(30*48000-1,48000);
        assert(!recovery.retry());
        recovery.wrote(1,48000);
        assert(recovery.attempts==0);
    }
    yt::FreezeGuard f;
    for(int i=0;i<30;i++) assert(!f.sample(1,1,false,false));
    for(int i=0;i<11;i++) assert(!f.sample(1,1,false,true));
    assert(!f.sample(1,30,false,true));
    for(int i=0;i<11;i++) assert(!f.sample(1,30,false,true));
    assert(f.sample(1,30,false,true));
    assert(!f.sample(.1,30,true,true));
}
