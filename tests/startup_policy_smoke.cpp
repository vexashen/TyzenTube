// SPDX-License-Identifier: GPL-3.0-or-later
#include "yt/startup_policy.hpp"
#include <cassert>
namespace yt::log { void line(const char*,...) {} }
int main()
{
    using namespace yt;
    CodecChoice pick;
    VideoInfo ready;
    Format audio, video;
    video.url = audio.url = "https://example.invalid/test";
    video.codec = Codec::avc;
    video.width = 1920;
    video.height = 1080;
    video.itag = 137;
    audio.codec = Codec::aac;
    ready.formats = {video, audio};
    assert(quick_pair(ready,pick));
    auto delayed = ready;
    delayed.preroll_wait_s = 8;
    delayed.available_at_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count()+8000;
    std::vector<VideoInfo> answers{delayed,ready};
    prefer_ready(answers,pick);
    assert(!answers.front().preroll_wait_s && answers.back().preroll_wait_s == 8);
    pick.exact_height = 2160;
    assert(!quick_pair(ready,pick));
    pick.exact_height = 0;
    pick.audio_track = "alternate";
    assert(!quick_pair(ready,pick));
    pick.audio_track.clear();
    ready.live_now = true;
    assert(!quick_pair(ready,pick));
    ready.live_now = false;
    ready.formats.pop_back();
    assert(!quick_pair(ready,pick));
    answers = {delayed,ready};
    prefer_ready(answers,pick);
    assert(answers.front().preroll_wait_s == 8);
}
