// youtube-tv - Settings screen.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/prompts.hpp"
#include "app/thumbs.hpp"
#include "app/settings_screen.hpp"

#include "yt/lounge.hpp"

#include "app/icons.hpp"
#include "app/presets.hpp"

#include "app/theme.hpp"
#include "yt/http.hpp"
#include "yt/log.hpp"
#include "yt/service.hpp"
#include "yt/sponsorblock.hpp"
#include "yt/update.hpp"
#include "ui/components.hpp"

#include <pthread.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <mutex>

namespace hui::app
{
namespace
{

// ---- Network test --------------------------------------------------------------------------
// Settings > Network test: one request to each service the app needs, on a
// worker thread, each answer shown as a toast and logged. Any HTTP status
// means the service was reached; only a transport error is a failure.
struct NetTest
{
    std::mutex mutex;
    std::vector<std::pair<std::string, std::string>> results; // label, outcome
    bool running = false;
};

NetTest &net_test()
{
    static NetTest test;
    return test;
}

void *net_test_main(void *)
{
    static const char *const kTargets[][2] = {
        {"Plain HTTP (DNS + network)", "http://connectivitycheck.gstatic.com/generate_204"},
        {"Google HTTPS", "https://www.google.com/generate_204"},
        {"YouTube", "https://www.youtube.com/generate_204"},
        {"Google sign-in", "https://oauth2.googleapis.com/device/code"},
        {"SponsorBlock", "https://sponsor.ajay.app/api/skipSegments?videoID=dQw4w9WgXcQ"},
    };
    for (const auto &target : kTargets)
    {
        std::string host = target[1];
        host = host.substr(host.find("//") + 2);
        host = host.substr(0, host.find('/'));
        const std::string lookup = yt::http::describe_lookup(host);
        const yt::http::Response response = yt::http::get(target[1], {}, 12);
        std::string outcome = (response.ok() ? "OK (HTTP " + std::to_string(response.status) + ")"
                                             : "FAILED: " + response.error) +
                              " - " + lookup;
        yt::log::line("nettest: %s %s -> %s", target[0], target[1], outcome.c_str());
        std::lock_guard<std::mutex> lock(net_test().mutex);
        net_test().results.emplace_back(target[0], std::move(outcome));
    }
    std::lock_guard<std::mutex> lock(net_test().mutex);
    net_test().running = false;
    return nullptr;
}

void start_net_test()
{
    std::lock_guard<std::mutex> lock(net_test().mutex);
    if (net_test().running)
        return;
    pthread_attr_t attributes;
    if (pthread_attr_init(&attributes) != 0)
        return;
    pthread_attr_setstacksize(&attributes, 1u << 20);
    pthread_t thread;
    if (pthread_create(&thread, &attributes, net_test_main, nullptr) == 0)
    {
        pthread_detach(thread);
        net_test().running = true;
    }
    pthread_attr_destroy(&attributes);
}

enum : int
{
    kCodecAvc = 1,
    kCodecVp9,
    kCodecAv1,
    kMaxHeight,
    kDecodeMode,
    kHaptics,
    kSbEnabled,
    kSbMode,
    kSbScope,
    kSaveAccount,
    kSignOut,
    kCheckUpdates,
    kNetTest,
    kSignIn,
    kAbout,
    kAddAccount,
    kSbClearExcluded,
    kBackupSettings,
    kShareLog,
    kRunDiagnostics,
    kRestoreSettings,
    kRemoteNewCode,
    kDevClearThumbs,
    kDevClearCache,
    kDevHardwareNote,
    kDevClearSearches,
    kDevReset,
    kButtonsAll,
    kButtonsFew,
    kButtonsNone,
    kRemoteCode,
    kRemoteStatus,
    kCinemaPreset, kCompactPreset, kLargePreset,
    kSponsorsPreset, kAskPreset, kQuietPreset, kHideCode,
    kInstallUpdate,
    kUpdateVersion, kExportProfile, kImportProfile, kShowShelves, kResetOrder,
    kUpdateNoteBase = 50000, // + a line of the release notes (past the bindings)
    kAccountBase = 100,      // + the index of a remembered account
};

constexpr std::size_t kMaxAccounts = 3;

constexpr int kColumns = 2;
constexpr float kTileW = 800.0f;
constexpr float kTileH = 116.0f;
constexpr float kTileGap = 18.0f;
constexpr float kGridX = 160.0f;
constexpr float kGridY = 180.0f;

constexpr int kHeights[] = {720, 1080, 1440, 2160, 4320};

int height_to_index(int height)
{
    for (int i = 0; i < 5; ++i)
    {
        if (kHeights[i] == height)
            return i;
    }
    return 1; // 1080p
}

int index_to_height(int index)
{
    if (index < 0)
        index = 0;
    if (index > 4)
        index = 4;
    return kHeights[index];
}

// The stepper's order is the one a user reads (Software, Auto, Hardware); the
// enum's is auto = 0, software = 1, hardware = 2, so the two are mapped.
int decode_mode_to_index(yt::DecodeMode mode)
{
    switch (mode)
    {
    case yt::DecodeMode::software:
        return 0;
    case yt::DecodeMode::hardware:
        return 2;
    case yt::DecodeMode::auto_detect:
    default:
        return 1;
    }
}

yt::DecodeMode index_to_decode_mode(int index)
{
    if (index <= 0)
        return yt::DecodeMode::software;
    if (index >= 2)
        return yt::DecodeMode::hardware;
    return yt::DecodeMode::auto_detect;
}

const char *decode_mode_description(yt::DecodeMode mode)
{
    switch (mode)
    {
    case yt::DecodeMode::software:
        return "Software: the CPU up to 1080p; a 1440p or 4K pick still plays on the console's "
               "decoder chip (VP9), which the CPU can't match";
    case yt::DecodeMode::hardware:
        return "Hardware (experimental): VP9 on the console's decoder chip, for 1440p and 4K. "
               "If unavailable, retry in software at up to 1080p";
    case yt::DecodeMode::auto_detect:
    default:
        return "Auto: software up to 1080p; a 1440p or 4K pick plays on the console's "
               "decoder chip (VP9)";
    }
}

const char *sb_mode_description(int mode)
{
    switch (mode)
    {
    case 1:
        return "Offer Triangle: skip when a segment starts";
    case 2:
        return "Only mark segments on the seek bar; Triangle skips";
    case 0:
    default:
        return "Skip at once and show what was skipped";
    }
}

const char *sb_scope_description(int scope)
{
    switch (scope)
    {
    case 0:
        return "Paid sponsor reads";
    case 1:
        return "Sponsors, self-promotion and subscribe reminders";
    case 2:
    default:
        return "Also intros, outros, recaps and non-music parts";
    }
}

const TourStep kTour[] = {
    {1.0f, 0, Direction::none, "tiles"},
    {0.3f, 0, Direction::right, nullptr},
    {0.3f, 0, Direction::down, nullptr},
    {0.3f, 0, Direction::down, nullptr},
    {0.3f, 0, Direction::down, nullptr},
    {0.3f, 0, Direction::down, nullptr},
    {0.3f, 0, Direction::down, nullptr},
    {0.4f, hui::action_bit(Action::confirm), Direction::none, nullptr},
    {0.6f, 0, Direction::none, "about"},
    {0.3f, hui::action_bit(Action::back), Direction::none, nullptr},
    {0.4f, 0, Direction::none, "about-return"},
    {0.3f, 0, Direction::up, nullptr},
    {0.3f, 0, Direction::up, nullptr},
    {0.3f, 0, Direction::up, nullptr},
    {0.3f, 0, Direction::up, nullptr},
    {0.3f, 0, Direction::up, nullptr},
    {0.3f, 0, Direction::left, nullptr},
    {0.7f, 0, Direction::right, nullptr},
    {0.4f, 0, Direction::right, nullptr},
    {0.4f, hui::action_bit(Action::confirm), Direction::none, nullptr},
    {0.6f, 0, Direction::none, "shortcuts"},
    {0.3f, hui::action_bit(Action::back), Direction::none, nullptr},
    {0.3f, 0, Direction::left, nullptr},
    {0.7f, hui::action_bit(Action::confirm), Direction::none, nullptr},
    {0.9f, 0, Direction::none, "toggles"},
    {0.5f, 0, Direction::down, nullptr},
    {0.5f, hui::action_bit(Action::confirm), Direction::none, nullptr},
    {0.9f, 0, Direction::none, "compact"},
    {0.5f, hui::action_bit(Action::back), Direction::none, nullptr},
    {0.5f, 0, Direction::left, nullptr},
    {0.5f, 0, Direction::down, nullptr},
    {0.5f, hui::action_bit(Action::confirm), Direction::none, nullptr},
    {0.5f, 0, Direction::down, nullptr},
    {0.9f, 0, Direction::none, "sponsors"},
    {0.5f, hui::action_bit(Action::back), Direction::none, nullptr},
    {0.5f, 0, Direction::right, nullptr},
    {0.5f, hui::action_bit(Action::confirm), Direction::none, nullptr},
    {0.9f, 0, Direction::none, "remote"},
};

} // namespace

ui::Form &SettingsScreen::add_tile(const char *label, Icon icon)
{
    Tile tile;
    tile.label = label;
    tile.icon = icon;
    tile.form = std::make_unique<ui::Form>();
    tile.form->style.theme = youtube_theme();
    tile.form->style.row_height = 82.f;
    tile.form->style.header_size = 22.f;
    tile.form->style.description_size = 23.f;
    tile.form->style.padding = 36.f;
    tile.form->style.gap = 14.f;
    tile.form->style.theme.radius = 18.f;
    tile.form->style.theme.accent = gfx::Color::rgb(0xff7185);
    tile.form->style.theme.surface = gfx::Color::rgb(0x201e2e);
    tile.form->set_bounds({665.f, 199.f, 1054.f, 734.f});
    tiles_.push_back(std::move(tile));
    return *tiles_.back().form;
}

SettingsScreen::SettingsScreen(Context &context) : context_(context)
{
    using S = Settings;
    add_tile("Accounts", Icon::accounts);
    rebuild_accounts();

    // ---- User interface (SmartTube's "Main UI") ----
    ui::Form &ui_form = add_tile("User interface", Icon::main_ui);
    ui_form.add_header("My profile");
    ui_form.add_action(kExportProfile,"Export profile").description="Save my layout, favorites, searches and viewing preferences locally";
    ui_form.add_action(kImportProfile,"Import profile").description="Press twice to restore this profile from its local export";
    ui_form.add_action(kShowShelves,"Restore hidden Home shelves").description="Hide a shelf from its card menu";
    ui_form.add_action(kResetOrder,"Reset sidebar order").description="Use L1 and R1 in the sidebar to move sections. R3 pins a search.";
    add_flag(ui_form,"Hide live videos on Home",&S::home_no_live);
    add_flag(ui_form,"Hide channel cards on Home",&S::home_no_channels);
    add_steps(ui_form,"Audio visualizer",&S::spectrum_style,{0,1,2,3},{"Aurora","Sunset","Glacier","Podcast"},"Podcast uses a quieter display with shorter bars.");
    ui_form.add_header("Quick layouts");
    ui_form.add_action(kCinemaPreset, "Cinema").description = "Hero image, four columns and two title lines";
    ui_form.add_action(kCompactPreset, "Compact").description = "Five columns, one title line and no hero image";
    ui_form.add_action(kLargePreset, "Large cards").description = "Hero image, three columns and three title lines";
    ui_form.add_header("Fine tuning");
    {
        std::vector<int> values;
        std::vector<std::string> labels;
        for (int i = 0; i < S::kColorSchemeCount; ++i)
        {
            values.push_back(i);
            labels.emplace_back(S::kColorSchemes[i]);
        }
        add_steps(ui_form, "Color scheme", &S::color_scheme, values, labels,
                  "The sidebar's and the menus' colors");
    }
    add_steps(ui_form, "Video grid scale", &S::grid_columns, {5, 4, 3},
              {"Small", "Normal", "Large"}, "Cards a row in Subscriptions, History and the grids");
    add_steps(ui_form,"Home layout",&S::home_order,{0,1,2,3},
        {"Recommended","Continue first","Subscriptions first","Grid"},"Choose which shelf appears first for this profile.");
    add_flag(ui_form,"Ambient video light",&S::ambient,"In Fit mode, inset the picture slightly and light the edges with video colors.");
    add_steps(ui_form, "Layout", &S::ui_layout, {0, 1}, {"Compact", "Cinema"},
              "Cinema: the focused video fills the screen behind its title, with rounded cards");
    add_steps(ui_form, "Card title lines", &S::title_lines, {1, 2, 3}, {"1", "2", "3"});
    add_steps(ui_form, "Screen size", &S::screen_size, {100, 97, 95, 93, 90, 87, 85},
              {"100%", "97%", "95%", "93%", "90%", "87%", "85%"},
              "Smaller when the TV cuts off the edges (the app and the video alike)");
    add_flag(ui_form, "Reduce browsing motion", &S::reduced_motion,
             "Snap to cards and skip Cinema fades while browsing");
    add_flag(ui_form, "Rounded card corners", &S::rounded_cards);
    add_flag(ui_form, "Home: top right corner clock", &S::corner_clock);
    add_flag(ui_form, "24-hour clock", &S::time_24h);
    ui_form.add_header("Sidebar sections");
    for (int i = 0; i < S::kSectionCount; ++i)
        add_section(ui_form, i);

    // ---- Player ----
    ui::Form &player = add_tile("Player", Icon::player);
    player.add_header("Playback shortcuts");
    const auto shortcut = [&](const char *name, int S::*field) {
        add_steps(player, name, field, {0,1,2,3,4,5},
                  {"Off","Mini-player","Quick quality","Replay 10s","Performance","Pause / play"},
                  "During playback. Square still retries a stalled stream.");
    };
    shortcut("L3", &S::shortcut_l3);
    shortcut("R3", &S::shortcut_r3);
    shortcut("Touchpad", &S::shortcut_touch);
    shortcut("Square", &S::shortcut_square);
    player.add_header("Playback");
    {
        std::vector<int> values;
        std::vector<std::string> labels;
        static const char *const kSpeedLabels[] = {"0.25x", "0.5x", "0.75x", "1x",
                                                   "1.25x", "1.5x", "1.75x", "2x"};
        for (int i = 0; i < S::kSpeedCount; ++i)
        {
            values.push_back(i);
            labels.emplace_back(kSpeedLabels[i]);
        }
        add_steps(player, "Video speed", &S::speed_index, values, labels,
                  "The speed every video starts at");
    }
    add_flag(player, "Remember picked quality", &S::remember_quality,
             "A quality chosen in the player stays for every video, also after a restart");
    add_flag(player, "Audio only", &S::audio_only,
             "Show a live audio spectrum. The smallest video stream is still fetched.");
    add_flag(player, "Remember speed", &S::remember_speed,
             "A speed picked in the player stays for the next video");
    add_flag(player, "Triggers jump chapters", &S::trigger_chapters,
             "L2 / R2 go to the previous / next chapter (off: they do nothing while watching)");
    add_flag(player, "Live chat", &S::live_chat,
             "A live stream shows its chat on the right (Top chat)");
    add_flag(player, "Speed per channel", &S::channel_speed,
             "A speed picked for a video is kept for that channel's videos (1x forgets it)");
    add_steps(player, "Playback mode", &S::playback_mode, {0, 4, 1, 2, 3},
              {"Next video", "Shuffle", "Repeat", "Pause", "Close"},
              "When a video ends: the next one, a random one from the section, the same again, a "
              "pause, or back out");
    add_flag(player, "Loop Shorts", &S::loop_shorts, "A Short starts again when it ends");
    add_flag(player, "Remember position", &S::resume, "Continue a video where you left it");
    add_flag(player, "Remember position of short videos", &S::resume_short,
             "Also videos shorter than 5 minutes");
    add_steps(player, "Seek interval", &S::seek_seconds, {5, 10, 15, 20, 30, 60},
              {"5 sec", "10 sec", "15 sec", "20 sec", "30 sec", "60 sec"},
              "Left/right on the seek bar, L1/R1 while playing");
    player.add_header("Controls");
    add_steps(player, "Auto-hide UI", &S::ui_hide_seconds, {3, 4, 5, 8, 10, 0},
              {"3 sec", "4 sec", "5 sec", "8 sec", "10 sec", "Never"});
    add_steps(player, "OK button behavior", &S::ok_behavior, {0, 1, 2}, {"UI", "Pause", "Both"},
              "What Cross does while the controls are hidden: show them, pause, or both");
    add_flag(player, "Show clock in controls bar", &S::show_clock);
    add_flag(player, "Show remaining time", &S::show_remaining);
    add_flag(player, "Show quality info", &S::show_quality);
    add_flag(player, "Show button tooltips", &S::show_tooltips);
    add_flag(player, "Suggestions", &S::suggestions, "The row of videos under the controls");
    add_steps(player, "Video zoom", &S::video_zoom, {0, 1, 2}, {"Fit", "Fill", "Stretch"},
              "Fit shows the whole picture; Fill crops the black bars; Stretch fills the screen");
    add_steps(player, "Screen dimming", &S::video_brightness,
              {100, 90, 80, 70, 60, 50, 40, 30, 20, 10, 0},
              {"100% (off)", "90%", "80%", "70%", "60%", "50%", "40%", "30%", "20%", "10%",
               "0% (screen off)"},
              "Darkens the video; at 0% only the sound plays on");
    add_flag(player, "Exit from the player: double back", &S::player_double_back,
             "Circle twice to leave a video, so a stray press does not end it");
    player.add_header("Player buttons");
    player.add_action(kButtonsAll, "Show every button").description =
        "All the buttons under the seek bar";
    player.add_action(kButtonsFew, "Just a few").description =
        "Quality, captions, info and comments";
    player.add_action(kButtonsNone, "Hide them all").description =
        "Only the play controls above the seek bar";
    for (int i = 0; i < S::kPlayerButtonCount; ++i)
        add_button_toggle(player, i);
    player.add_header("Video formats");
    player.add_toggle(kCodecAvc, "AVC (H.264)", context_.settings.codec_avc);
    player.add_toggle(kCodecVp9, "VP9", context_.settings.codec_vp9);
    add_flag(player, "Prefer AVC over VP9", &S::prefer_avc,
             "Steadier on the CPU decoder; 1080p at most");

    ui::FormRow &resolution = player.add_stepper(
        kMaxHeight, "Maximum resolution", height_to_index(context_.settings.max_height), 0, 4, 1);
    // The codec ceilings (VP9 720p, AV1 480p) cap the stream below this value
    // while decoding runs on the CPU; the selector's log line names what it picked.
    resolution.description = "Software decoding caps VP9 at 720p and AVC at 1080p; Auto lifts it";
    resolution.stepper.format = [](int value) -> std::string
    {
        static const char *const kLabels[] = {"720p", "1080p", "1440p", "4K", "8K"};
        if (value < 0 || value > 4)
            return "1080p";
        return kLabels[value];
    };

    ui::FormRow &decode = player.add_stepper(
        kDecodeMode, "Decoding", decode_mode_to_index(context_.settings.decode_mode), 0, 2, 1);
    decode.description = decode_mode_description(context_.settings.decode_mode);
    decode.stepper.format = [](int value) -> std::string
    {
        static const char *const kLabels[] = {"Software", "Auto", "Hardware"};
        if (value < 0 || value > 2)
            return "Auto";
        return kLabels[value];
    };

    // ---- Subtitles ----
    ui::Form &subtitles = add_tile("Subtitles", Icon::subtitles);
    {
        std::vector<int> values;
        std::vector<std::string> labels;
        for (int i = 0; i < S::kSubtitleLanguageCount; ++i)
        {
            values.push_back(i);
            labels.emplace_back(S::kSubtitleLanguages[i][1]);
        }
        add_steps(subtitles, "Subtitle language", &S::subtitle_language, values, labels,
                  "Turned on by itself when a video has it");
    }
    add_steps(subtitles, "Text size", &S::subtitle_size, {0, 1, 2}, {"Small", "Medium", "Large"});
    add_flag(subtitles, "Background", &S::subtitle_background, "A dark box behind the text");
    add_steps(subtitles, "Text color", &S::subtitle_color, {0, 1, 2}, {"White", "Yellow", "Cyan"});

    // ---- General ----
    ui::Form &general = add_tile("General", Icon::general);
    add_flag(general,"Check GitHub for updates",&S::auto_check_updates,
             "Check TyzenTube releases after launch. Install updates manually.");
    {
        std::vector<int> values;
        std::vector<std::string> labels;
        for (int i = 0; i < S::kBootSectionCount; ++i)
        {
            values.push_back(i);
            labels.emplace_back(S::kBootSections[i]);
        }
        add_steps(general, "Boot to section", &S::boot_section, values, labels,
                  "The section the app opens on");
    }
    {
        std::vector<int> values;
        std::vector<std::string> labels;
        for (int i = 0; i < S::kRegionCount; ++i)
        {
            values.push_back(i);
            labels.emplace_back(S::kRegions[i][2]);
        }
        add_steps(general, "Language/Country", &S::region, values, labels,
                  "The country and language YouTube picks Home, Trending and search results for");
    }
    {
        std::vector<int> values;
        std::vector<std::string> labels;
        for (int i = 0; i < S::kLanguageCount; ++i)
        {
            values.push_back(i);
            labels.emplace_back(S::kLanguages[i][1]);
        }
        add_steps(general, "Language", &S::language, values, labels,
                  "The app's menus and buttons (System: the console's language)");
    }
    add_flag(general, "History", &S::history_enabled,
             "Off pauses history: YouTube is not told what you watch");
    add_steps(general, "Screen dimming", &S::dim_minutes, {0, 1, 3, 5, 10, 30},
              {"Never", "1 min", "3 min", "5 min", "10 min", "30 min"},
              "Darken the screen when nothing happens (not while a video plays; a paused one "
              "counts as nothing happening)");
    add_steps(general, "Screen saver", &S::dim_style, {0, 1}, {"Dim", "Black (OLED)"},
              "Black turns the screen off but for a small clock that moves every minute, so "
              "nothing stays on an OLED panel");
    general.add_toggle(kHaptics, "Haptics", context_.settings.haptics).description =
        "Rumble on clicks and drags";
    general.add_action(kShareLog, "Send the log to your phone").description =
        "A QR code for your phone's camera downloads yt.log. Anywhere: hold the touchpad and "
        "press Options";
    general.add_header("Backup");
    general.add_action(kBackupSettings, "Back up settings").description =
        "Copy all settings to /download0/hui/backup";
    general.add_action(kRestoreSettings, "Restore settings").description =
        "Load the settings from the backup (applies at the next start)";
    general.add_header("Hide content");
    add_flag(
        general, "Start screen", &S::start_screen,
        "Show the account picker or start with your guest search preference");
    add_flag(general, "Hide Shorts from Home", &S::hide_shorts_home);
    add_flag(general, "Hide Shorts from Subscriptions", &S::hide_shorts_subscriptions);
    add_flag(general, "Hide Shorts from History", &S::hide_shorts_history);
    add_flag(general, "Hide Shorts from search results", &S::hide_shorts_search);
    add_flag(general, "Hide watched videos from Home", &S::hide_watched_home);
    add_flag(general, "Hide watched videos from Subscriptions", &S::hide_watched_subscriptions);
    add_flag(general, "Hide streams from Subscriptions", &S::hide_streams_subscriptions);
    add_flag(general, "Hide Mixes", &S::hide_mixes);

    // ---- Search ----
    ui::Form &search = add_tile("Search", Icon::search);
    add_flag(search, "Show keyboard automatically", &S::keyboard_auto,
             "The keyboard opens as soon as Search does");
    search.add_header("Filters (Triangle on the Search page)");
    add_steps(search, "Sort by", &S::search_sort, {0, 1, 2, 3},
              {"Relevance", "Upload date", "View count", "Rating"});
    add_steps(search, "Upload date", &S::search_date, {0, 1, 2, 3, 4, 5},
              {"Any time", "Last hour", "Today", "This week", "This month", "This year"});
    add_steps(search, "Length", &S::search_duration, {0, 1, 2, 3},
              {"Any", "Under 4 minutes", "4-20 minutes", "Over 20 minutes"});

    // ---- SponsorBlock (SmartTube's page) ----
    ui::Form &sponsor = add_tile("SponsorBlock", Icon::sponsorblock);
    sponsor.add_toggle(kSbEnabled, "Enable", context_.settings.sb_enabled).description =
        "Community-marked segments from sponsor.ajay.app";
    sponsor.add_header("Quick setups");
    sponsor.add_action(kSponsorsPreset, "Sponsors only").description = "Skip paid segments with a notice. Leave other sections intact";
    sponsor.add_action(kAskPreset, "Ask first").description = "Offer a skip for each marked section, including filler";
    sponsor.add_action(kQuietPreset, "Quiet skips").description = "Skip marked sections silently except filler";
    sponsor.add_header("Categories");
    for (int i = 0; i < S::kSbCategories; ++i)
    {
        // The highlight is a point to jump to, a whole-video label a notice.
        if (i == 8)
            add_raw_steps(sponsor, yt::sponsorblock::category_label(i),
                          &context_.settings.sb_act[i], {0, 4}, {"Off", "Offer jump"},
                          "Triangle jumps to the best part");
        else if (i == 9)
            add_raw_steps(sponsor, yt::sponsorblock::category_label(i),
                          &context_.settings.sb_act[i], {0, 4}, {"Off", "Notify"},
                          "Says when a whole video is paid promotion or exclusive");
        else
            add_raw_steps(sponsor, yt::sponsorblock::category_label(i),
                          &context_.settings.sb_act[i], {0, 1, 2, 3, 4},
                          {"Off", "Skip", "Skip + notify", "Ask", "Show only"});
    }
    sponsor.add_header("Misc");
    add_flag(sponsor, "Color markers on progress bar", &S::sb_markers);
    add_flag(sponsor, "Don't skip segments again", &S::sb_once,
             "A segment skipped once plays when you seek back to it");
    add_steps(sponsor, "Minimum segment duration", &S::sb_min_seconds, {0, 1, 2, 3, 5},
              {"None", "1 sec", "2 sec", "3 sec", "5 sec"}, "Shorter segments are not skipped");
    add_flag(sponsor, "Send skip statistics", &S::sb_stats,
             "Count your skips on sponsor.ajay.app");
    add_flag(sponsor, "Use alternative server", &S::sb_alt_server,
             "api.sponsor.ajay.app, when the main one refuses to work");
    sponsor.add_action(kSbClearExcluded, "Clear excluded channels").description =
        "Channels excluded from SponsorBlock (video menu) skip again";
    sponsor.add_header("DeArrow");
    add_flag(sponsor, "Replace titles", &S::dearrow_titles,
             "Community titles from dearrow.ajay.app instead of clickbait ones");
    add_flag(sponsor, "Replace thumbnails", &S::dearrow_thumbnails,
             "Community-picked frames of the video instead of clickbait thumbnails");

    // One-shot tiles.
    // ---- Remote control (SmartTube's "Link with TV code") ----
    ui::Form &remote = add_tile("Remote control", Icon::remote);
    add_flag(remote, "Cast from the phone", &S::remote_control,
             "The YouTube app on your phone controls this console");
    remote.add_header("Link your phone");
    remote.add_value(kRemoteCode, "TV code", "...").description =
        "YouTube app on the phone: Settings > Watch on TV > Link with TV code";
    remote.add_value(kRemoteStatus, "Status", "Off");
    remote.add_action(kRemoteNewCode, "Get a TV code").description =
        "Show a fresh code for two minutes. Previously linked phones stay linked";
    remote.add_action(kHideCode, "Hide TV code").description =
        "Hide the number on this screen without disconnecting a phone";
    // ---- Developer options (SmartTube's "Developer options", for this console) ----
    ui::Form &dev = add_tile("Developer", Icon::developer);
    dev.add_header("Playback");
    dev.add_value(kDevHardwareNote, "Hardware decoding", "Player > Decoding > Hardware")
        .description = "Experimental: VP9 (1440p/4K) on the decoder chip; stats show which is used";
    add_flag(dev, "Performance monitor", &S::performance_monitor,
             "Show FPS, frame time, heap use and playback health on every screen");
    add_flag(dev, "Preload focused videos", &S::focus_preload,
             "Fetch details and up to 512 KiB of video per settled selection before Play.");
    add_flag(dev, "Stats for nerds", &S::dev_stats,
             "Formats, decoder, picture size, queue and dropped frames over the video");
    add_flag(dev, "Codec selection: prefer AVC over VP9", &S::prefer_avc,
             "AVC is the lightest to decode; it stops at 1080p");
    add_flag(dev, "Step down when lagging", &S::dev_auto_quality,
             "After sustained frame drops, try up to 1080p or 720p for this video");
    add_steps(dev, "Audio/video sync", &S::dev_av_offset_ms,
              {-300, -200, -150, -100, -50, 0, 50, 100, 150, 200, 300},
              {"-300 ms", "-200 ms", "-150 ms", "-100 ms", "-50 ms", "0 ms", "+50 ms", "+100 ms",
               "+150 ms", "+200 ms", "+300 ms"},
              "Plus: the picture later than the sound (a soundbar that lags); minus: earlier");
    dev.add_header("Decoder (applies to the next video)");
    add_steps(dev, "Decoder threads", &S::dev_threads, {0, 2, 3, 4, 5, 6, 7, 8},
              {"Auto", "2", "3", "4", "5", "6", "7", "8"},
              "Auto: 4, or 6 above 1080p. More decode faster but leave less for the screen");
    add_steps(dev, "Conversion threads", &S::dev_convert_threads, {1, 2, 3, 4, 6, 8},
              {"1", "2", "3", "4", "6", "8"},
              "Threads that turn each picture into the screen's format");
    add_steps(
        dev, "Picture upload", &S::dev_upload, {0, 5, 1, 2, 3, 4},
        {"Auto", "Buffer texture", "New texture", "3 textures", "Pixel buffer", "Late delete"},
        "How each picture reaches the screen. Auto measures them on the first video");
    add_steps(dev, "Skip the deblocking filter", &S::dev_deblock, {0, 1, 2},
              {"Never", "Above 1080p", "Always"},
              "Faster decoding for a little blockiness; above 1080p it is scaled away");
    dev.add_header("Hardware decoding (experimental)");
    add_flag(dev, "Convert on the GPU", &S::dev_gpu_convert,
             "Hardware pictures go to the screen as they leave the decoder and the GPU makes "
             "the colours: no CPU conversion. Applies to the next video");
    add_steps(dev, "Decoder depth", &S::dev_hw_depth, {1, 2}, {"1 picture", "2 pictures"},
              "2: the decoder starts the next picture before the last is out (untested on this "
              "console; 1 if a video will not play). Applies to the next video");
    dev.add_header("Diagnostics");
    dev.add_action(kRunDiagnostics, "System health and diagnostics").description =
        "View live system metrics and network tests. Triangle uploads the report for sharing.";
    add_flag(dev, "Show log on screen", &S::dev_log,
             "The log's last lines on the player and on an empty Home");
    dev.add_action(kDevClearThumbs, "Clear saved thumbnails").description =
        "Remove cached images from disk. Accounts, settings and history stay.";
    dev.add_action(kDevClearCache, "Clear saved feeds").description =
        "Home, Subscriptions and History load fresh at the next start";
    dev.add_action(kDevClearSearches, "Clear search history").description =
        "This account's past searches (the suggestions above the keyboard)";
    ui::FormRow &reset = dev.add_action(kDevReset, "Reset all settings");
    reset.description = "Every setting back to its default; accounts and history stay";
    reset.danger = true;

    tiles_.push_back({"Network test", Icon::network, nullptr, kNetTest});
    add_tile("Updates", Icon::updates);
    rebuild_updates();
    tiles_.push_back({"About", Icon::about, nullptr, kAbout});
}

void SettingsScreen::add_flag(ui::Form &form, const char *label, bool Settings::*flag,
                              const char *description)
{
    Binding binding;
    binding.id = next_binding_id_++;
    binding.flag = flag;
    ui::FormRow &row = form.add_toggle(binding.id, label, context_.settings.*flag);
    if (description != nullptr)
        row.description = description;
    bindings_.push_back(std::move(binding));
}

void SettingsScreen::add_steps(ui::Form &form, const char *label, int Settings::*number,
                               std::vector<int> values, std::vector<std::string> labels,
                               const char *description)
{
    Binding binding;
    binding.id = next_binding_id_++;
    binding.number = number;
    int index = 0;
    for (std::size_t i = 0; i < values.size(); ++i)
        if (values[i] == context_.settings.*number)
            index = static_cast<int>(i);
    ui::FormRow &row =
        form.add_stepper(binding.id, label, index, 0, static_cast<int>(values.size()) - 1, 1);
    row.stepper.format = [labels](int value) -> std::string
    {
        if (value < 0 || value >= static_cast<int>(labels.size()))
            return {};
        return labels[static_cast<std::size_t>(value)];
    };
    if (description != nullptr)
        row.description = description;
    binding.values = std::move(values);
    bindings_.push_back(std::move(binding));
}

void SettingsScreen::add_raw_steps(ui::Form &form, const char *label, int *value,
                                   std::vector<int> values, std::vector<std::string> labels,
                                   const char *description)
{
    Binding binding;
    binding.id = next_binding_id_++;
    binding.raw = value;
    int index = 0;
    for (std::size_t i = 0; i < values.size(); ++i)
        if (values[i] == *value)
            index = static_cast<int>(i);
    ui::FormRow &row =
        form.add_stepper(binding.id, label, index, 0, static_cast<int>(values.size()) - 1, 1);
    row.stepper.format = [labels](int step) -> std::string
    {
        if (step < 0 || step >= static_cast<int>(labels.size()))
            return {};
        return labels[static_cast<std::size_t>(step)];
    };
    if (description != nullptr)
        row.description = description;
    binding.values = std::move(values);
    bindings_.push_back(std::move(binding));
}

void SettingsScreen::add_button_toggle(ui::Form &form, int button)
{
    Binding binding;
    binding.id = next_binding_id_++;
    binding.button = button;
    form.add_toggle(binding.id, Settings::kPlayerButtonNames[button],
                    context_.settings.button_shown(button));
    bindings_.push_back(std::move(binding));
}

void SettingsScreen::set_buttons(int hidden)
{
    context_.settings.hidden_buttons = hidden;
    context_.settings_changed = true;
    for (const Binding &binding : bindings_)
        if (binding.button >= 0)
            form().set_toggle(binding.id, context_.settings.button_shown(binding.button));
}

void SettingsScreen::add_section(ui::Form &form, int section)
{
    Binding binding;
    binding.id = next_binding_id_++;
    binding.section = section;
    form.add_toggle(binding.id, Settings::kSectionNames[section],
                    !context_.settings.section_hidden(section));
    bindings_.push_back(std::move(binding));
}

bool SettingsScreen::apply_binding(int id)
{
    for (const Binding &binding : bindings_)
    {
        if (binding.id != id)
            continue;
        Settings &settings = context_.settings;
        if (binding.button >= 0)
        {
            const int bit = 1 << binding.button;
            if (form().toggle_value(id))
                settings.hidden_buttons &= ~bit;
            else
                settings.hidden_buttons |= bit;
        }
        else if (binding.section >= 0)
        {
            const std::uint32_t bit = 1u << binding.section;
            if (form().toggle_value(id))
                settings.hidden_sections &= ~bit;
            else
                settings.hidden_sections |= bit;
        }
        else if (binding.flag != nullptr)
            settings.*binding.flag = form().toggle_value(id);
        else if (binding.raw != nullptr)
        {
            const int index = form().stepper_value(id);
            if (index >= 0 && index < static_cast<int>(binding.values.size()))
                *binding.raw = binding.values[static_cast<std::size_t>(index)];
        }
        else if (binding.number != nullptr)
        {
            const int index = form().stepper_value(id);
            if (index >= 0 && index < static_cast<int>(binding.values.size()))
                settings.*binding.number = binding.values[static_cast<std::size_t>(index)];
        }
        context_.settings_changed = true;
        return true;
    }
    return false;
}

void SettingsScreen::rebuild_accounts()
{
    const std::vector<yt::Service::AccountInfo> accounts = context_.service.saved_accounts();
    std::string key = context_.service.signed_in() ? "in" : "out";
    for (const auto &account : accounts)
        key += "|" + account.name + (account.active ? "*" : "");
    if (key == accounts_key_ && tiles_[0].form != nullptr)
        return;
    accounts_key_ = key;
    auto form = std::make_unique<ui::Form>();
    form->style.theme = youtube_theme();
    form->style.row_height = 82.f;
    form->style.header_size = 22.f;
    form->style.description_size = 23.f;
    form->style.padding = 36.f;
    form->style.gap = 14.f;
    form->style.theme.radius = 18.f;
    form->style.theme.accent = gfx::Color::rgb(0xff7185);
    form->style.theme.surface = gfx::Color::rgb(0x201e2e);
    form->set_bounds({665.f, 199.f, 1054.f, 734.f});
    form->add_header("Accounts on this console");
    for (std::size_t i = 0; i < accounts.size(); ++i)
    {
        const auto &account = accounts[i];
        const std::string name =
            account.name.empty() ? "Account " + std::to_string(i + 1) : account.name;
        ui::FormRow &row = form->add_action(kAccountBase + static_cast<int>(i),
                                            account.active ? name + "  (current)" : name);
        row.description = account.active ? "Signed in now" : "Switch to this account";
    }
    if (!context_.service.signed_in() && accounts.empty())
        form->add_action(kSignIn, "Sign in").description =
            "Scan the code with your phone: the sign-in page opens with it filled in";
    else
    {
        ui::FormRow &add = form->add_action(kAddAccount, "Add account");
        add.description = accounts.size() >= kMaxAccounts
                              ? "Up to 3 accounts: sign one out first"
                              : "Sign in one more account; switch between them here";
        add.disabled = accounts.size() >= kMaxAccounts;
    }
    form->add_action(kSaveAccount, "Back up account").description =
        "Write a token copy into the app folder";
    form->add_action(kSignOut, "Sign out").description =
        accounts.size() > 1 ? "Remove the current account; the next one takes over"
                            : "Remove the account from this console";
    const bool showing = open_ == 0;
    tiles_[0].form = std::move(form);
    if (showing)
    {
        tiles_[0].form->enter();
        tiles_[0].form->set_active(true);
    }
}

namespace
{

// A release's notes as short lines: markdown marks and links dropped, long
// paragraphs wrapped.
std::vector<std::string> note_lines(const std::string &notes)
{
    constexpr std::size_t kWidth = 72;
    constexpr std::size_t kMaxLines = 40;
    std::vector<std::string> out;
    std::size_t at = 0;
    while (at <= notes.size() && out.size() < kMaxLines)
    {
        std::size_t end = notes.find('\n', at);
        if (end == std::string::npos)
            end = notes.size();
        std::string line = notes.substr(at, end - at);
        at = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' '))
            line.pop_back();
        if (line.find("Full Changelog") != std::string::npos ||
            line.find("http") != std::string::npos)
            continue;
        std::size_t start = line.find_first_not_of(" #*-");
        const bool bullet = !line.empty() && (line[0] == '-' || line[0] == '*');
        if (start == std::string::npos)
            continue;
        line = line.substr(start);
        std::string prefix = bullet ? "\xE2\x80\xA2 " : "";
        while (!line.empty() && out.size() < kMaxLines)
        {
            std::size_t cut = line.size();
            if (cut > kWidth)
            {
                cut = line.rfind(' ', kWidth);
                if (cut == std::string::npos || cut == 0)
                    cut = kWidth;
            }
            out.push_back(prefix + line.substr(0, cut));
            line = cut < line.size()
                       ? line.substr(line.find_first_not_of(' ', cut) == std::string::npos
                                         ? line.size()
                                         : line.find_first_not_of(' ', cut))
                       : std::string();
            prefix = bullet ? "   " : "";
        }
    }
    return out;
}

} // namespace

