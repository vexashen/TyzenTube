// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace hui::app {
constexpr int recovery_height(int height)
{
    if (height > 1080) return 1080;
    if (height > 720) return 720;
    if (height > 480) return 480;
    if (height > 360) return 360;
    return height;
}
}
