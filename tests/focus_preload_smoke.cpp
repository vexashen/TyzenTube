#include "yt/focus_preload.hpp"
#include <cassert>
int main() {
    yt::FocusPreload focus;
    auto ticks = [&](std::string id, int frames) {
        int n = 0;
        while(frames-- > 0) n += focus.tick(id, 1.f/60.f);
        return n;
    };
    for(int i=0;i<100;i++) assert(ticks(std::to_string(i), 25)==0);
    assert(ticks("",120)==0);
    assert(ticks("first",45)==0);
    assert(ticks("first",8)==1);
    assert(ticks("second",290)==0);
    assert(ticks("third",90)==1);
    assert(ticks("third",4000)==0);
    assert(ticks("",1)==0);
    assert(!focus.tick("third",9.f));
    assert(ticks("third",60)==1);
}