void SettingsScreen::rebuild_updates()
{
    ui::Form *form = nullptr;
    int index = -1;
    for (std::size_t i = 0; i < tiles_.size(); ++i)
        if (tiles_[i].icon == Icon::updates)
        {
            form = tiles_[i].form.get();
            index = static_cast<int>(i);
        }
    if (form == nullptr)
        return;
    const yt::update::Snapshot snapshot = yt::update::snapshot();
    if (snapshot.revision == updates_form_revision_)
        return;
    updates_form_revision_ = snapshot.revision;
    const int focus = form->focus();
    form->clear();

    using yt::update::State;
    form->add_value(kUpdateVersion, "This version",
                    snapshot.current_version.empty() ? std::string("unknown")
                                                     : snapshot.current_version);
    std::string status;
    switch (snapshot.state)
    {
    case State::checking:
        status = "Checking...";
        break;
    case State::up_to_date:
        status = "Up to date";
        break;
    case State::available:
        status = snapshot.latest_version + " is out";
        break;
    case State::downloading:
        status = "Downloading";
        break;
    case State::staged:
        status = "Ready";
        break;
    case State::failed:
        status = "Check failed";
        break;
    case State::no_release:
        status = "No release yet";
        break;
    default:
        break;
    }
    ui::FormRow &check = form->add_action(kCheckUpdates, "Check GitHub releases");
    check.text=status;
    check.description="Install the PS5 ZIP from github.com/vexashen/TyzenTube/releases";
    const bool newer = snapshot.state == State::available || snapshot.state == State::downloading ||
                       snapshot.state == State::staged;
    form->add_header(snapshot.latest_version.empty()
                         ? std::string("Changelog")
                         : (newer ? "What's new in " : "Changelog: ") + snapshot.latest_version);
    const std::vector<std::string> lines = note_lines(snapshot.notes);
    if (lines.empty())
        form->add_value(kUpdateNoteBase,
                        snapshot.latest_version.empty() ? "Check for updates to see the notes"
                                                        : "No notes for this release",
                        {});
    for (std::size_t i = 0; i < lines.size(); ++i)
        form->add_value(kUpdateNoteBase + static_cast<int>(i), lines[i], {});
    if (open_ == index)
        form->set_focus(std::clamp(focus, 0, form->row_count() - 1));
}

