// youtube-tv - The menu a video card opens when Cross is held (SmartTube's).
// Copyright (C) 2026 SponsorBlock for PS5 contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/card_menu.hpp"

#include "app/theme.hpp"

#include <algorithm>

namespace hui::app
{
namespace
{

const gfx::Color kInk = gfx::Color::rgb(0xffffff);
const gfx::Color kMuted = gfx::Color::rgb(0xaaaaaa);
constexpr float kWidth = 720.0f;
constexpr float kRow = 79.0f;
constexpr float kHeader = 211.0f;

} // namespace

void CardMenu::open(std::string title, std::vector<Entry> entries)
{
    title_ = std::move(title);
    entries_ = std::move(entries);
    focus_ = 0;
    active_ = !entries_.empty();
}

void CardMenu::close()
{
    active_ = false;
}

int CardMenu::handle(const InputFrame &input, ui::Feedback &feedback)
{
    if (!active_)
        return -1;
    if (input.is_pressed(Action::back))
    {
        active_ = false;
        feedback.play(audio::Cue::back);
        return -1;
    }
    const int count = static_cast<int>(entries_.size());
    if (input.nav == Direction::up || input.nav == Direction::down)
    {
        const int next = focus_ + (input.nav == Direction::down ? 1 : -1);
        if (next >= 0 && next < count)
        {
            focus_ = next;
            feedback.play(audio::Cue::focus);
        }
        return -1;
    }
    if (input.is_pressed(Action::confirm) && focus_ >= 0 && focus_ < count)
    {
        active_ = false;
        feedback.play(audio::Cue::select);
        return entries_[static_cast<std::size_t>(focus_)].id;
    }
    return -1;
}

void CardMenu::update(float dt)
{
    const float target = active_ ? 1.0f : 0.0f;
    const float step = dt * 6.0f;
    shown_ = shown_ < target ? std::min(target, shown_ + step) : std::max(target, shown_ - step);
}

void CardMenu::draw(ui::Canvas &canvas, const ui::Fonts &fonts) const
{
    if (shown_ < 0.01f || fonts.regular.font == nullptr || fonts.semibold.font == nullptr)
        return;
    auto &list = canvas.list;
    const float x = gfx::kVirtualWidth - (kWidth+40.f)*shown_;
    const auto &colors = palette(scheme_);
    const auto accent = gfx::Color::rgb(0xff7588);
    list.push_opacity(std::min(1.f,shown_*1.4f));
    list.rounded_rect({0,0,1920,1080},0,gfx::Color::rgb(0x03040c,.62f));
    list.shadow({x,40,kWidth,1000},38,32,gfx::Color::rgb(0,.35f));
    list.gradient_rect({x,40,kWidth,1000},38,gfx::mix(colors.dialog,gfx::Color::rgb(0x352438),.72f),
                       gfx::Color::rgb(0x11111d));
    list.rounded_rect({x+50,86,6,20},3,accent);
    const int count = static_cast<int>(entries_.size());
    const int visible = static_cast<int>((1016.f-kHeader)/kRow);
    const int first = std::clamp(focus_-visible/2,0,std::max(0,count-visible));
    ui::text(list,fonts.semibold,"QUICK ACTIONS",x+70,103,22,accent);
    if (count > visible)
        ui::text(list,fonts.regular,std::to_string(focus_+1)+" / "+std::to_string(count),
                 x+kWidth-50,103,22,kMuted,gfx::Align::right);
    ui::text(list,fonts.semibold,fonts.semibold.font->fit(title_,33,kWidth-100),x+50,157,33,kInk);
    list.rounded_rect({x+50,185,kWidth-100,2},1,kInk.with_alpha(.11f));
    for (int i=first;i<count && i<first+visible;++i)
    {
        const gfx::Rect row{x+22,kHeader+(i-first)*kRow,kWidth-44,kRow-8};
        const bool selected = i==focus_;
        if (selected)
        {
            list.gradient_rect_h(row,24,gfx::Color::rgb(0xffedef),gfx::Color::rgb(0xffcbd6));
            list.rounded_rect({row.x+10,row.cy()-15,5,30},2.5f,accent);
        }
        const auto &face = selected ? fonts.semibold : fonts.regular;
        const auto &label = entries_[static_cast<std::size_t>(i)].label;
        ui::text(list,face,face.font->fit(label,27,kWidth-112),x+54,row.cy()+9,27,
                 selected ? gfx::Color::rgb(0x201321) : gfx::Color::rgb(0xd9d8e6));
    }
    list.pop_opacity();
}

} // namespace hui::app
