// youtube-tv - A YouTube channel, laid out as SmartTube does it.
// Copyright (C) 2026 SponsorBlock for PS5 contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/channel_screen.hpp"

#include "app/screens.hpp"
#include "app/loading.hpp"
#include "app/theme.hpp"
#include "app/thumbs.hpp"
#include "yt/service.hpp"

#include <memory>

namespace hui::app
{

ChannelScreen::ChannelScreen(Context &context) : context_(context)
{
    rows_.set_bounds({kContentX, 330.0f, kContentW, 720.0f});
}

void ChannelScreen::enter()
{
    if (!context_.pending_channel.channel_id.empty())
    {
        channel_id_ = context_.pending_channel.channel_id;
        context_.pending_channel = {};
    }
    const yt::ChannelView view = context_.service.channel_view();
    if (!channel_id_.empty() &&
        (view.channel.channel_id != channel_id_ || view.state == yt::Load::failed))
        context_.service.request_channel(channel_id_);
    seen_revision_ = 0;
    seen_channel_revision_ = 0;
    rows_.set_items({}, context_);
}

void ChannelScreen::update(const InputFrame &input, float dt, ui::Feedback &feedback)
{
    clock_ += dt;
    if (input.is_pressed(Action::back))
    {
        context_.nav.leave_channel = true;
        return;
    }
    const std::uint64_t revision = context_.service.revision(yt::FeedKind::channel);
    if (revision != seen_revision_)
    {
        seen_revision_ = revision;
        rows_.set_items(context_.service.feed(yt::FeedKind::channel).items, context_);
    }
    rows_.set_active(true);
    if (rows_.handle(input, feedback) && rows_.has_activation())
    {
        // A video plays, a playlist opens its page, a channel opens here.
        context_.nav.open_video = true;
        context_.nav.video_id = rows_.activated();
        rows_.clear_activation();
    }
    rows_.update(dt, context_);
}

void ChannelScreen::draw(const Context &context, Frame &frame) const
{
    ui::Canvas canvas{frame.scene, context.fonts, frame.glass_texture, clock_};
    gfx::DrawList &list = canvas.list;
    const yt::ChannelView view = context.service.channel_view();
    // The header: SmartTube's channel picture, name and subscriber count.
    const float x = kContentX;
    const gfx::Rect cover{0,-24,1920,336};
    const auto &url=view.channel.banner_url;
    const auto art=url.empty()?0u:context.thumbs.texture(url);
    const auto base=gfx::Color::rgb(context.settings.color_scheme==4 ? 0 : 0x101624);
    list.gradient_rect_h(cover,0,base,gfx::Color::rgb(context.settings.color_scheme==5?0x224374:0x52253c));
    if(art)
    {
        const float aspect=context.thumbs.aspect(url), ratio=cover.w/cover.h;
        if(aspect>0)
        {
            const float u=std::min(1.f,ratio/aspect),v=std::min(1.f,aspect/ratio);
            list.image(art,cover,{(1-u)/2,(1-v)/2,u,v},gfx::Color::rgb(0xffffff),0);
            list.gradient_rect_h(cover,0,base,base.with_alpha(.16f));
        }
    }
    list.gradient_rect({0,160,1920,152},0,base.with_alpha(0),base);
    ui::text(list,context.fonts.semibold,"CHANNEL",x,246,21,gfx::Color::rgb(0xff9aa9));
    const float avatar = 120.0f;
    const std::uint32_t texture = view.channel.thumbnail_url.empty()
                                      ? 0u
                                      : context.thumbs.texture(view.channel.thumbnail_url);
    const std::string name = view.channel.name.empty() ? std::string("Channel") : view.channel.name;
    const auto center = x + avatar*.5f;
    if (texture != 0)
        list.image(texture, {x,70,avatar,avatar},gfx::kFullUv,gfx::Color::rgb(0xffffff),avatar*.5f);
    else
    {
        list.circle(center,130,avatar*.5f,gfx::Color::rgb(0x67304b));
        const auto end = name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
        if (end != 0)
            ui::text(list,context.fonts.display,name.substr(0,1),center,148,52,
                     gfx::Color::rgb(0xffd5dd),gfx::Align::center);
        else
        {
            list.circle(center,114,15,gfx::Color::rgb(0xffd5dd));
            list.rounded_rect({center-28,137,56,22},11,gfx::Color::rgb(0xffd5dd));
        }
    }
    if (context.fonts.semibold.font != nullptr)
        ui::text(list, context.fonts.semibold,
                 context.fonts.semibold.font->fit(name, 50.0f, kContentW - avatar - 420.0f),
                 x + avatar + 32.0f, 128.0f, 50.0f, gfx::Color::rgb(0xffffff));
    if (!view.channel.subscribers.empty())
        ui::text(list, context.fonts.regular, view.channel.subscribers, x + avatar + 32.0f, 172.0f,
                 28.0f, gfx::Color::rgb(0xaaaaaa));

    const yt::FeedBrief brief = context.service.feed_brief(yt::FeedKind::channel);
    if (brief.empty)
    {
        if(view.state==yt::Load::loading || view.state==yt::Load::idle)
        {
            loading_cards(canvas,{kContentX,330,kContentW,720},context.settings.reduced_motion);
            return;
        }
        const bool failed = view.state == yt::Load::failed;
        ui::text(list, context.fonts.regular,
                 failed ? (view.error.empty() ? std::string("This channel didn't load")
                                              : "This channel didn't load: " + view.error)
                        : std::string("No public videos to show yet"),
                 kContentX + kContentW * 0.5f, 480.0f, 30.0f, gfx::Color::rgb(0xaaaaaa),
                 gfx::Align::center);
        return;
    }
    rows_.draw(canvas);
}

std::unique_ptr<Screen> make_channel_screen(Context &context)
{
    return std::make_unique<ChannelScreen>(context);
}

} // namespace hui::app