void SettingsScreen::refresh_remote()
{
    ui::Form *form = nullptr;
    for (Tile &tile : tiles_)
        if (tile.icon == Icon::remote)
            form = tile.form.get();
    if (form == nullptr)
        return;
    std::string code = "Off";
    std::string state = "Off";
    if (context_.settings.remote_control && context_.lounge != nullptr)
    {
        const yt::Lounge::Status status = context_.lounge->status();
        code = clock_ >= code_until_ ? "Hidden"
               : clock_ < next_code_request_ - 2.75f ? "Requesting..."
               : !status.code.empty()   ? status.code
               : status.error.empty() ? "Getting a code..."
                                      : "-";
        state = status.connected
                    ? "Linked" + (status.remote.empty() ? std::string() : ": " + status.remote)
                : !status.error.empty() ? status.error
                                        : "Waiting for a phone";
    }
    if (form->value_text(kRemoteCode) != code)
        form->set_value_text(kRemoteCode, code);
    if (form->value_text(kRemoteStatus) != state)
        form->set_value_text(kRemoteStatus, state);
    if (!context_.settings.remote_control || open_ < 0 ||
        tiles_[static_cast<std::size_t>(open_)].icon != Icon::remote)
        code_until_ = 0.0f;
    form->set_disabled(kRemoteNewCode, !context_.settings.remote_control || clock_ < next_code_request_);
    form->set_disabled(kHideCode, clock_ >= code_until_);
}

