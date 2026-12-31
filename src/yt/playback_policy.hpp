// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "yt/types.hpp"
#include <algorithm>
#include <cstdint>
namespace yt {
inline constexpr char kHighResolutionUnavailable[] = "High resolution requires an available hardware decoder";
inline void limit_to_software(CodecChoice &choice)
{
    choice.max_height = choice.max_height > 0 ? std::min(choice.max_height,1080) : 1080;
    choice.exact_itag = 0;
    choice.exact_height = 0;
    choice.decode = DecodeMode::software;
}
struct FrameHealth
{
    float elapsed = 0;
    std::uint64_t baseline = 0;
    int strikes = 0;
    double last_clock = -1;
    bool warm = false;
    bool sample(float dt, double clock, std::uint64_t dropped)
    {
        if (last_clock < 0 || clock < last_clock || clock - last_clock > 1.0 ||
            dropped < baseline || dt > 0.5f)
        {
            elapsed = 0;
            strikes = 0;
            baseline = dropped;
            warm = false;
        }
        last_clock = clock;
        elapsed += dt;
        if (elapsed < (warm ? 4.0f : 1.0f)) return false;
        strikes = warm && dropped - baseline >= 12 ? strikes+1 : 0;
        warm = true;
        elapsed = 0;
        baseline = dropped;
        if (strikes < 2) return false;
        strikes = 0;
        return true;
    }
};
}
