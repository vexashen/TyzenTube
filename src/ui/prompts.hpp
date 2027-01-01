// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/glyphs.hpp"
#include <initializer_list>

namespace hui::ui {
enum class ActionKey { confirm, back, triangle, square, none };
struct Prompt { ActionKey button; std::string_view label; };

inline void prompts(gfx::DrawList &list, const FontRef &font, bool swap,
                    std::initializer_list<Prompt> items, float x, float baseline,
                    float size, gfx::Color ink, gfx::Align align = gfx::Align::left)
{
    if (!font.font || !font.texture) return;
    const float gap = size * 1.45f;
    if (align != gfx::Align::left) {
        float width = -gap;
        for (auto item : items)
            width += gap + font.measure(item.label,size) + (item.button == ActionKey::none ? 0 : size*1.35f);
        x -= align == gfx::Align::center ? width/2 : width;
    }
    for (auto item : items) {
        if (item.button != ActionKey::none) {
            const auto key = item.button == ActionKey::square ? Button::square :
                             item.button == ActionKey::triangle ? Button::triangle :
                             ((item.button == ActionKey::back) != swap ? Button::circle : Button::cross);
            Fonts fonts{};
            fonts.regular = fonts.semibold = font;
            draw_button(list,fonts,GlyphStyle::dark(),key,x,baseline-size*.36f,size*1.12f);
            x+=size*1.35f;
        }
        x+=text(list,font,item.label,x,baseline,size,ink)+gap;
    }
}
}
