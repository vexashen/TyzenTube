// youtube-tv - Home: what YouTube recommends, as a grid.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The grid is drawn from the copies the service publishes: the screen keeps
// its own item list and only touches the service when the revision changed.

#include "app/loading.hpp"
#include "app/home_screen.hpp"

#include <algorithm>
#include "yt/log.hpp"

#include "app/glow.hpp"
#include "app/screens.hpp"
#include "app/guest_resume.hpp"
#include "app/theme.hpp"
#include "yt/service.hpp"

namespace hui::app
{
namespace
{

const TourStep kTour[] = {
    {1.4f, 0, Direction::none, "start", 0, 0, 0, 0, 0},
    {.25f,0,Direction::up,nullptr},
    {.35f,0,Direction::right,nullptr},
    {.45f,0,Direction::none,"shortcuts"},
    {.25f,0,Direction::left,nullptr},
    {.3f,action_bit(Action::confirm),Direction::none,nullptr},
    // Rows: right along "Recommended", down to "Trending".
    {0.6f, 0, Direction::right, nullptr, 0, 0, 0, 0, 0},
    {0.9f, 0, Direction::down, nullptr, 0, 0, 0, 0, 0},
    {1.0f, 0, Direction::none, "rows", 0, 0, 0, 0, 0},
    // Square on a card: the card menu (holding Cross opens the same one).
    {0.4f, action_bit(Action::west), Direction::none, nullptr, 0, 0, 0, 0, 0},
    {0.8f, action_bit(Action::back), Direction::none, "menu", 0, 0, 0, 0, 0},
    // Left twice: back to the first card, then out into the rail.
    {0.6f, 0, Direction::left, nullptr, 0, 0, 0, 0, 0},
    {0.6f, 0, Direction::left, nullptr, 0, 0, 0, 0, 0},
    {1.0f, 0, Direction::none, "rail", 0, 0, 0, 0, 0},
    {.2f, 0, Direction::down, nullptr, 0, 0, 0, 0, 0},
    {.12f, action_bit(Action::page_next), Direction::none, nullptr, 0, 0, 0, 0, 0},
    {.4f, 0, Direction::none, "reorder", 0, 0, 0, 0, 0},
};

// The empty state names the cause: "signed out" and "nothing recommended"
// are different states and must not read the same. Signed out YouTube
// answers an empty home feed from most networks; the app says why instead of
// showing nothing.
const char *kSignedOutEmpty = "Sign in to see your Home feed - or use Search";
const char *kSignedInEmpty = "No feed available - use Search";

} // namespace

HomeScreen::HomeScreen(Context &context) : context_(context)
{
    feed_.grid().set_bounds({kContentX, 150.0f, kContentW, 860.0f});
    rows_.set_bounds({kContentX, 140.0f, kContentW, 880.0f});
    feed_.set_active(true);
    seen_revision_ = context_.service.revision(yt::FeedKind::home);
    refresh_from_service();
}

void HomeScreen::enter()
{
    quick_=leave_=false;
    feed_.enter();
    feed_.set_active(true);
    // Guest resume progress is local. Signed-in feeds already have revision counters.
    const bool signed_in = context_.service.signed_in();
    if (personal_seen_!=context_.personal_revision || order_seen_!=context_.settings.home_order || !signed_in || (!use_rows_ && feed_.items().empty()) ||
        context_.service.revision(yt::FeedKind::home) != seen_revision_ ||
        context_.service.revision(yt::FeedKind::history) != seen_history_ ||
        context_.service.revision(yt::FeedKind::subscriptions) != seen_subscriptions_)
        refresh_from_service();
    // The rows from the account: asked for on each visit, so "Continue
    // watching" and the subscriptions stay current.
    if (context_.service.signed_in())
    {
        context_.service.request_history();
        if (context_.service.feed_brief(yt::FeedKind::subscriptions).state == yt::Load::idle)
            context_.service.request_subscriptions();
        extras_requested_ = true;
    }
}

void HomeScreen::refresh_from_service()
{
    const yt::FeedView view = context_.service.feed(yt::FeedKind::home);
    const bool was_rows = use_rows_;

    // SmartTube's Home is rows: Home's own shelves (or one "Recommended"),
    // then "Continue watching" (history, started but not finished) and the
    // newest from the subscriptions.
    std::vector<yt::FeedItem> rows = view.items;
    std::string shelf="Recommended";
    for (yt::FeedItem &item : rows)
    {
        if(item.shelf.empty())item.shelf=shelf;
        else shelf=item.shelf;
    }
    if (context_.service.signed_in())
    {
        std::size_t added = 0;
        for (yt::FeedItem item : context_.service.feed(yt::FeedKind::history).items)
        {
            if (added >= 32) break;
            if (item.video_id.empty() || item.is_channel() || context_.personal.excludes(item,context_.settings)) continue;
            if (std::any_of(rows.end()-added,rows.end(),[&](const auto &v){return v.video_id==item.video_id;})) continue;
            if (item.watched < 0.03f || item.watched > 0.95f)
                continue;
            item.shelf = "Continue watching";
            rows.push_back(std::move(item));
            ++added;
        }
        added = 0;
        for (yt::FeedItem item : context_.service.feed(yt::FeedKind::subscriptions).items)
        {
            if (added >= 30)
                break;
            item.shelf = "Subscriptions";
            rows.push_back(std::move(item));
            ++added;
        }
    }
    else if (!context_.service.has_token() && context_.settings.resume)
    {
        guest_resume(rows, [&](const std::string &id) { return context_.resume.position(id); });
    }
    personal_seen_=context_.personal_revision;
    auto hide=[&](const auto &item){return context_.personal.excludes(item,context_.settings);};
    std::erase_if(rows,hide);
    order_seen_=context_.settings.home_order;
    if(order_seen_==1 || order_seen_==2)
        std::stable_partition(rows.begin(),rows.end(),[this](const auto &v){
            return v.shelf==(order_seen_==1 ? "Continue watching" : "Subscriptions");
        });
    use_rows_ = order_seen_!=3 && !rows.empty() && !view.items.empty() && RowsView::shelf_count(rows)>=1;
    if (use_rows_)
    {
        if (!feed_.items().empty()) feed_.set_items({}, context_);
        std::vector<yt::FeedItem> favorites;
        for (const auto &pin : context_.personal.favorites)
        {
            yt::FeedItem item;
            item.video_id=pin.channel_id;
            item.title=pin.name;
            item.thumbnail_url=pin.thumbnail_url;
            item.detail=pin.subscribers;
            item.shelf="Favorite channels";
            if (item.is_channel() && !hide(item)) favorites.push_back(item);
        }
        auto second=std::find_if(rows.begin(),rows.end(),[&](const auto &v){
            return !v.shelf.empty() && v.shelf!=rows.front().shelf;
        });
        rows.insert(second,favorites.begin(),favorites.end());
        rows_.set_items(rows, context_);
        const auto old=quick_ ? links_[pick_].label : std::string{};
        links_={{"For you",0}};
        int resume=rows_.find_row("Continue watching");
        if (resume>=0) links_.push_back({"Continue",resume});
        else links_.push_back({"History",-1,kHistoryScreen});
        int fav=rows_.find_row("Favorite channels");
        if (fav>=0) links_.push_back({"Favorites",fav});
        links_.push_back({"Subscriptions",-1,kSubscriptionsScreen});
        links_.push_back({"Live",-1,kLiveScreen});
        links_.push_back({"Music",-1,kMusicScreen});
        if (!context_.personal.searches.empty())
        {
            const auto &q=context_.personal.searches.front();
            links_.push_back({"Find   "+q,-1,kSearchScreen,q});
        }
        else links_.push_back({"Gaming",-1,kGamingScreen});
        pick_=0;
        for(int i=0;i<int(links_.size());++i)
            if(links_[i].label==old) pick_=i;
    }
    else
    {
        quick_=false;
        if (was_rows) rows_.set_items({}, context_);
        auto grid=view.items;
        shelf="Recommended";
        for(auto &item:grid){
            if(item.shelf.empty())item.shelf=shelf;
            else shelf=item.shelf;
        }
        std::erase_if(grid,hide);
        feed_.set_items(grid, context_);
    }
    if (context_.service.signed_in())
    {
        feed_.set_empty_text(kSignedInEmpty);
        feed_.set_state(view.state, view.error);
    }
    else if (context_.service.has_token())
    {
        // The saved account is still signing in: Home is on its way, not
        // missing.
        feed_.set_empty_text(kSignedInEmpty);
        feed_.set_state(view.items.empty() ? yt::Load::loading : yt::Load::ready, {});
    }
    else
    {
        // Not signed in: there is no feed to load or to fail - the empty
        // text names the missing account, never "no feed".
        feed_.set_empty_text(kSignedOutEmpty);
        feed_.set_state(yt::Load::idle, {});
    }
    if(!view.items.empty() && !use_rows_ && feed_.items().empty())
        feed_.set_empty_text("Home is filtered. Restore shelves in Settings > User interface.");
    more_requested_ = false;
}

void HomeScreen::update(const InputFrame &input, float dt, ui::Feedback &feedback)
{
    leave_=false;
    clock_ += dt;
    {
        // Settings > User interface > Layout: Glow puts the content under its
        // header (the focused video's title).
        const float top = content_top(context_.settings, 150.0f);
        if (feed_.grid().bounds().y != top)
        {
            feed_.grid().set_bounds({kContentX, top, kContentW, 1010.0f - top});
        }
        const float rows_top=full_ && glow_layout(context_.settings) ? 536.f : content_top(context_.settings,140.f);
        if (last_top_!=rows_top)
        {
            last_top_=rows_top;
            rows_.set_bounds({kContentX, rows_top, kContentW, 1020.0f - rows_top});
        }
    }
    // Triangle loads Home again: fresh recommendations, history and
    // subscriptions rows.
    if (input.is_pressed(Action::north))
    {
        context_.service.request_home(true);
        if (context_.service.signed_in())
        {
            context_.service.request_history();
            context_.service.request_subscriptions(true);
        }
        context_.toasts.push(ui::StatusKind::info, "Refreshing Home", {}, 1.5f);
        feedback.play(audio::Cue::select);
    }
    // The account can arrive after Home opened (the saved token loads in the
    // background): ask for its rows then.
    if (!extras_requested_ && context_.service.signed_in())
    {
        extras_requested_ = true;
        context_.service.request_history();
        context_.service.request_subscriptions();
    }
    const std::uint64_t revision = context_.service.revision(yt::FeedKind::home);
    const std::uint64_t subscriptions = context_.service.revision(yt::FeedKind::subscriptions);
    const std::uint64_t history = context_.service.revision(yt::FeedKind::history);
    // Feeds arrive in bursts (Home's extra pages, history, subscriptions):
    // the rows are rebuilt at most twice a second, not once per answer.
    refresh_wait_ = std::max(0.0f, refresh_wait_ - dt);
    const bool changed = order_seen_!=context_.settings.home_order || revision != seen_revision_ || subscriptions != seen_subscriptions_ ||
                         history != seen_history_;
    // Rows already on screen (the saved Home at boot) stay until every feed
    // of the burst is in, then change once - not once per answer. Up to 8 s.
    const bool showing = use_rows_ || !feed_.items().empty();
    if(personal_seen_!=context_.personal_revision) refresh_from_service();
    else if (changed && showing && context_.service.feeds_settling() && settle_s_ < 8.0f)
        settle_s_ += dt;
    else if (changed && (refresh_wait_ <= 0.0f || !showing || settle_s_ > 0.0f))
    {
        settle_s_ = 0.0f;
        seen_revision_ = revision;
        seen_subscriptions_ = subscriptions;
        seen_history_ = history;
        refresh_from_service();
        refresh_wait_ = 0.5f;
    }

    const std::size_t before = feed_.items().size();
    const yt::FeedBrief view = context_.service.feed_brief(yt::FeedKind::home);
    if (use_rows_)
    {
        if (!glow_layout(context_.settings)) quick_=false;
        if (quick_ || (full_ && glow_layout(context_.settings) && rows_.active_row()==0 && input.nav==Direction::up))
        {
            if (!quick_) { quick_=true; pick_=0; }
            else if (input.is_pressed(Action::back) || input.nav==Direction::down) quick_=false;
            else if (input.nav==Direction::left && !pick_) { leave_=true; quick_=false; }
            else if (input.nav==Direction::left) --pick_;
            else if (input.nav==Direction::right) pick_=std::min(pick_+1,int(links_.size())-1);
            else if (input.is_pressed(Action::confirm))
            {
                const auto &link=links_[pick_];
                if(link.row>=0) rows_.jump(link.row);
                else
                {
                    context_.nav.go_to=true;
                    context_.nav.screen_index=link.tab;
                    context_.nav.home_search=link.query;
                }
                quick_=false;
            }
            if(input.nav!=Direction::none) feedback.play(audio::Cue::focus);
            rows_.set_active(!quick_);
            rows_.update(dt,context_);
            return;
        }
        rows_.set_active(true);
        if (rows_.handle(input, feedback) && rows_.has_activation())
        {
            context_.nav.open_video = true;
            context_.nav.video_id = rows_.activated();
            rows_.clear_activation();
        }
        // Near the end of a row: more of it (SmartTube's long rows), once
        // per row length.
        {
            std::size_t count = 0;
            const std::string row = rows_.row_near_end(6, &count);
            const std::string key = row + "#" + std::to_string(count);
            if (!row.empty() && key != row_more_key_)
            {
                row_more_key_ = key;
                context_.service.request_shelf_more(yt::FeedKind::home, row);
            }
        }
        if (!more_requested_ && view.more && rows_.near_end())
        {
            more_requested_ = true;
            context_.service.request_more(yt::FeedKind::home);
        }
        rows_.update(dt, context_);
        return;
    }
    feed_.set_active(true);
    if (feed_.handle(input, feedback, context_) && feed_.has_activation())
    {
        context_.nav.open_video = true;
        context_.nav.video_id = feed_.activated().video_id;
        feed_.clear_activation();
    }
    if (feed_.items().size() != before)
        more_requested_ = false;

    if (!more_requested_ && view.more && feed_.at_last_row())
    {
        more_requested_ = true;
        context_.service.request_more(yt::FeedKind::home);
    }

    feed_.update(dt, context_);
}

void HomeScreen::draw(const Context &context, Frame &frame) const
{
    ui::Canvas canvas{frame.scene, context.fonts, frame.glass_texture, clock_};
    const yt::FeedBrief view = context.service.feed_brief(yt::FeedKind::home);
    // Placeholder cards while Home is on its way: loading, or not asked yet
    // for an account that is still signing in.
    const bool waiting =
        view.empty && (view.state == yt::Load::loading ||
                       (view.state == yt::Load::idle && context.service.has_token()));
    if (waiting)
    {
        loading_cards(canvas,{kContentX,170,kContentW,760},context.settings.reduced_motion);
        return;
    }
    if (use_rows_ && full_ && glow_layout(context.settings) && context.fonts.semibold.font)
    {
        auto &list=frame.scene;
        const auto &font=context.fonts.semibold;
        // Keep the bar stationary as focus moves between cards and shortcuts.
        constexpr float inset=28.f, radius=4.f, gap=14.f, spacing=8.f;
        constexpr float marker=2*radius+gap;
        const auto pill_width=[&](const auto &link) {
            return std::min(190.f,font.measure(link.label,24))+
                   (link.row>=0 ? 2*inset+marker : 68.f);
        };
        float width=0;
        for(const auto &link:links_) width+=pill_width(link)+spacing;
        float x=kContentX+(kContentW-width)/2;
        list.rounded_rect({x-8,426,width+16,78},39,gfx::Color::rgb(0x090914,.78f));
        for(int i=0;i<int(links_.size());++i)
        {
            const auto &link=links_[i];
            const float w=pill_width(link);
            bool selected=quick_ && i==pick_;
            bool current=!quick_ && link.row==rows_.active_row();
            if(selected || current)
                list.rounded_rect({x,434,w,62},31,gfx::Color::rgb(selected ? 0xfff5f7 : 0x452331));
            if(current) list.circle(x+inset+radius,465,radius,gfx::Color::rgb(0xff5175));
            ui::text(list,font,font.font->fit(link.label,24,190),x+w/2+(current ? marker/2 : 0.f),473,24,
                     gfx::Color::rgb(selected ? 0x15141d : 0xfaf8ff),gfx::Align::center);
            x+=w+spacing;
        }
    }
    if (use_rows_)
        rows_.draw(canvas);
    else
        feed_.draw(canvas, context);

    // Settings > Developer > Show log on screen: what the network did, when
    // Home has nothing to show.
    if (context.settings.dev_log && view.empty && view.state != yt::Load::loading)
    {
        std::string lines[8];
        const std::size_t count = yt::log::recent(lines, 8);
        float y = 1000.0f - static_cast<float>(count) * 24.0f;
        for (std::size_t i = 0; i < count; ++i)
        {
            std::string shown = lines[i];
            if (shown.size() > 110)
                shown.resize(110);
            ui::text(canvas.list, context.fonts.mono, shown, kContentX, y, 18.0f,
                     gfx::Color::rgb(0x8a8a8a));
            y += 24.0f;
        }
    }
}

std::span<const TourStep> HomeScreen::tour() const
{
    return kTour;
}

std::unique_ptr<Screen> make_home_screen(Context &context)
{
    return std::make_unique<HomeScreen>(context);
}

} // namespace hui::app
