#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
namespace hui::app {
// Small fixed sample taken on the image worker. Ignore black bars and flat highlights.
inline unsigned cinema_color(const std::vector<std::uint8_t> &pixels, int w, int h)
{
    if (w <= 0 || h <= 0 || pixels.size()/4 < static_cast<std::size_t>(w)*h) return 0;
    unsigned red=0, green=0, blue=0, total=0;
    for (int j=1;j<=6;++j)
        for (int i=1;i<=10;++i)
        {
            const auto offset = 4*((static_cast<std::size_t>(h)*j/7)*w + static_cast<std::size_t>(w)*i/11);
            unsigned r=pixels[offset], g=pixels[offset+1], b=pixels[offset+2];
            if (pixels[offset+3]<128 || r+g+b<90 || r+g+b>690) continue;
            const unsigned weight=1+std::max(r,std::max(g,b))-std::min(r,std::min(g,b));
            red+=r*weight; green+=g*weight; blue+=b*weight; total+=weight;
        }
    return total ? ((red/total)<<16) | ((green/total)<<8) | (blue/total) : 0;
}
template<class Items> int next_unfinished(const Items &items,int current)
{
    const int count=static_cast<int>(items.size());
    for (int step=1;step<=count;++step)
    {
        const int index=(current+step)%count;
        const auto &item=items[index];
        if (index!=current && item.video_id.size()==11 && !item.live &&
            item.watched>=.03f && item.watched<=.95f) return index;
    }
    return -1;
}
}
