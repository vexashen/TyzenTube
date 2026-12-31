// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "yt/types.hpp"
#include <algorithm>
#include <vector>
namespace hui::app {
// Only surface titles already present in the guest feed. Never fetch history.
template<class Lookup>
void guest_resume(std::vector<yt::FeedItem>& rows, Lookup lookup)
{
    std::vector<yt::FeedItem> unfinished;
    for (auto &item : rows)
    {
        if (item.live || item.video_id.size()!=11 || item.length_s <= 25.0)
            continue;
        const double seconds = lookup(item.video_id);
        if (!(seconds >= 10.0 && seconds < item.length_s - 15.0))
            continue;
        item.watched = static_cast<float>(seconds / item.length_s);
        if (unfinished.size() >= 12 || item.shelf == "Continue watching" ||
            std::any_of(unfinished.begin(),unfinished.end(),
                        [&](const auto &other){ return other.video_id == item.video_id; }))
            continue;
        unfinished.push_back(item);
        unfinished.back().shelf = "Continue watching";
    }
    rows.insert(rows.begin(),unfinished.begin(),unfinished.end());
}
}