void SettingsScreen::enter()
{
    for (auto &tile : tiles_)
        for (const auto &binding : bindings_)
        {
            if (!tile.form || !tile.form->row(binding.id)) continue;
            if(binding.section>=0) tile.form->set_toggle(binding.id,!context_.settings.section_hidden(binding.section));
            if (binding.flag) tile.form->set_toggle(binding.id,context_.settings.*binding.flag);
            if (!binding.number) continue;
            const auto it=std::find(binding.values.begin(),binding.values.end(),context_.settings.*binding.number);
            if (it!=binding.values.end()) tile.form->set_stepper(binding.id,static_cast<int>(it-binding.values.begin()));
        }
    code_until_ = 0.0f;
    open_ = -1;
    about_ = false;
    wants_rail_ = false;
}

void SettingsScreen::apply(int id, ui::Feedback &feedback)
{
    if (apply_binding(id))
        return;
    switch (id)
    {
    case kCodecAvc:
    case kCodecVp9:
    case kCodecAv1:
    {
        const bool on = form().toggle_value(id);
        const int enabled = (context_.settings.codec_avc ? 1 : 0) +
                            (context_.settings.codec_vp9 ? 1 : 0) +
                            (context_.settings.codec_av1 ? 1 : 0);
        // Turning off the last enabled codec must not stick.
        if (!on && enabled <= 1)
        {
            form().set_toggle(id, true);
            context_.toasts.push(ui::StatusKind::warning, "At least one codec must stay enabled");
            ui::play_cue(feedback, form().style, form().style.sounds.refuse);
            return;
        }
        if (id == kCodecAvc)
            context_.settings.codec_avc = on;
        else if (id == kCodecVp9)
            context_.settings.codec_vp9 = on;
        else
            context_.settings.codec_av1 = on;
        context_.settings_changed = true;
        break;
    }
    case kMaxHeight:
        context_.settings.max_height = index_to_height(form().stepper_value(id));
        context_.settings_changed = true;
        break;
    case kDecodeMode:
    {
        const yt::DecodeMode mode = index_to_decode_mode(form().stepper_value(id));
        context_.settings.decode_mode = mode;
        if (ui::FormRow *row = form().row(kDecodeMode))
            row->description = decode_mode_description(mode);
        context_.settings_changed = true;
        break;
    }
    case kHaptics:
        context_.settings.haptics = form().toggle_value(id);
        context_.settings_changed = true;
        break;
    case kSbEnabled:
        context_.settings.sb_enabled = form().toggle_value(id);
        context_.settings_changed = true;
        break;
    case kSbMode:
        context_.settings.sb_mode = form().stepper_value(id);
        if (ui::FormRow *row = form().row(kSbMode))
            row->description = sb_mode_description(context_.settings.sb_mode);
        context_.settings_changed = true;
        break;
    case kSbScope:
        context_.settings.sb_scope = form().stepper_value(id);
        if (ui::FormRow *row = form().row(kSbScope))
            row->description = sb_scope_description(context_.settings.sb_scope);
        context_.settings_changed = true;
        break;
    default:
        break;
    }
}

