#include "yt/buffer_policy.hpp"
#include <cassert>
int main() {
    yt::BufferPolicy b;
    assert(b.target(false,false,true)==140 && b.target(true,false,true)==600);
    assert(b.target(false,false)==180 && b.target(false,true)==140);
    assert(!b.sample(1,true) && !b.sample(120000,true));
    assert(b.sample(120001,true) && b.target(false,false)==350);
    assert(b.target(false,false,true)==350);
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
    yt::FreezeGuard f;
    for(int i=0;i<30;i++) assert(!f.sample(1,1,false,false));
    for(int i=0;i<11;i++) assert(!f.sample(1,1,false,true));
    assert(!f.sample(1,30,false,true));
    for(int i=0;i<11;i++) assert(!f.sample(1,30,false,true));
    assert(f.sample(1,30,false,true));
    assert(!f.sample(.1,30,true,true));
}
