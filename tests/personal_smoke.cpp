#include "app/personal.hpp"
#include <cassert>
using namespace hui;
using namespace hui::app;
int main(){
    Personal one,two;
    Settings a,b;
    a.color_scheme=5; a.spectrum_style=3; a.home_no_live=true;
    a.hide_watched_home=true; a.hidden_sections=123; a.video_volume=0;
    b.color_scheme=4; b.video_volume=7;
    one.hidden={"Sports","Recommended"};
    one.searches={"Göteborg live","ambient"};
    one.favorites.push_back({"UC01234567890123456789_A","Åsa",{},{},{}});
    std::swap(one.order[2],one.order[7]);
    auto exported=pack_profile(a,one);
    auto guest=pack_profile(b,two);
    assert(unpack_profile(exported,b,two));
    assert(b.color_scheme==5 && b.spectrum_style==3 && b.home_no_live && b.hide_watched_home);
    assert(b.hidden_sections==123 && b.video_volume==7);
    assert(two.searches==one.searches && two.hidden==one.hidden && two.order==one.order && two.favorites.at(0).name=="Åsa");
    yt::FeedItem item;
    assert(two.excludes(item,b));
    item.shelf="Music";assert(!two.excludes(item,b));
    item.live=true;assert(two.excludes(item,b));
    assert(unpack_profile(guest,b,two));
    assert(b.color_scheme==4 && !b.home_no_live && two.favorites.empty() && two.searches.empty());
    assert(!unpack_profile(exported.substr(0,81),b,two));
    one.order="AAAAAAAAAAAA";
    assert(!unpack_profile(pack_profile(a,one),b,two));
    exported[25]^=1;assert(!unpack_profile(exported,b,two));
    assert(b.color_scheme==4 && two.searches.empty());
}
