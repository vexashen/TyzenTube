// youtube-tv - The vertical glide of a feed's rows.
// Copyright (C) 2026 SponsorBlock for PS5 contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/row_scroll.hpp"

#include <cmath>
#include <algorithm>

namespace hui::app
{

bool RowScroll::set_pitch(float pitch)
{
    if (pitch_ > 0.0f && std::fabs(pitch - pitch_) < kTolerance)
        return false;
    // Scale the offset with the rows so the same row stays in view (and a
    // glide in progress carries on from the same place).
    if (pitch_ > 0.0f)
    {
        offset_ *= pitch / pitch_;
        origin_ *= pitch / pitch_;
    }
    pitch_ = pitch;
    return true;
}

void RowScroll::jump_to(int row)
{
    destination_ = -1;
    offset_ = target(row);
}

void RowScroll::glide(int row, float dt)
{
    const float goal = target(row);
    if (goal == offset_) { destination_ = -1; return; }
    if (destination_ != row)
    {
        destination_ = row;
        origin_ = offset_;
        elapsed_ = 0;
    }
    // Retarget from the visible position, even on a fast reversal.
    elapsed_ += std::max(0.f,dt);
    const float t = std::min(1.f,elapsed_/.215f);
    const float remaining = 1.f-t;
    offset_ = goal + (origin_-goal)*remaining*remaining*remaining;
    if (std::fabs(goal - offset_) < 0.5f)
        offset_ = goal;
}

} // namespace hui::app
