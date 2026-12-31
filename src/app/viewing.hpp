#pragma once
#include "core/settings.hpp"
#include <algorithm>
#include <string>
namespace hui::app {
inline bool valid_profile(const std::string &key)
{
    return key.size()==24 && key.starts_with("UC") &&
        key.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==std::string::npos;
}
inline void copy_legacy(Settings &,const Settings &);
inline void copy_viewing(Settings &dest, const Settings &src)
{
    dest.color_scheme=src.color_scheme;
    dest.home_no_live=src.home_no_live;
    dest.home_no_channels=src.home_no_channels;
    dest.spectrum_style=src.spectrum_style;
    dest.ambient=src.ambient;
    dest.hidden_sections=src.hidden_sections;
    dest.hide_shorts_home=src.hide_shorts_home;
    dest.hide_watched_home=src.hide_watched_home;
    dest.ui_layout=src.ui_layout;
    dest.grid_columns=src.grid_columns;
    dest.title_lines=src.title_lines;
    dest.rounded_cards=src.rounded_cards;
    dest.reduced_motion=src.reduced_motion;
    dest.mini_size=src.mini_size;
    dest.mini_corner=src.mini_corner;
    copy_legacy(dest,src);
}
inline void copy_legacy(Settings &dest,const Settings &src){
    dest.home_order=src.home_order;
    dest.speed_index=src.speed_index;
    dest.playback_mode=src.playback_mode;
    dest.remember_quality=src.remember_quality;
    dest.picked_quality=src.picked_quality;
    dest.seek_seconds=src.seek_seconds;
    dest.subtitle_language=src.subtitle_language;
    dest.subtitle_size=src.subtitle_size;
    dest.subtitle_background=src.subtitle_background;
    dest.subtitle_color=src.subtitle_color;
    dest.video_zoom=src.video_zoom;
    dest.resume=src.resume;
    dest.resume_short=src.resume_short;
}
struct ReplayPoint {
    double back=-1;
    double jump(double now)
    {
        if (back>=0 && now < back) { const auto original=back; back=-1; return original; }
        back=now;
        return std::max(0.,now-10.);
    }
};
}
