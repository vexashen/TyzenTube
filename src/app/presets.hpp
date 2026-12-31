// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "core/settings.hpp"
namespace hui::app {
enum class LayoutPreset { cinema, compact, large };
inline void apply_layout(Settings &s, LayoutPreset preset)
{
    s.ui_layout = preset == LayoutPreset::compact ? 0 : 1;
    s.grid_columns = preset == LayoutPreset::large ? 3 : preset == LayoutPreset::compact ? 5 : 4;
    s.title_lines = preset == LayoutPreset::large ? 3 : preset == LayoutPreset::compact ? 1 : 2;
    s.rounded_cards = true;
}
enum class SkipPreset { sponsors, ask, quiet };
inline void apply_skips(Settings &s, SkipPreset preset)
{
    s.sb_enabled = true;
    for (int i=0; i<8; ++i)
    {
        if (preset == SkipPreset::sponsors) s.sb_act[i] = i == 0 ? 2 : 0;
        else if (preset == SkipPreset::ask) s.sb_act[i] = 3;
        else s.sb_act[i] = i == 7 ? 0 : 1;
    }
    // Highlight and whole-video notices are never automatic skip targets.
}
}
