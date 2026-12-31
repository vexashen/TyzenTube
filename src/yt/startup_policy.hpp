// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "yt/codec.hpp"
#include <algorithm>
#include <chrono>

namespace yt {
// A direct, immediately usable pair can start without collecting every
// alternate answer. A failed open still gets one exhaustive retry.
inline bool quick_pair(const VideoInfo &v, const CodecChoice &pick)
{
    if (v.live || v.live_now || v.preroll_wait_s > 0 || pick.audio_only) return false;
    const auto *picture = select_video_format(v.formats, pick);
    const auto *sound = select_audio_format(v.formats, pick.audio_track);
    if (!picture || !sound) return false;
    if (pick.exact_itag && picture->itag != pick.exact_itag) return false;
    if (pick.exact_height && picture->height != pick.exact_height) return false;
    if (!pick.audio_track.empty() && sound->audio_track_id != pick.audio_track) return false;
    return !picture->ciphered && !sound->ciphered &&
           !picture->url.empty() && !sound->url.empty();
}

inline void prefer_ready(std::vector<VideoInfo> &answers, const CodecChoice &pick)
{
    if (answers.size() < 2 || answers.front().live_now) return;
    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    if (answers.front().available_at_ms <= now) return;
    const auto it = std::find_if(answers.begin()+1, answers.end(),
        [&](const VideoInfo &v) { return quick_pair(v,pick); });
    if (it != answers.end()) std::rotate(answers.begin(), it, it+1);
}

} // namespace yt
