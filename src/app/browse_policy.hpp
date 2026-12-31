#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
namespace hui::app {
template<class Items>
int restore_card(const Items &items, int old, const std::string &id)
{
    if (items.empty()) return -1;
    const int count = static_cast<int>(items.size());
    const int at = std::clamp(old,0,count-1);
    if (id.empty() || items[at].video_id == id) return at;
    for (int d=1; d<count; ++d)
    {
        if (at >= d && items[at-d].video_id == id) return at-d;
        if (at+d < count && items[at+d].video_id == id) return at+d;
    }
    return at;
}
struct ThumbRequest {
    std::uint64_t frame = 0;
    int priority = 0;
    void touch(std::uint64_t now, int rank)
    {
        priority = frame == now ? std::max(priority,rank) : rank;
        frame = now;
    }
    bool operator<(const ThumbRequest &other) const
    {
        return frame == other.frame ? priority < other.priority : frame < other.frame;
    }
};
constexpr unsigned browse_interval(unsigned repeats)
{
    return repeats >= 12 ? 72000 : repeats >= 5 ? 90000 : 110000;
}
}
