// youtube-tv - The Glow layout: the focused video behind a large header.
// Copyright (C) 2026 SponsorBlock for PS5 contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/glow.hpp"

#include "app/feed_view.hpp"
#include "app/theme.hpp"
#include "app/icons.hpp"

#include <algorithm>

namespace hui::app
{

namespace
{

// The page under everything: a deep blue-black, like the night the picture
// glows out of.
const gfx::Color kPage = gfx::Color::rgb(0x0c0c14);
const gfx::Color kAccent = gfx::Color::rgb(0xff6176);
const gfx::Color kTitle = gfx::Color::rgb(0xffffff);
const gfx::Color kMeta = gfx::Color::rgb(0xc0c0c0);
constexpr float kRestS = 0.13f;   // the focus rests this long before the picture follows
constexpr float kFadePerS = 4.5f; // the pictures cross-fade in ~0.3 s
constexpr float kPictureAlpha = 0.90f;

float approach(float value, float target, float step)
{
    return value < target ? std::min(target, value + step) : std::max(target, value - step);
}

} // namespace

void style_cards(ui::CardLook &card, const Settings &settings)
{
    card.title_lines = settings.title_lines;
    if (glow_layout(settings))
    {
        // Rounded pictures, a white ring on the focused one, the words on the
        // page under them.
        card.info_box = false;
        card.ring = true;
        card.focus_scale = 1.035f;
        card.lift = 3.0f;
        card.shadow = true;
        card.radius = settings.rounded_cards ? 28.f : 0.f;
        card.title_lines = std::max(2, settings.title_lines);
    }
    else
    {
        // SmartTube's cards: the words in a box that lights up with the focus.
        card.info_box = true;
        card.ring = false;
        card.focus_scale = 1.1f;
        card.lift = 6.0f;
        card.shadow = true;
        card.radius = settings.rounded_cards ? 24.0f : 0.0f;
    }
    if (settings.reduced_motion) { card.lift = 0; card.focus_scale = 1.f; }
}

std::string GlowBackdrop::picture_url(const std::string &video_id)
{
    // The 1280x720 still: sharp enough to fill the screen behind the fades.
    return "https://i.ytimg.com/vi/" + video_id + "/hq720.jpg";
}

void GlowBackdrop::clear()
{
    current_ = Layer{};
    previous_ = Layer{};
    tone_ = kPage;
    pending_id_.clear();
    focus_key_.clear();
    enter_s_ = 0.0f;
    has_item_ = false;
    hero_alpha_ = 0.0f;
}

void GlowBackdrop::update(const yt::FeedItem *focused, ThumbCache &thumbs, float dt, bool reduced)
{
    const std::string id =
        focused != nullptr && focused->video_id.size() == 11 ? focused->video_id : std::string();
    if (id != pending_id_)
    {
        pending_id_ = id;
        rest_s_ = 0.0f;
    }
    rest_s_ += dt;

    // The header follows the focus at once; only the picture waits.
    has_item_ = focused != nullptr;
    if (focused != nullptr)
    {
        if (focus_key_ != focused->video_id)
        {
            focus_key_ = focused->video_id;
            enter_s_ = 0.0f;
        }
        enter_s_ = std::min(0.22f,enter_s_ + std::max(0.0f,dt));
        live_ = focused->live;
        collection_ = focused->is_channel() || focused->is_playlist();
        duration_ = live_ ? "" : format_duration(focused->length_s);
        progress_ = focused->live ? 0.0f : std::clamp(focused->watched, 0.0f, 1.0f);
        title_ = focused->title;
        meta_ = focused->author;
        if (!focused->detail.empty())
            meta_ += (meta_.empty() ? "" : "  \xE2\x80\xA2  ") + focused->detail;
        if (!focused->quality.empty())
            meta_ += (meta_.empty() ? "" : "   ·   ") + focused->quality;
        if (focused->live)
            label_ = "LIVE NOW";
        else if (focused->watched >= 0.03f && focused->watched <= 0.95f)
            label_ = "CONTINUE WATCHING";
        else
            label_ = ui::upper(focused->shelf);
    }
    if (reduced) enter_s_ = .22f;
    hero_alpha_ = approach(hero_alpha_, has_item_ ? 1.0f : 0.0f, dt * kFadePerS);

    if (pending_id_.empty())
    {
        if (current_.texture) previous_ = current_;
        current_ = Layer{};
    }
    if (!pending_id_.empty() && pending_id_ != current_.video_id && rest_s_ >= kRestS)
    {
        if (current_.texture != 0) previous_ = current_;
        current_ = Layer{};
        current_.video_id = pending_id_;
        current_.large_url = picture_url(pending_id_);
        current_.small_url = "https://i.ytimg.com/vi/" + pending_id_ + "/mqdefault.jpg";
    }
    // Every frame: the cache keeps a texture alive while it is asked for.
    for (Layer *layer : {&current_, &previous_})
    {
        if (layer->video_id.empty())
            continue;
        auto texture = thumbs.texture(layer->large_url);
        const bool full = texture != 0;
        if (!full) texture = thumbs.texture(layer->small_url);
        if (texture != layer->texture)
        {
            const auto &url=full ? layer->large_url : layer->small_url;
            layer->tint = thumbs.tint(url);
            layer->wash = thumbs.wash(url);
        }
        layer->texture = texture;
    }
    current_.alpha = approach(current_.alpha, current_.texture != 0 ? 1.0f : 0.0f, dt * kFadePerS);
    if (current_.texture || pending_id_.empty() || rest_s_ > 1.2f)
        previous_.alpha = approach(previous_.alpha, 0.0f, dt * kFadePerS);
    if (reduced)
    {
        hero_alpha_ = has_item_ ? 1.f : 0.f;
        current_.alpha = current_.texture ? 1.f : 0.f;
        previous_.alpha = 0.f;
    }
    const unsigned tint = current_.texture ? current_.tint : previous_.tint;
    const auto target = tint ? gfx::mix(kPage,gfx::Color::rgb(tint),.21f) : kPage;
    tone_ = gfx::mix(tone_,target,reduced ? 1.f : std::clamp(dt*9.f,0.f,1.f));
    if (previous_.alpha <= 0.0f)
        previous_ = Layer{};
}

void GlowBackdrop::draw_backdrop(gfx::DrawList &list,int scheme,bool home) const
{
    const auto base = scheme==4 ? gfx::Color::rgb(0) : scheme==5 ? gfx::Color::rgb(0x070e20) : kPage;
    const auto tint = scheme==4 ? base : scheme==5 ? gfx::mix(base,tone_,.25f) : tone_;
    const gfx::Rect screen{0.0f, 0.0f, gfx::kVirtualWidth, gfx::kVirtualHeight};
    list.rounded_rect({0,686,screen.w,screen.h-686}, 0.0f, base);
    list.rounded_rect({0.f,0.f,1920.f,686.f},0.f,tint);
    // Keep the text side dark. Artwork is fixed while the sidebar opens.
    const gfx::Rect cover=home ? gfx::Rect{384,-108,1536,864} : gfx::Rect{512.0f,-57.0f,1408.0f,792.0f};
    const auto fallback = icon_texture("cinema");
    if (fallback && scheme<4)
        list.image(fallback,cover,gfx::kFullUv,kTitle.with_alpha(0.82f),0.0f);
    for (const Layer *layer : {&previous_, &current_})
    {
        if (layer->texture != 0 && layer->alpha > 0.0f)
        {
            const float zoom=home ? 1.f+.035f*(1.f-layer->alpha) : 1.f;
            list.push_transform(zoom,cover.cx(),cover.cy(),0,0);
            list.image(layer->texture, cover, gfx::kFullUv,
                       gfx::Color::rgb(0xffffff, layer->alpha * kPictureAlpha), 0.0f);
            list.pop_transform();
        }
    }
    if(home)
    {
        list.gradient_rect_h({355,0,1040,686},0,tint,tint.with_alpha(0));
        list.gradient_rect({0,210,1920,226},0,base.with_alpha(0),base);
        list.rounded_rect({0,436,1920,644},0,base);
        if(scheme!=4)
        {
            for(int i=0;i<5;++i)
            {
                auto stop=[&](int j){
                    auto color=gfx::mix(base,gfx::Color::rgb(j<3 ? 0x285460 : 0x58273e),.44f);
                    for(auto layer : {&previous_,&current_})
                        if(layer->texture && layer->alpha>0)
                            color=gfx::mix(color,gfx::Color::rgb(layer->wash[j]),.70f*layer->alpha);
                    return color.with_alpha(.46f);
                };
                list.gradient_rect_h({384.f*i,436,384,644},0,stop(i),stop(i+1));
            }
            list.gradient_rect({0,436,1920,130},0,base,base.with_alpha(0));
            list.gradient_rect({0,790,1920,290},0,base.with_alpha(0),base);
        }
        list.gradient_rect({355,0,1565,170},0,tint.with_alpha(.74f),tint.with_alpha(0));
        return;
    }
    list.gradient_rect_h({512.0f,0.0f,890.0f,686.0f},0.0f,tint,tint.with_alpha(0.0f));
    list.gradient_rect({0.0f,215.0f,1920.0f,520.0f},0.0f,base.with_alpha(0.0f),base);
    list.gradient_rect({512.0f,0.0f,1408.0f,190.0f},0.0f,tint.with_alpha(0.85f),tint.with_alpha(0.0f));
}

void GlowBackdrop::draw_hero(gfx::DrawList &list, const ui::Fonts &fonts, bool home, bool swap, float hold) const
{
    if (!has_item_ || hero_alpha_ <= 0.0f || !fonts.display.font || !fonts.semibold.font || !fonts.regular.font)
        return;
    const float t = 1.0f - enter_s_/0.22f;
    const float ease = t*t*t;
    const float x = kContentX;
    list.push_opacity(hero_alpha_ * (1.0f - 0.28f*ease));
    list.push_transform(1.0f,0.0f,0.0f,0.0f,12.0f*ease);
    float right = x;
    if (!label_.empty())
    {
        list.rounded_rect({x,102,7,20},3,kAccent);
        const auto label = fonts.semibold.font->fit(label_,22,540);
        ui::text(list,fonts.semibold,label,x+20,120,22,live_ ? kTitle : kAccent);
        right += 46+fonts.semibold.measure(label,22);
    }
    if (!duration_.empty())
    {
        const float w = fonts.semibold.measure(duration_,20)+28;
        list.rounded_rect({right,94,w,36},10,gfx::Color::rgb(0x303034));
        ui::text(list,fonts.semibold,duration_,right+w/2,119,20,kTitle,gfx::Align::center);
    }
    const float y = ui::paragraph(list,fonts.display,title_,x,187,home ? 56.f : 50.f,940,home ? 62.f : 58.f,kTitle,2);
    if (!meta_.empty())
        ui::text(list,fonts.regular,fonts.regular.font->fit(meta_,24,920),x,y+8,24,kMeta);
    list.pop_transform();
    list.push_transform(1.f,0.f,0.f,0.f,home ? -34.f : -48.f);
    if (home)
    {
        const char *action = collection_ ? "Open" : live_ ? "Watch live" : "Play";
        list.gradient_rect_h({x,375,185,62},31,kTitle,gfx::Color::rgb(0xffe6ec));
        const auto dark = gfx::Color::rgb(0x101010);
        if (swap) list.ring(x+36,406,11,3,dark);
        else
        {
            list.line(x+28,398,x+44,414,3,dark);
            list.line(x+44,398,x+28,414,3,dark);
        }
        ui::text(list,fonts.semibold,action,x+106,415,24,dark,gfx::Align::center);
        list.rounded_rect({x+200,375,196,62},31,gfx::Color::rgb(0x292938));
        list.rounded_rect({x+226,396,20,20},3,kTitle);
        list.rounded_rect({x+229,399,14,14},1,gfx::Color::rgb(0x292938));
        ui::text(list,fonts.semibold,"More",x+265,415,24,kTitle);
        for (int i=0;i<3;i++) list.circle(x+351+i*9,406,2.7f,kTitle);
        if (hold>0.0f)
            list.rounded_rect({x+228,429,140*std::clamp(hold,0.0f,1.0f),4},2,kAccent);
    }
    if (progress_ >= 0.03f && progress_ <= 0.95f)
    {
        const float left = x+434;
        list.rounded_rect({left,403,220,6},3,gfx::Color::rgb(0x555555));
        list.rounded_rect({left,403,220*progress_,6},3,kAccent);
        ui::text(list,fonts.semibold,std::to_string(static_cast<int>(progress_*100))+"% watched",
                 left+239,413,21,kTitle);
    }
    list.pop_transform();
    list.pop_opacity();
}
} // namespace hui::app