void SettingsScreen::activate(int id)
{
    if(id>=kExportProfile && id<=kResetOrder){
        context_.nav.profile_action=id-kExportProfile+1;
        return;
    }
    if (id >= kAccountBase)
    {
        const int index = id - kAccountBase;
        const auto accounts = context_.service.saved_accounts();
        if (index >= 0 && index < static_cast<int>(accounts.size()) &&
            !accounts[static_cast<std::size_t>(index)].active)
            context_.nav.switch_account = index;
        return;
    }
    if (id == kAddAccount)
    {
        if (context_.service.saved_accounts().size() >= kMaxAccounts)
            context_.toasts.push(ui::StatusKind::warning, "Up to 3 accounts", "Sign one out first");
        else
            context_.nav.add_account = true;
        return;
    }
    if (id == kSignIn)
    {
        if (context_.service.signed_in())
            context_.toasts.push(ui::StatusKind::info, "Already signed in");
        else
            context_.nav.start_login = true;
        return;
    }
    if (id == kAbout)
    {
        about_ = true;
        return;
    }
    if (id == kSaveAccount)
    {
        // The sandbox copy in /download0 survives reboots and re-jailbreaks;
        // this writes the second copy the user can carry to a new install.
        std::string where;
        if (!context_.service.signed_in())
            context_.toasts.push(ui::StatusKind::warning, "Not signed in");
        else if (context_.service.export_token(&where))
            context_.toasts.push(ui::StatusKind::success, "Account backed up", where);
        else
            context_.toasts.push(ui::StatusKind::warning, "Copy not possible", where);
        return;
    }
    if (id == kBackupSettings)
    {
        context_.nav.backup_settings = true;
        return;
    }
    if (id == kShareLog)
    {
        context_.nav.show_log_qr = true;
        return;
    }
    if (id == kRunDiagnostics)
    {
        context_.nav.run_diagnostics = true;
        return;
    }
    if (id == kDevClearThumbs)
    {
        const bool queued = context_.thumbs.purge_disk_cache();
        context_.toasts.push(ui::StatusKind::info, queued ? "Clearing saved thumbnails" :
                            "Thumbnail storage is unavailable", {}, 2.0f);
        return;
    }
    if (id == kDevClearCache)
    {
        context_.service.clear_feed_cache();
        context_.toasts.push(ui::StatusKind::info, "Saved feeds cleared", {}, 2.0f);
        return;
    }
    if (id == kButtonsAll || id == kButtonsFew || id == kButtonsNone)
    {
        // "Just a few": quality (0), captions (5), info (8), comments (9).
        constexpr int kAll = (1 << Settings::kPlayerButtonCount) - 1;
        constexpr int kFew = kAll & ~((1 << 0) | (1 << 5) | (1 << 8) | (1 << 9));
        set_buttons(id == kButtonsAll ? 0 : id == kButtonsFew ? kFew : kAll);
        context_.toasts.push(ui::StatusKind::info, "Player buttons",
                             id == kButtonsAll   ? "Every button shown"
                             : id == kButtonsFew ? "Just a few shown"
                                                 : "All hidden",
                             2.0f);
        return;
    }
    if (id == kDevClearSearches)
    {
        context_.service.clear_search_history();
        context_.toasts.push(ui::StatusKind::info, "Search history cleared", {}, 2.0f);
        return;
    }
    if (id == kDevReset)
    {
        context_.nav.reset_settings = true;
        return;
    }
    if (id >= kCinemaPreset && id <= kQuietPreset)
    {
        Settings &s = context_.settings;
        if (id <= kLargePreset)
            apply_layout(s, id == kCinemaPreset ? LayoutPreset::cinema :
                id == kCompactPreset ? LayoutPreset::compact : LayoutPreset::large);
        else
        {
            apply_skips(s, id == kSponsorsPreset ? SkipPreset::sponsors :
                id == kAskPreset ? SkipPreset::ask : SkipPreset::quiet);
            form().set_toggle(kSbEnabled, true);
        }
        for (const auto &binding : bindings_)
        {
            if (form().row(binding.id) == nullptr) continue;
            if (binding.flag) form().set_toggle(binding.id, s.*binding.flag);
            if (!binding.raw && !binding.number) continue;
            const int value = binding.raw ? *binding.raw : s.*binding.number;
            const auto it = std::find(binding.values.begin(),binding.values.end(),value);
            if (it != binding.values.end())
                form().set_stepper(binding.id, static_cast<int>(it-binding.values.begin()));
        }
        context_.settings_changed = true;
        context_.toasts.push(ui::StatusKind::success, id <= kLargePreset ? "Layout applied" : "SponsorBlock updated",
                             "Fine-tune the options below", 2.0f);
        return;
    }
    if (id == kHideCode)
    {
        code_until_ = 0.0f;
        return;
    }
    if (id == kRemoteNewCode)
    {
        if (clock_ < next_code_request_) return;
        next_code_request_ = clock_ + 3.0f;
        code_until_ = clock_ + 120.0f;
        context_.nav.new_tv_code = true;
        return;
    }
    if (id == kRestoreSettings)
    {
        context_.nav.restore_settings = true;
        return;
    }
    if (id == kSbClearExcluded)
    {
        const std::size_t count = context_.sb_excluded.size();
        context_.sb_excluded.clear();
        context_.sb_excluded_changed = true;
        context_.toasts.push(ui::StatusKind::info, "SponsorBlock",
                             count == 0 ? std::string("No channels were excluded")
                                        : std::to_string(count) + " channels skip again",
                             2.5f);
        return;
    }
    if (id == kNetTest)
    {
        context_.toasts.push(ui::StatusKind::info, "Network test running",
                             "Results appear one by one", 4.0f);
        start_net_test();
        return;
    }
    if (id == kInstallUpdate)
    {
        context_.nav.install_update = true;
        return;
    }
    if (id == kCheckUpdates)
    {
        // The check runs in the background; update() reports how it settled.
        update_watching_=true;
        update_watch_revision_ = yt::update::revision();
        yt::update::check();
        return;
    }
    if (id != kSignOut)
        return;
    const bool was_signed_in = context_.service.signed_in();
    context_.nav.sign_out = true;
    context_.toasts.push(ui::StatusKind::info, was_signed_in ? "Signed out" : "Not signed in");
}

