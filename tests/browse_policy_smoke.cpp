#include "app/browse_policy.hpp"
#include "core/input.hpp"
#include <cassert>
#include <vector>
int main()
{
    using namespace hui;
    using namespace hui::app;
    struct Card { std::string video_id; };
    std::vector<Card> cards{{"new"},{"a"},{"b"},{"c"}};
    assert(restore_card(cards,1,"b")==2);
    assert(restore_card(cards,3,"a")==1);
    assert(restore_card(cards,8,"missing")==3);
    assert(restore_card(cards,1,"missing")==1);
    cards.clear();
    assert(restore_card(cards,1,"b")==-1);
    ThumbRequest focused{50,3}, visible{50,2}, ahead{50,0};
    assert(ahead < visible && visible < focused);
    focused.touch(50,0);
    assert(visible < focused);
    ahead.touch(51,2);
    assert(focused < ahead);
    focused.touch(51,0);
    assert(focused < ahead);
    InputTracker tracker;
    PadSample pad;
    pad.connected=true;
    auto read = [&](unsigned t) { pad.timestamp_us=t; return tracker.update({&pad,1}, t); };
    read(1);
    pad.buttons=pad_bits::kDown;
    assert(read(100).nav==Direction::down);
    assert(read(350099).nav==Direction::none);
    unsigned now=350100;
    for(unsigned n=0;n<18;n++)
    {
        auto settings=tracker.settings();
        settings.repeat_interval_us=browse_interval(n);
        tracker.set_settings(settings);
        assert(read(now).nav_repeat);
        now += n<5 ? 110000 : n<12 ? 90000 : 72000;
        assert(read(now-1).nav==Direction::none);
    }
    pad.buttons=0;
    assert(read(now).nav==Direction::none);
    pad.buttons=pad_bits::kLeft;
    auto tap=read(now+10);
    assert(tap.nav==Direction::left && !tap.nav_repeat);
}
