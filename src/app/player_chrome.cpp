// youtube-tv - The player's controls in SmartTube's layout.
// Copyright (C) 2026 SponsorBlock for PS5 contributors
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/player_chrome.hpp"

#include "core/i18n.hpp"

#include "core/settings.hpp"

#include "app/icons.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

namespace hui::app
{
namespace
{

// SmartTube's player overlay, measured off its 1080p layout.
constexpr float kLeft = 112.0f;
constexpr float kRight = 1808.0f;
constexpr float kTitleY = 581.0f;
constexpr float kSubtitleY = 633.0f;
constexpr float kTopRowY = 762.0f;
constexpr float kTrackY = 850.0f;
constexpr float kBottomRowY = 936.0f;
constexpr float kButtonRadius = 38.0f; // the grey circle behind the focused icon
constexpr float kButtonPitch = 112.0f;
constexpr float kQuarter = 1.5707963f;

const gfx::Color kInk = gfx::Color::rgb(0xffffff);
const gfx::Color kMuted = gfx::Color::rgb(0xc8c8c8);
const gfx::Color kRed = gfx::Color::rgb(0xff6981);
const gfx::Color kDark = gfx::Color::rgb(0x111111);

std::string clock_text(double seconds)
{
    if (!(seconds > 0.0))
        seconds = 0.0;
    const int total = static_cast<int>(seconds);
    char text[32];
    if (total >= 3600)
        std::snprintf(text, sizeof(text), "%d:%02d:%02d", total / 3600, (total % 3600) / 60,
                      total % 60);
    else
        std::snprintf(text, sizeof(text), "%d:%02d", total / 60, total % 60);
    return text;
}

float approach(float value, float target, float rate, float dt)
{
    const float k = 1.0f - std::exp(-rate * dt);
    return value + (target - value) * k;
}

void triangle(gfx::DrawList &list, float cx, float cy, float size, float dir, gfx::Color c)
{
    list.triangle({cx - size * 0.5f, cy - size * 0.5f, size, size}, c, 0.0f, kQuarter * dir);
}

} // namespace

void PlayerChrome::set_times(double position, double duration, double buffered)
{
    position_ = position;
    duration_ = duration;
    buffered_ = buffered;
}

void PlayerChrome::set_playing(bool playing)
{
    if (playing_ && !playing)
        show(); // a pause, from anywhere, brings the controls up
    playing_ = playing;
}

void PlayerChrome::set_ranges(std::vector<ui::MediaRange> ranges)
{
    ranges_ = std::move(ranges);
}

void PlayerChrome::set_info(std::string title, std::string subtitle, std::string quality)
{
    title_ = std::move(title);
    subtitle_ = std::move(subtitle);
    quality_ = std::move(quality);
}

void PlayerChrome::set_has_next(bool has_next)
{
    has_next_ = has_next;
}

void PlayerChrome::set_segment(std::string label)
{
    segment_ = std::move(label);
    if (segment_.empty() && focus_ == Button::skip)
    {
        focus_ = Button::play;
        zone_ = Zone::top;
    }
}

void PlayerChrome::set_badges(bool captions_on, std::string speed, std::string quality,
                              bool audio_tracks)
{
    captions_on_ = captions_on;
    speed_label_ = std::move(speed);
    quality_label_ = std::move(quality);
    audio_tracks_ = audio_tracks;
    if (!audio_tracks_ && focus_ == Button::audio)
    {
        focus_ = Button::play;
        zone_ = Zone::top;
    }
}

void PlayerChrome::set_account(bool signed_in, bool liked, bool disliked, bool subscribed)
{
    signed_in_ = signed_in;
    liked_ = liked;
    disliked_ = disliked;
    subscribed_ = subscribed;
    if (!signed_in_ &&
        (focus_ == Button::like || focus_ == Button::dislike || focus_ == Button::subscribe))
    {
        focus_ = Button::play;
        zone_ = Zone::top;
    }
}

std::vector<PlayerChrome::Button> PlayerChrome::top_buttons() const
{
    std::vector<Button> out{Button::play, Button::restart};
    if (has_next_)
        out.push_back(Button::next);
    out.push_back(Button::rewind);
    out.push_back(Button::forward);
    out.push_back(Button::speed);
    out.push_back(Button::mode);
    if (!segment_.empty())
        out.push_back(Button::skip);
    return out;
}

std::vector<PlayerChrome::Button> PlayerChrome::bottom_buttons() const
{
    // In Settings::kPlayerButtonNames order; Settings > Player > Player
    // buttons hides any of them.
    const struct
    {
        Button button;
        bool available;
    } all[] = {{Button::quality, true},
               {Button::channel, has_channel_},
               {Button::like, signed_in_},
               {Button::dislike, signed_in_},
               {Button::subscribe, signed_in_},
               {Button::captions, true},
               {Button::save, signed_in_},
               {Button::audio, audio_tracks_},
               {Button::info, true},
               {Button::comments, true},
               {Button::sleep, true},
               {Button::dim, true},
               {Button::audio_only, true},
               {Button::lock, true},
               {Button::stats, true}};
    static_assert(sizeof(all) / sizeof(all[0]) == Settings::kPlayerButtonCount);
    std::vector<Button> out;
    for (int i = 0; i < Settings::kPlayerButtonCount; ++i)
        if (all[i].available && ((options_.hidden_buttons >> i) & 1) == 0)
            out.push_back(all[i].button);
    return out;
}

std::string PlayerChrome::tooltip(Button button) const
{
    switch (button)
    {
    case Button::restart:
        return "Previous";
    case Button::rewind:
        return "Back 10 seconds";
    case Button::play:
        return playing_ ? "Pause" : "Play";
    case Button::forward:
        return "Forward 10 seconds";
    case Button::next:
        return "Next";
    case Button::skip:
        return "Skip " + segment_;
    case Button::captions:
        return "Subtitles";
    case Button::speed:
        return "Playback speed (" + speed_label_ + ")";
    case Button::quality:
        return "Playback quality settings" +
               (quality_label_.empty() ? std::string() : " (" + quality_label_ + ")");
    case Button::audio:
        return "Audio track";
    case Button::like:
        return liked_ ? "Liked" : "Like";
    case Button::dislike:
        return disliked_ ? "Disliked" : "Dislike";
    case Button::subscribe:
        return subscribed_ ? "Unsubscribe" : "Subscribe";
    case Button::channel:
        return "Open channel";
    case Button::save:
        return "Add to playlist";
    case Button::info:
        return "Video info";
    case Button::chapters:
        return "Chapters";
    case Button::comments:
        return "Comments";
    case Button::sleep:
        return sleep_on_ ? "Sleep timer (on)" : "Sleep timer";
    case Button::dim:
        return "Screen dimming";
    case Button::stats:
        return stats_on_ ? "Hide stats for nerds" : "Stats for nerds";
    case Button::lock:
        return "Lock controls (hold Circle to unlock)";
    case Button::audio_only:
        return audio_only_ ? "Audio only (on)" : "Audio only";
    case Button::mode:
    {
        static const char *const kModes[] = {"Play next", "Repeat the video", "Pause at the end",
                                             "Close at the end", "Shuffle"};
        return std::string("Playback mode: ") + kModes[std::clamp(mode_, 0, 4)];
    }
    }
    return {};
}

bool PlayerChrome::lit(Button button) const
{
    return (button == Button::mode && mode_ == 4) || (button == Button::like && liked_) ||
           (button == Button::dislike && disliked_) ||
           (button == Button::subscribe && subscribed_) ||
           (button == Button::captions && captions_on_) || (button == Button::sleep && sleep_on_) ||
           (button == Button::stats && stats_on_) || (button == Button::audio_only && audio_only_);
}

void PlayerChrome::show()
{
    if (!shown_)
    {
        zone_ = Zone::top;
        focus_ = Button::play;
    }
    shown_ = true;
    idle_ = 0.0f;
}

void PlayerChrome::hide()
{
    shown_ = false;
    lifted_ = false;
    panel_ = Panel::none;
}

void PlayerChrome::wake()
{
    idle_ = 0.0f;
}

PlayerChrome::Command PlayerChrome::seek_by(double seconds)
{
    // Held (or pressed quickly again and again) the step grows, as in
    // SmartTube: x1, then x2, x4 and x8.
    seek_streak_ = seek_gap_ < 0.6f ? seek_streak_ + 1 : 0;
    seek_gap_ = 0.0f;
    const double factor = seek_streak_ < 4    ? 1.0
                          : seek_streak_ < 10 ? 2.0
                          : seek_streak_ < 18 ? 4.0
                                              : 8.0;
    const double from = seek_hold_ > 0.0f || seek_pending_ > 0.0f ? seek_target_ : position_;
    double target = from + seconds * factor;
    if (duration_ > 0.0)
        target = std::min(target, std::max(0.0, duration_ - 1.0));
    seek_target_ = std::max(0.0, target);
    seek_hold_ = 1.2f;
    // The bar moves now; the video follows once the presses stop.
    seek_pending_ = seek_streak_ == 0 ? 0.16f : 0.28f;
    return Command::none;
}

PlayerChrome::Command PlayerChrome::press(Button button)
{
    switch (button)
    {
    case Button::restart:
        seek_target_ = 0.0;
        seek_hold_ = 1.2f;
        return Command::restart;
    case Button::rewind:
        return seek_by(-options_.seek_step);
    case Button::play:
        return Command::toggle_pause;
    case Button::forward:
        return seek_by(options_.seek_step);
    case Button::next:
        return Command::next;
    case Button::skip:
        return Command::skip_segment;
    case Button::captions:
        return Command::open_captions;
    case Button::speed:
        return Command::open_speed;
    case Button::quality:
        return Command::open_quality;
    case Button::audio:
        return Command::open_audio;
    case Button::like:
        return Command::like;
    case Button::dislike:
        return Command::dislike;
    case Button::subscribe:
        return Command::subscribe;
    case Button::channel:
        return Command::channel;
    case Button::save:
        return Command::save;
    case Button::info:
        return Command::open_info;
    case Button::chapters:
        return Command::open_chapters;
    case Button::mode:
        return Command::cycle_mode;
    case Button::comments:
        return Command::open_comments;
    case Button::sleep:
        return Command::open_sleep;
    case Button::dim:
        return Command::open_dim;
    case Button::stats:
        return Command::toggle_stats;
    case Button::lock:
        return Command::lock_controls;
    case Button::audio_only:
        return Command::toggle_audio_only;
    }
    return Command::none;
}

void PlayerChrome::open_panel(Panel panel, std::string title, std::vector<std::string> options,
                              int selected)
{
    panel_ = panel;
    panel_title_ = std::move(title);
    panel_options_ = std::move(options);
    panel_selected_ = selected;
    panel_focus_ =
        selected >= 0 && selected < static_cast<int>(panel_options_.size()) ? selected : 0;
    picked_ = -1;
    show();
}

void PlayerChrome::set_panel_options(std::vector<std::string> options)
{
    panel_options_ = std::move(options);
    panel_focus_ =
        std::clamp(panel_focus_, 0, std::max(0, static_cast<int>(panel_options_.size()) - 1));
}

void PlayerChrome::close_panel()
{
    panel_ = Panel::none;
}

PlayerChrome::Command PlayerChrome::handle_panel(const InputFrame &input, ui::Feedback &feedback,
                                                 bool *consumed_back)
{
    const int count = static_cast<int>(panel_options_.size());
    if (input.is_pressed(Action::back) || input.nav == Direction::left)
    {
        if (consumed_back != nullptr)
            *consumed_back = input.is_pressed(Action::back);
        close_panel();
        feedback.play(audio::Cue::back);
        return Command::none;
    }
    if ((input.nav == Direction::up || input.nav == Direction::down) && count > 0)
    {
        const int step = input.nav == Direction::down ? 1 : -1;
        const int next = panel_focus_ + step;
        if (next >= 0 && next < count)
        {
            panel_focus_ = next;
            feedback.play(audio::Cue::focus);
        }
        else if (panel_ != Panel::info && panel_ != Panel::comments) // reading: no mistake
            feedback.play(audio::Cue::error);
        return Command::none;
    }
    if (input.is_pressed(Action::confirm) && count > 0)
    {
        picked_ = panel_focus_;
        panel_selected_ = panel_focus_;
        feedback.play(audio::Cue::select);
        return Command::pick; // the screen reads panel() and closes it
    }
    return Command::none;
}

PlayerChrome::Command PlayerChrome::handle(const InputFrame &input, ui::Feedback &feedback,
                                           bool *consumed_back)
{
    if (consumed_back != nullptr)
        *consumed_back = false;
    const bool any = input.nav != Direction::none || input.pressed != 0;
    if (!any)
        return Command::none;

    if (!shown_)
    {
        // Hidden: X pauses, Left/Right seek, Circle leaves (not ours), the rest
        // only bring the controls back.
        if (input.is_pressed(Action::back))
            return Command::none;
        if (input.is_pressed(Action::confirm))
        {
            // Settings > Player > OK button behavior.
            feedback.play(audio::Cue::select);
            if (options_.ok_behavior != 1)
                show();
            return options_.ok_behavior == 0 ? Command::none : Command::toggle_pause;
        }
        show();
        if (input.nav == Direction::left || input.nav == Direction::right)
        {
            zone_ = Zone::seek;
            feedback.play(audio::Cue::tick);
            return seek_by(input.nav == Direction::right ? options_.seek_step
                                                         : -options_.seek_step);
        }
        feedback.play(audio::Cue::open);
        return Command::none;
    }

    wake();
    if (panel_ != Panel::none)
        return handle_panel(input, feedback, consumed_back);
    if (input.is_pressed(Action::back))
    {
        if (consumed_back != nullptr)
            *consumed_back = true;
        hide();
        feedback.play(audio::Cue::back);
        return Command::none;
    }

    if (zone_ == Zone::seek)
    {
        if (input.nav == Direction::left || input.nav == Direction::right)
        {
            feedback.play(audio::Cue::tick);
            return seek_by(input.nav == Direction::right ? options_.seek_step
                                                         : -options_.seek_step);
        }
        if (input.nav == Direction::up || input.nav == Direction::down)
        {
            const bool down = input.nav == Direction::down;
            const std::vector<Button> row = down ? bottom_buttons() : top_buttons();
            if (down && row.empty())
                return Command::suggestions; // every lower button hidden
            zone_ = down ? Zone::bottom : Zone::top;
            focus_ = row.empty() ? Button::play : row.front();
            feedback.play(audio::Cue::focus);
            return Command::none;
        }
        if (input.is_pressed(Action::confirm))
        {
            feedback.play(audio::Cue::select);
            if (seek_pending_ > 0.0f)
            {
                seek_pending_ = 0.0f; // Cross: go there now
                seek_ready_ = true;
                return Command::none;
            }
            return Command::toggle_pause;
        }
        return Command::none;
    }

    const std::vector<Button> row = zone_ == Zone::top ? top_buttons() : bottom_buttons();
    std::size_t at = 0;
    for (std::size_t i = 0; i < row.size(); ++i)
    {
        if (row[i] == focus_)
            at = i;
    }
    if (input.nav == Direction::left || input.nav == Direction::right)
    {
        const bool right = input.nav == Direction::right;
        if ((right && at + 1 < row.size()) || (!right && at > 0))
        {
            focus_ = row[right ? at + 1 : at - 1];
            feedback.play(audio::Cue::focus);
        }
        else
            feedback.play(audio::Cue::error);
        return Command::none;
    }
    if (input.nav == Direction::up)
    {
        if (zone_ == Zone::bottom)
        {
            zone_ = Zone::seek;
            feedback.play(audio::Cue::focus);
        }
        else
        {
            // Up past the top row puts the controls away.
            hide();
            feedback.play(audio::Cue::back);
        }
        return Command::none;
    }
    if (input.nav == Direction::down)
    {
        if (zone_ == Zone::top)
        {
            zone_ = Zone::seek;
            feedback.play(audio::Cue::focus);
            return Command::none;
        }
        return Command::suggestions;
    }
    if (input.is_pressed(Action::confirm) && !row.empty())
    {
        feedback.play(audio::Cue::select);
        return press(row[at]);
    }
    return Command::none;
}

void PlayerChrome::update(float dt)
{
    panel_open_ = approach(panel_open_, panel_ != Panel::none ? 1.0f : 0.0f, 16.0f, dt);
    if (shown_ && playing_ && !lifted_ && panel_ == Panel::none)
    {
        idle_ += dt;
        if (options_.hide_after > 0.0f && idle_ >= options_.hide_after)
            hide();
    }
    seek_gap_ += dt;
    if (seek_pending_ > 0.0f)
    {
        seek_pending_ -= dt;
        if (seek_pending_ <= 0.0f)
        {
            seek_pending_ = 0.0f;
            seek_ready_ = true;
            seek_hold_ = 1.2f; // keep the target on the bar until the video got there
        }
    }
    else if (seek_hold_ > 0.0f)
        seek_hold_ = std::max(0.0f, seek_hold_ - dt);
    visibility_ = approach(visibility_, shown_ ? 1.0f : 0.0f, 14.0f, dt);
    lift_ = approach(lift_, lifted_ && shown_ ? 1.0f : 0.0f, 12.0f, dt);
}

void PlayerChrome::draw_icon(gfx::DrawList &list, const ui::Fonts &fonts, Button button, float cx,
                             float cy, gfx::Color ink) const
{
    // SmartTube's own glyphs (assets/icons, MIT, yuliskov); the drawn
    // shapes below stay as the fallback when a file is missing.
    const char *name = nullptr;
    switch (button)
    {
    case Button::restart:
        name = "skip_previous";
        break;
    case Button::rewind:
        name = "fast_rewind";
        break;
    case Button::play:
        name = playing_ ? "pause" : "play";
        break;
    case Button::forward:
        name = "fast_forward";
        break;
    case Button::next:
        name = "skip_next";
        break;
    case Button::skip:
        name = "skip_segment";
        break;
    case Button::speed:
        name = "speed";
        break;
    case Button::captions:
        name = "cc";
        break;
    case Button::quality:
        name = "quality";
        break;
    case Button::audio:
        name = "audio";
        break;
    case Button::like:
        name = liked_ ? "thumb_up" : "thumb_up_outline";
        break;
    case Button::dislike:
        name = disliked_ ? "thumb_down" : "thumb_down_outline";
        break;
    case Button::subscribe:
        name = "subscribe";
        break;
    case Button::channel:
        if (avatar_ != 0)
        {
            // SmartTube's "Show icon on the channel button": the picture.
            list.image(avatar_, {cx - 24.0f, cy - 24.0f, 48.0f, 48.0f}, gfx::kFullUv,
                       gfx::Color::rgb(0xffffff), 24.0f);
            return;
        }
        name = "channel";
        break;
    case Button::save:
        name = "playlist_add";
        break;
    case Button::info:
        name = "info";
        break;
    case Button::chapters:
        name = "chapters";
        break;
    case Button::stats:
        name = "stats";
        break;
    case Button::comments:
    case Button::sleep:
    case Button::dim:
    case Button::lock:
    case Button::audio_only:
        break; // drawn below
    case Button::mode:
    {
        // SmartTube's playback mode icons.
        static const char *const kIcons[] = {"mode_all", "mode_one", "mode_pause", "mode_none",
                                             "mode_shuffle"};
        name = kIcons[std::clamp(mode_, 0, 4)];
        break;
    }
    }
    const float size = button == Button::play ? 52.0f : 44.0f;
    if (name != nullptr &&
        app::draw_icon(list, name, {cx - size * 0.5f, cy - size * 0.5f, size, size}, ink))
        return;
    const gfx::Color hole = gfx::Color::rgb(0x161616);
    const auto boxed = [&](const char *label)
    {
        // SmartTube's "CC" and "HQ": a filled rounded box, the letters cut out.
        list.rounded_rect({cx - 24.0f, cy - 17.0f, 48.0f, 34.0f}, 6.0f, ink);
        if (fonts.semibold.font != nullptr)
            ui::text(list, fonts.semibold, label, cx, cy + 8.0f, 21.0f, hole, gfx::Align::center);
    };
    switch (button)
    {
    case Button::restart: // previous: a bar and a triangle pointing left
        list.rounded_rect({cx - 16.0f, cy - 14.0f, 5.0f, 28.0f}, 1.5f, ink);
        triangle(list, cx + 4.0f, cy, 28.0f, -1.0f, ink);
        break;
    case Button::rewind:
        triangle(list, cx - 8.0f, cy, 22.0f, -1.0f, ink);
        triangle(list, cx + 9.0f, cy, 22.0f, -1.0f, ink);
        break;
    case Button::play:
        if (playing_)
        {
            list.rounded_rect({cx - 13.0f, cy - 17.0f, 9.0f, 34.0f}, 2.0f, ink);
            list.rounded_rect({cx + 4.0f, cy - 17.0f, 9.0f, 34.0f}, 2.0f, ink);
        }
        else
            triangle(list, cx + 4.0f, cy, 36.0f, 1.0f, ink);
        break;
    case Button::forward:
        triangle(list, cx - 9.0f, cy, 22.0f, 1.0f, ink);
        triangle(list, cx + 8.0f, cy, 22.0f, 1.0f, ink);
        break;
    case Button::next:
        triangle(list, cx - 4.0f, cy, 28.0f, 1.0f, ink);
        list.rounded_rect({cx + 11.0f, cy - 14.0f, 5.0f, 28.0f}, 1.5f, ink);
        break;
    case Button::skip: // skip forward, red: a segment is under the playhead
        triangle(list, cx - 10.0f, cy, 22.0f, 1.0f, ink);
        triangle(list, cx + 6.0f, cy, 22.0f, 1.0f, ink);
        list.rounded_rect({cx + 15.0f, cy - 11.0f, 4.0f, 22.0f}, 1.5f, ink);
        break;
    case Button::speed: // a gauge
        list.ring(cx, cy + 4.0f, 20.0f, 4.0f, ink);
        list.line(cx, cy + 4.0f, cx + 11.0f, cy - 8.0f, 4.0f, ink);
        list.circle(cx, cy + 4.0f, 4.0f, ink);
        break;
    case Button::captions:
        boxed("CC");
        break;
    case Button::quality:
        boxed("HQ");
        break;
    case Button::audio: // a note
        list.circle(cx - 7.0f, cy + 10.0f, 8.0f, ink);
        list.line(cx, cy + 10.0f, cx, cy - 16.0f, 4.0f, ink);
        list.line(cx, cy - 16.0f, cx + 12.0f, cy - 9.0f, 4.0f, ink);
        break;
    case Button::like:
    case Button::dislike:
    {
        // A thumb: cuff, palm and the raised thumb (flipped for dislike).
        const float flip = button == Button::like ? 1.0f : -1.0f;
        list.rounded_rect({cx - 20.0f, cy - 6.0f * flip - (flip < 0 ? 18.0f : 0.0f), 8.0f, 18.0f},
                          2.0f, ink);
        list.rounded_rect({cx - 9.0f, cy - 6.0f * flip - (flip < 0 ? 20.0f : 0.0f), 26.0f, 20.0f},
                          4.0f, ink);
        list.rounded_rect({cx - 7.0f, flip > 0 ? cy - 22.0f : cy + 6.0f, 10.0f, 18.0f}, 5.0f, ink);
        break;
    }
    case Button::subscribe: // a person and a plus
        list.circle(cx - 6.0f, cy - 9.0f, 8.0f, ink);
        list.rounded_rect({cx - 20.0f, cy + 2.0f, 28.0f, 15.0f}, 7.0f, ink);
        list.line(cx + 14.0f, cy - 6.0f, cx + 14.0f, cy + 8.0f, 4.0f, ink);
        list.line(cx + 7.0f, cy + 1.0f, cx + 21.0f, cy + 1.0f, 4.0f, ink);
        break;
    case Button::channel: // the channel's initial in a round avatar
    {
        list.circle(cx, cy, 22.0f, gfx::Color::rgb(0x3a3a3a));
        // (The line starts with the marker that keeps it untranslated.)
        std::string_view name = subtitle_;
        if (name.substr(0, i18n::kVerbatim.size()) == i18n::kVerbatim)
            name.remove_prefix(i18n::kVerbatim.size());
        const std::string initial =
            name.empty() ? std::string("?") : std::string(name.substr(0, 1));
        if (fonts.semibold.font != nullptr)
            ui::text(list, fonts.semibold, initial, cx, cy + 8.0f, 24.0f, kInk, gfx::Align::center);
        break;
    }
    case Button::save: // three lines and a plus
        for (int i = 0; i < 3; ++i)
            list.rounded_rect({cx - 22.0f, cy - 14.0f + static_cast<float>(i) * 10.0f,
                               i == 2 ? 16.0f : 26.0f, 4.0f},
                              1.0f, ink);
        list.line(cx + 14.0f, cy - 2.0f, cx + 14.0f, cy + 18.0f, 4.0f, ink);
        list.line(cx + 4.0f, cy + 8.0f, cx + 24.0f, cy + 8.0f, 4.0f, ink);
        break;
    case Button::info:
        list.ring(cx, cy, 20.0f, 4.0f, ink);
        list.circle(cx, cy - 9.0f, 3.0f, ink);
        list.rounded_rect({cx - 2.0f, cy - 3.0f, 4.0f, 14.0f}, 1.0f, ink);
        break;
    case Button::mode: // two arrows in a loop
        list.ring(cx, cy, 18.0f, 4.0f, ink);
        triangle(list, cx + 18.0f, cy - 4.0f, 14.0f, 1.0f, ink);
        break;
    case Button::comments: // a speech bubble
        list.rounded_rect({cx - 20.0f, cy - 16.0f, 40.0f, 26.0f}, 6.0f, ink);
        triangle(list, cx - 8.0f, cy + 14.0f, 10.0f, 1.0f, ink);
        for (int i = 0; i < 2; ++i)
            list.rounded_rect({cx - 12.0f, cy - 9.0f + static_cast<float>(i) * 9.0f, 24.0f, 3.0f},
                              1.0f, gfx::Color::rgb(0x202020));
        break;
    case Button::sleep: // a moon
        list.circle(cx, cy, 18.0f, ink);
        list.circle(cx + 9.0f, cy - 7.0f, 15.0f, gfx::Color::rgb(0x202020));
        break;
    case Button::stats: // a bug
        list.circle(cx, cy + 3.0f, 13.0f, ink);
        list.circle(cx, cy - 13.0f, 7.0f, ink);
        for (int i = -1; i <= 1; ++i)
        {
            list.line(cx - 11.0f, cy + 3.0f + i * 8.0f, cx - 21.0f, cy + i * 10.0f, 3.0f, ink);
            list.line(cx + 11.0f, cy + 3.0f + i * 8.0f, cx + 21.0f, cy + i * 10.0f, 3.0f, ink);
        }
        break;
    case Button::audio_only: // headphones: the band over two cups
        list.arc(cx, cy + 2.0f, 18.0f, 3.5f, 4.71238898f, 3.14159265f, ink);
        list.rounded_rect({cx - 20.0f, cy + 2.0f, 9.0f, 16.0f}, 3.0f, ink);
        list.rounded_rect({cx + 11.0f, cy + 2.0f, 9.0f, 16.0f}, 3.0f, ink);
        break;
    case Button::lock: // a padlock
        list.ring(cx, cy - 8.0f, 10.0f, 3.5f, ink);
        list.rounded_rect({cx - 16.0f, cy - 4.0f, 32.0f, 24.0f}, 4.0f, ink);
        list.circle(cx, cy + 6.0f, 3.5f, gfx::Color::rgb(0x202020));
        list.rounded_rect({cx - 1.5f, cy + 6.0f, 3.0f, 8.0f}, 1.0f, gfx::Color::rgb(0x202020));
        break;
    case Button::dim: // a sun, half dark
        list.ring(cx, cy, 12.0f, 3.5f, ink);
        list.rounded_rect({cx - 12.0f, cy - 12.0f, 12.0f, 24.0f}, 6.0f, ink);
        for (int i = 0; i < 8; ++i)
        {
            const float angle = static_cast<float>(i) * 0.785398f;
            list.line(cx + std::cos(angle) * 17.0f, cy + std::sin(angle) * 17.0f,
                      cx + std::cos(angle) * 23.0f, cy + std::sin(angle) * 23.0f, 3.0f, ink);
        }
        break;
    case Button::chapters: // a list with bullets
        for (int i = 0; i < 3; ++i)
        {
            const float y = cy - 12.0f + static_cast<float>(i) * 12.0f;
            list.circle(cx - 16.0f, y, 3.5f, ink);
            list.rounded_rect({cx - 8.0f, y - 2.0f, 26.0f, 4.0f}, 1.0f, ink);
        }
        break;
    }
}

void PlayerChrome::draw(ui::Canvas &canvas, const ui::Fonts &fonts, float rise) const
{
    const float a = visibility_;
    if (a < 0.01f)
        return;
    gfx::DrawList &list = canvas.list;
    list.push_opacity(a);

    const bool paused=!playing_ && !finished_ && !previewing();
    if(paused)
        list.gradient_rect_h({0,0,1920,1080},0,gfx::Color::rgb(0x070817,.44f),gfx::Color::rgb(0x101220,.08f));
    const float top = 262.f-rise;
    const auto shade = gfx::Color::rgb(0x080811);
    list.gradient_rect({0,top,1920,360},0,shade.with_alpha(0),shade.with_alpha(.76f));
    list.gradient_rect({0,top+360,1920,1080-top-360},0,shade.with_alpha(.76f),shade.with_alpha(.97f));
    if (!previewing())
    {
        list.rounded_rect({kLeft,487-rise,7,23},3,kRed);
        const std::string status=finished_ ? "FINISHED" : paused ? "PAUSED" : live_ ? "LIVE" : "NOW PLAYING";
        ui::text(list,fonts.semibold,status,kLeft+22,507-rise,22,kRed);
        if(paused && !live_ && duration_>0)
            ui::text(list,fonts.semibold,std::to_string(int(100*std::clamp(position_/duration_,0.,1.)))+"% watched",
                     kLeft+146,507-rise,22,kInk);
    }

    // Title, large and light, and the channel line under it.
    const float width = kRight - kLeft;
    if (!previewing() && fonts.regular.font != nullptr)
    {
        ui::text(list, fonts.display, fonts.display.font->fit(title_, 51.0f, width), kLeft,
                 kTitleY - rise, 51.0f, kInk);
        if (!subtitle_.empty())
        {
            // The channel's picture before its name.
            float x = kLeft;
            if (avatar_ != 0)
            {
                list.image(avatar_, {kLeft, kSubtitleY - rise - 30.0f, 40.0f, 40.0f}, gfx::kFullUv,
                           gfx::Color::rgb(0xffffff), 20.0f);
                x += 54.0f;
            }
            ui::text(list, fonts.regular,
                     fonts.regular.font->fit(subtitle_, 27.0f, width - (x - kLeft)), x,
                     kSubtitleY - rise, 27.0f, gfx::Color::rgb(0xdad7e7));
        }
    }

    // The format and the clock at the right of the top row.
    if (!previewing() && options_.quality && !quality_.empty())
    {
        const std::string badge = quality_;
        const float badge_w = fonts.semibold.measure(badge, 24.0f) + 32.0f;
        list.rounded_rect({kRight-badge_w, kTopRowY - 46.0f - rise, badge_w, 44.0f},
                          12.0f, gfx::Color::rgb(0x171719,0.92f));
        ui::text(list, fonts.semibold, badge, kRight - 16.0f, kTopRowY - 15.0f - rise,
                 24.0f, kInk, gfx::Align::right);
    }
    if (!previewing() && options_.clock && !clock_.empty())
        ui::text(list, fonts.regular, clock_, kRight, kTopRowY + 28.0f - rise, 28.0f, kInk,
                 gfx::Align::right);

    // The transport and actions share a focus treatment but use different sizes.
    std::string tip;
    float tip_x = 0.0f;
    float tip_y = 0.0f;
    const auto draw_row =
        [&](const std::vector<Button> &row, float cy, Zone zone, float pitch = kButtonPitch)
    {
        const bool primary = zone == Zone::top;
        const float side = std::min(pitch-8.f,primary ? 80.f : 66.f);
        const float radius = primary ? 25.f : 20.f;
        float cx = kLeft+40.f;
        for (const Button button : row)
        {
            const bool focused = zone_ == zone && button == focus_ && !lifted_;
            const gfx::Rect key{cx-side*.5f,cy-side*.5f,side,side};
            if (!focused)
                list.rounded_rect(key,radius,gfx::Color::rgb(0xffffff,primary?.14f:.085f));
            if (focused)
            {
                list.rounded_rect(key.inset(-5),radius+5,kRed.with_alpha(.26f));
                list.gradient_rect_h(key,radius,gfx::Color::rgb(0xffbbc5),kRed);
                if (panel_ == Panel::none && options_.tooltips)
                {
                    tip = tooltip(button);
                    tip_x = cx;
                    tip_y =
                        zone == Zone::top ? cy - kButtonRadius - 30.0f : cy + kButtonRadius + 38.0f;
                }
            }
            const gfx::Color ink = focused ? gfx::Color::rgb(0x101010) :
                (button == Button::skip || lit(button) ? kRed : kInk);
            if (focused && lit(button))
                list.circle(cx, cy + side*.42f, 3.f, ink);
            draw_icon(list, fonts, button, cx, cy, ink);
            cx += pitch;
        }
    };
    if (!previewing()) draw_row(top_buttons(), kTopRowY - rise, Zone::top);

    // Seek bar: buffered, played, then the segments over both.
    const bool seek_focus = zone_ == Zone::seek;
    const float track_h = seek_focus ? 13.0f : 9.0f;
    const gfx::Rect track{kLeft, kTrackY - rise - track_h * 0.5f, width, track_h};
    const double shown_position = seek_hold_ > 0.0f ? seek_target_ : position_;
    const float played = duration_ > 0.0
                             ? static_cast<float>(std::clamp(shown_position / duration_, 0.0, 1.0))
                             : 0.0f;
    const float loaded =
        duration_ > 0.0 ? static_cast<float>(std::clamp(buffered_ / duration_, 0.0, 1.0)) : 0.0f;
    list.rounded_rect(track, track_h * 0.5f, gfx::Color::rgb(0xffffff, 0.25f));
    if (loaded > played)
        list.rounded_rect({track.x, track.y, track.w * loaded, track.h}, 0.0f,
                          gfx::Color::rgb(0xffffff, 0.4f));
    if (played > 0)
        list.gradient_rect_h({track.x,track.y,std::max(track.w*played,2.f),track.h},
                             track_h*.5f,gfx::Color::rgb(0xff4667),gfx::Color::rgb(0xff9aa9));
    if (duration_ > 0.0)
    {
        for (const ui::MediaRange &range : ranges_)
        {
            const float x0 =
                track.x +
                track.w * std::clamp(range.start / static_cast<float>(duration_), 0.0f, 1.0f);
            const float x1 =
                track.x +
                track.w * std::clamp(range.end / static_cast<float>(duration_), 0.0f, 1.0f);
            if (x1 - x0 >= 1.0f)
                list.rounded_rect({x0, track.y, x1 - x0, track.h}, 0.0f, range.color);
        }
    }
    if (duration_ > 0.0 && !chapters_.empty())
    {
        // Chapter marks: a gap in the bar where each chapter starts.
        for (std::size_t i = 1; i < chapters_.size(); ++i)
        {
            const float x =
                track.x + track.w * std::clamp(static_cast<float>(chapters_[i].start_s / duration_),
                                               0.0f, 1.0f);
            if (x <= track.x+5 || x >= track.x+track.w-5) continue;
            list.rounded_rect({x-4,track.y-2,8,track.h+4},2,shade);
            list.rounded_rect({x-1,track.y-4,2,track.h+8},1,kInk.with_alpha(.82f));
        }
        // While seeking, the chapter under the target above the thumb.
        int at = -1;
        for (std::size_t i = 0; i < chapters_.size(); ++i)
            if (chapters_[i].start_s <= shown_position + 0.25)
                at = static_cast<int>(i);
        if (at >= 0 && fonts.semibold.font)
        {
            const auto &chapter = chapters_[static_cast<std::size_t>(at)];
            const auto label = std::to_string(at+1)+" / "+std::to_string(chapters_.size())+"    "+
                fonts.semibold.font->fit(chapter.title,23,485);
            if (!previewing())
                ui::text(list,fonts.semibold,label,kRight,507-rise,23,kInk,gfx::Align::right);
            else
                ui::text(list,fonts.semibold,label,track.cx(),track.y-12,23,kInk,gfx::Align::center);
        }
    }
    if (!seek_focus && !previewing() && duration_>0)
        list.circle(track.x+track.w*played,track.cy(),7,kInk);
    if (seek_focus || previewing())
    {
        const float x = track.x + track.w * played;
        list.circle(x, track.cy(), 21.0f, gfx::Color::rgb(0xff6981, 0.28f));
        list.circle(x, track.cy(), 13.0f, kRed);
        list.circle(x, track.cy(), 6.0f, kInk);
        if (preview_texture_ == 0 && previewing() && fonts.semibold.font)
        {
            const std::string label = clock_text(seek_target_);
            const float w = fonts.semibold.measure(label, 32) + 52;
            const gfx::Rect box{std::clamp(x-w/2, track.x, track.x+track.w-w), track.y-119, w, 60};
            list.rounded_rect(box, 26, gfx::Color::rgb(0xffffff));
            ui::text(list, fonts.semibold, label, box.cx(), box.cy()+11, 32,
                     gfx::Color::rgb(0x101010), gfx::Align::center);
        }
    }
    // SmartTube's seek preview: the storyboard frame of the target above the
    // thumb, its time under it.
    if (previewing() && preview_texture_ != 0)
    {
        const float aspect = std::max(.25f, preview_aspect_);
        const float w = std::min(456.f, 310.f * aspect);
        const float h = w / aspect;
        const float x =
            std::clamp(track.x + track.w * played - w * 0.5f, track.x, track.x + track.w - w);
        const gfx::Rect box{x, track.y - h - 70.0f, w, h};
        list.rounded_rect({box.x - 4.0f, box.y - 4.0f, box.w + 8.0f, box.h + 8.0f}, 21.0f,
                          gfx::Color::rgb(0xffffff));
        list.image(preview_texture_, box, preview_uv_, gfx::Color::rgb(0xffffff), 17.0f);
        if (fonts.semibold.font != nullptr)
        {
            const std::string at = clock_text(seek_target_);
            const float tw = fonts.semibold.measure(at, 26.0f) + 24.0f;
            const gfx::Rect pill{box.cx() - tw * 0.5f, box.y + box.h - 40.0f, tw, 34.0f};
            list.rounded_rect(pill, 17.0f, gfx::Color::rgb(0x000000, 0.75f));
            ui::text(list, fonts.semibold, at, pill.cx(), pill.cy() + 9.0f, 26.0f, kInk,
                     gfx::Align::center);
        }
    }

    // Remaining time, then position / length, at the right of the bottom row.
    const double left = duration_ > shown_position ? duration_ - shown_position : 0.0;
    {
        // The buttons stop short of the times: more than fit draw closer.
        const std::vector<Button> row = bottom_buttons();
        float times = 0.0f;
        if (fonts.regular.font != nullptr)
        {
            times = fonts.regular.measure(
                clock_text(shown_position) + " / " + clock_text(duration_), 30.0f);
            if (options_.remaining)
                times =
                    std::max(times, fonts.regular.measure("Remaining: " + clock_text(left), 30.0f));
        }
        const float last = kRight - times - 40.0f - kButtonRadius; // the last centre
        const float first = kLeft + 40.0f;
        float pitch = kButtonPitch;
        if (row.size() > 1 && first + pitch * static_cast<float>(row.size() - 1) > last)
            pitch = std::max(64.0f, (last - first) / static_cast<float>(row.size() - 1));
        draw_row(row, kBottomRowY - rise, Zone::bottom, pitch);
    }
    if (options_.remaining)
        ui::text(list, fonts.regular, clock_text(left)+" remaining", kRight,
                 kBottomRowY - 9.0f - rise, 23.0f, gfx::Color::rgb(0xc3bed1), gfx::Align::right);
    ui::text(list, fonts.regular,
             live_ ? "LIVE  " + clock_text(shown_position)
                   : clock_text(shown_position) + " / " + clock_text(duration_),
             kRight, kBottomRowY + 34.0f - rise, 30.0f, kInk, gfx::Align::right);

    if (!tip.empty() && fonts.regular.font != nullptr)
    {
        const float w = fonts.regular.measure(tip, 26.0f) + 40.0f;
        const float x = std::clamp(tip_x - w * 0.5f, 16.0f, gfx::kVirtualWidth - w - 16.0f);
        const gfx::Rect pill{x, tip_y - 24.0f, w, 48.0f};
        list.rounded_rect(pill, 24.0f, gfx::Color::rgb(0x292635,.96f));
        ui::text(list, fonts.regular, tip, pill.cx(), pill.cy() + 9.0f, 26.0f, kInk,
                 gfx::Align::center);
    }
    list.pop_opacity();
    draw_panel(canvas, fonts);
}

void PlayerChrome::draw_panel(ui::Canvas &canvas, const ui::Fonts &fonts) const
{
    if (panel_open_ < 0.01f)
        return;
    gfx::DrawList &list = canvas.list;
    const bool reading = panel_ == Panel::info || panel_ == Panel::comments;
    constexpr float kWidth = 760.f;
    const float row_height = reading ? 40.f : 87.f;
    const bool info = panel_ == Panel::info;
    const float top = info ? 394.f : 215.f;
    const float x = gfx::kVirtualWidth - (kWidth+40.f)*panel_open_;
    const auto coral = gfx::Color::rgb(0xff8395);
    list.push_opacity(std::min(1.f,panel_open_*1.4f));
    list.rounded_rect({x,40,kWidth,1000},34,gfx::Color::rgb(0x191824,.985f));
    ui::text(list,fonts.semibold,info ? "VIDEO INFO" : "PLAYBACK",x+56,103,22,coral);
    if (fonts.semibold.font)
        ui::text(list,fonts.semibold,fonts.semibold.font->fit(panel_title_,36,kWidth-112),
                 x+56,158,36,kInk);
    list.rounded_rect({x+56,185,kWidth-112,2},1,kInk.with_alpha(.11f));
    if (info && fonts.semibold.font)
    {
        const float left = x + 56;
        const auto &stats = info_stats_;
        const auto value = [&](const std::string &text, float dx, float width, float baseline) {
            const gfx::VerbatimText verbatim;
            const std::string shown = text.empty() ? "—" : text;
            float size = 25.f;
            while (size > 19.f && fonts.semibold.measure(shown,size) > width)
                size -= 1.f;
            ui::text(list,fonts.semibold,fonts.semibold.font->fit(shown,size,width),
                     left+dx,baseline,size,kInk);
        };
        value(stats.author,0,648,231);
        list.rounded_rect({left,255,648,110},20,gfx::Color::rgb(0x282736));
        for (float dx : {204.f,402.f,525.f})
            list.rounded_rect({left+dx,278,2,64},1,kInk.with_alpha(.12f));
        ui::text(list,fonts.semibold,"Views",left+20,295,21,kMuted);
        ui::text(list,fonts.semibold,"Published",left+224,295,21,kMuted);
        value(stats.views,20,168,338);
        value(stats.published,224,162,338);
        const auto reaction = [&](float dx, const char *icon, const char *label,
                                  const std::string &count) {
            if (!app::draw_icon(list,icon,{left+dx,271,29,29},coral))
                ui::text(list,fonts.semibold,label,left+dx,295,19,kMuted);
            value(count,dx,91,338);
        };
        reaction(420,"thumb_up","Likes",stats.likes);
        reaction(543,"thumb_down","Dislikes",stats.dislikes);
    }
    const int count = static_cast<int>(panel_options_.size());
    const int visible = static_cast<int>((1015.f-top)/row_height);
    if (!reading && count>visible)
        ui::text(list,fonts.regular,std::to_string(panel_focus_+1)+" / "+std::to_string(count),
                 x+kWidth-56,103,22,kMuted,gfx::Align::right);
    int first = reading ? panel_focus_ : std::max(0, panel_focus_ - visible / 2);
    first = std::min(first, std::max(0, count - visible));
    for (int i = first; i < count && i < first + visible; ++i)
    {
        const float y = top + static_cast<float>(i - first) * row_height;
        const std::string &text = panel_options_[static_cast<std::size_t>(i)];
        if (reading)
        {
            ui::text(list, fonts.regular, text, x + 56.0f, y + 26.0f, 26.0f,
                     !info && i == 0 ? kMuted : kInk);
            continue;
        }
        const bool focused = i == panel_focus_;
        const gfx::Rect row{x+22, y, kWidth-44, row_height-8};
        if (focused)
            list.gradient_rect_h(row,18,gfx::Color::rgb(0x663149),gfx::Color::rgb(0x36253e));
        const float radio_x = x + 80.0f;
        if (i == panel_selected_)
        {
            list.ring(radio_x, row.cy(), 15.0f, 3.0f, coral);
            list.circle(radio_x, row.cy(), 8.0f, coral);
        }
        else
            list.ring(radio_x, row.cy(), 15.0f, 3.0f, gfx::Color::rgb(0xd0d0d0));
        if (fonts.regular.font != nullptr)
            ui::text(list, fonts.regular, fonts.regular.font->fit(text, 28.0f, kWidth - 178.0f),
                     x + 122.0f, row.cy() + 10.0f, 28.0f, kInk);
    }
    list.pop_opacity();
}

} // namespace hui::app