void SettingsScreen::update_grid(const InputFrame &input, ui::Feedback &feedback)
{
    const int count = static_cast<int>(tiles_.size());
    const int column = focus_ % kColumns;
    int next = focus_;
    switch (input.nav)
    {
    case Direction::left:
        if (column == 0)
        {
            wants_rail_ = true;
            return;
        }
        next = focus_ - 1;
        break;
    case Direction::right:
        next = focus_ + 1;
        break;
    case Direction::up:
        next = focus_ - kColumns;
        break;
    case Direction::down:
        next = std::min(focus_ + kColumns, count - 1);
        break;
    default:
        break;
    }
    if (next != focus_)
    {
        if (next >= 0 && next < count && (input.nav != Direction::right || next % kColumns != 0))
        {
            focus_ = next;
            feedback.play(audio::Cue::focus);
        }
        else
            feedback.play(audio::Cue::error);
        return;
    }
    if (!input.is_pressed(Action::confirm) || focus_ < 0 || focus_ >= count)
        return;
    feedback.play(audio::Cue::select);
    Tile &tile = tiles_[static_cast<std::size_t>(focus_)];
    if (tile.form == nullptr)
    {
        activate(tile.action);
        return;
    }
    open_ = focus_;
    if (tile.icon == Icon::accounts)
        rebuild_accounts();
    form().enter();
    form().set_active(true);
}

void SettingsScreen::update(const InputFrame &input, float dt, ui::Feedback &feedback)
{
    clock_ += dt;
    wants_rail_ = false;
    if (open_ == 0)
        rebuild_accounts(); // a switch or a new sign-in changes the list
    if (about_)
    {
        if (input.is_pressed(Action::back))
            about_ = false;
    }
    else if (open_ < 0)
        update_grid(input, feedback);
    else
    {
        switch (form().handle(input, feedback))
        {
        case ui::Event::changed:
            apply(form().changed_id(), feedback);
            break;
        case ui::Event::activated:
            activate(form().changed_id());
            break;
        case ui::Event::cancelled:
            open_ = -1; // Circle: back to the tiles
            break;
        default:
            break;
        }
        if (open_ >= 0)
            form().update(dt);
    }

    refresh_remote();
    rebuild_updates();

    {
        std::vector<std::pair<std::string, std::string>> done;
        {
            std::lock_guard<std::mutex> lock(net_test().mutex);
            done.swap(net_test().results);
        }
        for (auto &result : done)
        {
            const bool ok = result.second.starts_with("OK");
            context_.toasts.push(ok ? ui::StatusKind::success : ui::StatusKind::danger,
                                 result.first, result.second, 15.0f);
        }
    }

    if (!update_watching_)
        return;
    const std::uint64_t revision = yt::update::revision();
    if (revision == update_watch_revision_)
        return;
    update_watch_revision_ = revision;
    const yt::update::Snapshot snapshot = yt::update::snapshot();
    switch (snapshot.state)
    {
    case yt::update::State::idle:
    case yt::update::State::checking:
        break; // still working
    case yt::update::State::up_to_date:
        update_watching_ = false;
        context_.toasts.push(ui::StatusKind::success, "Up to date",
                             snapshot.current_version.empty()
                                 ? std::string("This is the newest version")
                                 : "Version " + snapshot.current_version);
        break;
    case yt::update::State::no_release:
        // The repository has no published release yet: nothing to update to, and
        // nothing to retry - report it once, like "up to date".
        update_watching_ = false;
        context_.toasts.push(ui::StatusKind::success, "No release published yet",
                             "Nothing to update to");
        break;
    case yt::update::State::available:
        update_watching_ = false;
        context_.toasts.push(ui::StatusKind::info, "Update available",
                             "Version " + snapshot.latest_version);
        break;
    case yt::update::State::failed:
        update_watching_ = false;
        context_.toasts.push(ui::StatusKind::warning, "Update check failed", snapshot.error);
        break;
    default: // downloading or staged: the app's own card owns that
        update_watching_ = false;
        break;
    }
}

namespace
{

// SmartTube's settings tiles (assets/icons, MIT, yuliskov).
const char *icon_name(SettingsScreen::Icon icon)
{
    switch (icon)
    {
    case SettingsScreen::Icon::accounts:
        return "set_account";
    case SettingsScreen::Icon::player:
        return "set_player";
    case SettingsScreen::Icon::sponsorblock:
        return "set_block";
    case SettingsScreen::Icon::main_ui:
        return "set_main_ui";
    case SettingsScreen::Icon::subtitles:
        return "set_subtitles";
    case SettingsScreen::Icon::search:
        return "set_search";
    case SettingsScreen::Icon::general:
        return "set_general";
    case SettingsScreen::Icon::remote:
        return "set_remote";
    case SettingsScreen::Icon::developer:
        return "stats";
    case SettingsScreen::Icon::network:
        return "set_network";
    case SettingsScreen::Icon::updates:
        return "set_updates";
    case SettingsScreen::Icon::about:
        return "set_about";
    }
    return "set_general";
}

} // namespace

void SettingsScreen::draw_icon(gfx::DrawList &list, Icon icon, const gfx::Rect &box) const
{
    const gfx::Color ink = gfx::Color::rgb(0xffffff);
    const gfx::Color hole = gfx::Color::rgb(0x1e1e1e);
    const float cx = box.cx();
    const float cy = box.cy();
    const float s = box.w * 0.5f;
    switch (icon)
    {
    case Icon::accounts: // a white square with a person cut out
        list.rounded_rect({cx - s, cy - s, s * 2.0f, s * 2.0f}, 6.0f, ink);
        list.circle(cx, cy - s * 0.25f, s * 0.32f, hole);
        list.rounded_rect({cx - s * 0.62f, cy + s * 0.2f, s * 1.24f, s * 0.6f}, s * 0.3f, hole);
        list.rounded_rect({cx - s * 0.62f, cy + s * 0.5f, s * 1.24f, s * 0.3f}, 0.0f, hole);
        break;
    case Icon::player: // a clapperboard
        list.rounded_rect({cx - s, cy - s * 0.35f, s * 2.0f, s * 1.25f}, 6.0f, ink);
        list.rounded_rect({cx - s, cy - s * 0.85f, s * 2.0f, s * 0.38f}, 4.0f, ink);
        for (int i = 0; i < 4; ++i)
        {
            const float x = cx - s * 0.7f + static_cast<float>(i) * s * 0.5f;
            list.line(x, cy - s * 0.85f, x + s * 0.22f, cy - s * 0.47f, s * 0.12f, hole);
        }
        break;
    case Icon::sponsorblock: // a shield with a play mark
        list.rounded_rect({cx - s * 0.8f, cy - s, s * 1.6f, s * 1.1f}, 10.0f, ink);
        list.triangle({cx - s * 0.8f, cy + s * 0.05f, s * 1.6f, s * 0.95f}, ink, 0.0f, 3.14159265f);
        list.triangle({cx - s * 0.22f, cy - s * 0.42f, s * 0.6f, s * 0.6f}, hole, 0.0f, 1.5707963f);
        break;
    case Icon::main_ui:
    case Icon::subtitles:
    case Icon::search:
    case Icon::general: // a gear
        for (int i = 0; i < 8; ++i)
        {
            const float angle = static_cast<float>(i) * 0.785398f;
            list.line(cx, cy, cx + std::cos(angle) * s * 0.95f, cy + std::sin(angle) * s * 0.95f,
                      s * 0.36f, ink);
        }
        list.circle(cx, cy, s * 0.72f, ink);
        list.circle(cx, cy, s * 0.3f, hole);
        break;
    case Icon::developer: // a bug: an oval body with legs
        list.circle(cx, cy + s * 0.15f, s * 0.6f, ink);
        list.circle(cx, cy - s * 0.55f, s * 0.3f, ink);
        for (int i = -1; i <= 1; ++i)
        {
            list.line(cx - s * 0.5f, cy + s * 0.15f + i * s * 0.35f, cx - s * 0.95f,
                      cy + s * 0.05f + i * s * 0.45f, s * 0.1f, ink);
            list.line(cx + s * 0.5f, cy + s * 0.15f + i * s * 0.35f, cx + s * 0.95f,
                      cy + s * 0.05f + i * s * 0.45f, s * 0.1f, ink);
        }
        break;
    case Icon::remote: // a screen with cast waves in its corner
        list.rounded_rect({cx - s, cy - s * 0.7f, s * 2.0f, s * 1.4f}, 6.0f, ink);
        list.rounded_rect({cx - s * 0.82f, cy - s * 0.52f, s * 1.64f, s * 1.04f}, 3.0f, hole);
        list.ring(cx - s * 0.82f, cy + s * 0.52f, s * 0.6f, s * 0.12f, ink);
        list.circle(cx - s * 0.82f, cy + s * 0.52f, s * 0.18f, ink);
        break;
    case Icon::network: // a globe
        list.ring(cx, cy, s * 0.9f, s * 0.12f, ink);
        list.ring(cx, cy, s * 0.42f, s * 0.1f, ink);
        list.line(cx - s * 0.9f, cy, cx + s * 0.9f, cy, s * 0.1f, ink);
        list.line(cx, cy - s * 0.9f, cx, cy + s * 0.9f, s * 0.1f, ink);
        break;
    case Icon::updates: // a cloud with an arrow up
        list.circle(cx - s * 0.45f, cy + s * 0.1f, s * 0.42f, ink);
        list.circle(cx + s * 0.05f, cy - s * 0.2f, s * 0.55f, ink);
        list.circle(cx + s * 0.55f, cy + s * 0.15f, s * 0.38f, ink);
        list.rounded_rect({cx - s * 0.85f, cy + s * 0.1f, s * 1.75f, s * 0.42f}, s * 0.2f, ink);
        list.triangle({cx - s * 0.3f, cy - s * 0.35f, s * 0.6f, s * 0.36f}, hole);
        list.rounded_rect({cx - s * 0.1f, cy - s * 0.02f, s * 0.2f, s * 0.42f}, 0.0f, hole);
        break;
    case Icon::about: // an "i" in a circle
        list.circle(cx, cy, s * 0.9f, ink);
        list.circle(cx, cy - s * 0.42f, s * 0.13f, hole);
        list.rounded_rect({cx - s * 0.1f, cy - s * 0.18f, s * 0.2f, s * 0.68f}, 2.0f, hole);
        break;
    }
}

void SettingsScreen::draw(const Context &context, Frame &frame) const
{
    ui::Canvas canvas{frame.scene, context.fonts, frame.glass_texture, clock_};
    gfx::DrawList &list = canvas.list;
    if (open_ >= 0)
    {
        // One group's options, under its name.
        const Tile &tile = tiles_[static_cast<std::size_t>(open_)];
        const auto coral = gfx::Color::rgb(0xff8395);
        const auto white = gfx::Color::rgb(0xfaf8ff);
        list.gradient_rect_h({0,0,gfx::kVirtualWidth,gfx::kVirtualHeight},0,gfx::Color::rgb(0x181525),gfx::Color::rgb(0x0b0b13));
        list.rounded_rect({612,160,1160,812},32,gfx::Color::rgb(0xffffff,.045f));
        list.rounded_rect({kGridX,202,92,92},26,gfx::Color::rgb(0x69304b));
        const gfx::Rect icon{kGridX+21,223,50,50};
        if (!app::draw_icon(list,icon_name(tile.icon),icon,white)) draw_icon(list,tile.icon,icon);
        ui::text(list,context.fonts.semibold,"SETTINGS",kGridX,355,23,coral);
        ui::paragraph(list,context.fonts.display,tile.label,kGridX,418,46,403,54,white,2);
        if (tile.icon == Icon::accounts)
            ui::text(list,context.fonts.regular,context.service.signed_in() ? "Signed in" : "Not signed in",
                     kGridX,534,25,gfx::Color::rgb(0xccc6dc));
        list.rounded_rect({kGridX,594,354,2},1,white.with_alpha(.12f));
        if (context.settings.swap_confirm)
        {
            list.line(kGridX+5,634,kGridX+23,652,3,coral);
            list.line(kGridX+23,634,kGridX+5,652,3,coral);
        }
        else list.ring(kGridX+14,643,11,2.5f,coral);
        ui::text(list,context.fonts.semibold,"Back to settings",kGridX+45,651,23,white);
        tile.form->draw(canvas);
        return;
    }
    static const std::string version_label=[] {
        const auto raw=yt::update::snapshot().current_version;
        unsigned major=0,minor=0,patch=0;
        if (std::sscanf(raw.c_str(),"%u.%u.%u",&major,&minor,&patch)!=3)
            return std::string("TyzenTube   v1.38.0");
        return "TyzenTube   v"+std::to_string(major)+"."+std::to_string(minor)+"."+std::to_string(patch);
    }();
    const auto coral = gfx::Color::rgb(0xff6176);
    const auto white = gfx::Color::rgb(0xfaf8ff);
    list.gradient_rect_h({0,0,gfx::kVirtualWidth,gfx::kVirtualHeight},0,gfx::Color::rgb(0x16121f),gfx::Color::rgb(0x0b0b13));
    if (about_)
    {
        const gfx::VerbatimText verbatim;
        const auto muted = gfx::Color::rgb(0xc5c1d3);
        const auto &f = context.fonts;
        list.gradient_rect_h({160,145,504,790},36,gfx::Color::rgb(0x361c32),gfx::Color::rgb(0x211929));
        app::draw_icon(list,"logo",{210,208,112,112},white);
        ui::text(list,f.semibold,"ABOUT",216,389,22,coral);
        ui::text(list,f.display,"TyzenTube",214,464,61,white);
        ui::text(list,f.semibold,version_label.substr(version_label.find('v')),216,516,28,coral);
        ui::paragraph(list,f.regular,"An independent YouTube client for PS5 homebrew.",216,604,27,394,38,muted,3);
        ui::text(list,f.semibold,"github.com/vexashen/TyzenTube",216,774,23,white);
        ui::text(list,f.regular,"GPL-3.0-or-later",216,816,23,muted);
        ui::text(list,f.semibold,"Credits",722,208,46,white);
        const auto credit = [&](float y, const char *role, const char *detail) {
            ui::text(list,f.semibold,role,722,y,23,coral);
            ui::paragraph(list,f.regular,detail,722,y+35,24,1030,29,white,2);
        };
        credit(279,"PS5 client","ytps5-sponsorblock by animatian112, based on ytps5 by haasele");
        credit(385,"Native interface and graphics","BlackBearReloaded and contributors · ps5-homebrew-ui, ps5-opengl and boilerplate");
        credit(491,"Design and icons","SmartTube icons by yuliskov (MIT) · Inspiration from VacuumTube by shy1132 (MIT)");
        credit(597,"Playback","FFmpeg, QuickJS-ng and the yt-dlp EJS project");
        credit(703,"Community services","SponsorBlock by Ajay Ramachandran (data CC BY-NC-SA 4.0), DeArrow and Return YouTube Dislike");
        credit(809,"Artwork and typography","Twemoji (CC BY 4.0), Inter, Google Sans Flex and Noto Sans");
        ui::text(list,f.regular,"Full credits and licenses are in the app’s notices folder.",722,925,23,muted);
        ui::prompts(list,f.semibold,context.settings.swap_confirm,{{ui::ActionKey::back,"Back to Settings"}},
                 160,1004,24,white);
        return;
    }
    list.rounded_rect({kGridX,96,8,51},4,coral);
    ui::text(list,context.fonts.display,"Settings",kGridX+30,140,51,white);
    ui::text(list,context.fonts.semibold,version_label,kGridX+480,134,25,coral,gfx::Align::right);
    static constexpr const char *notes[] = {
        "Profiles and sign-in", "Appearance and navigation", "Video and audio",
        "Caption style and language", "Startup and behavior", "Search preferences",
        "Segments and skipping", "Control from another device", "Logs and diagnostics",
        "Connection diagnostics", "Version and release information", "Credits and licenses"};
    for (std::size_t i = 0; i < tiles_.size(); ++i)
    {
        const int index = static_cast<int>(i);
        const float x = kGridX + static_cast<float>(index % kColumns) * (kTileW + kTileGap);
        const float y = kGridY + static_cast<float>(index / kColumns) * (kTileH + kTileGap);
        const bool focused = index == focus_;
        const gfx::Rect tile{x, y, kTileW, kTileH};
        if (focused)
            list.gradient_rect_h(tile,22,gfx::Color::rgb(0x702d46),gfx::Color::rgb(0x382037));
        else
            list.rounded_rect(tile,22,gfx::Color::rgb(0x201e2d));
        if (focused) list.rounded_rect({x,y+18,6,80},3,coral);
        list.rounded_rect({x+32,y+19,78,78},25,focused ? coral : gfx::Color::rgb(0x303040));
        const gfx::Rect art{x+49,y+36,44,44};
        if (!app::draw_icon(list, icon_name(tiles_[i].icon), art, white))
            draw_icon(list, tiles_[i].icon, art);
        ui::text(list,context.fonts.semibold,tiles_[i].label,x+140,y+52,30,white);
        if (i < sizeof(notes)/sizeof(notes[0]))
            ui::text(list,context.fonts.regular,notes[i],x+140,y+87,23,gfx::Color::rgb(0xc9c6d6));
        if (focused)
        {
            list.line(x+kTileW-62,y+46,x+kTileW-50,y+58,4,coral);
            list.line(x+kTileW-50,y+58,x+kTileW-62,y+70,4,coral);
        }
    }
}

std::span<const TourStep> SettingsScreen::tour() const
{
    return kTour;
}

std::unique_ptr<Screen> make_settings_screen(Context &context)
{
    return std::make_unique<SettingsScreen>(context);
}

} // namespace hui::app
