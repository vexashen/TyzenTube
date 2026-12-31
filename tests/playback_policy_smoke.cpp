// SPDX-License-Identifier: GPL-3.0-or-later
#include "yt/playback_policy.hpp"
#include "yt/codec.hpp"
#include <cassert>
namespace yt::log { void line(const char*,...) {} }
int main()
{
    using namespace yt;
    CodecChoice choice;
    choice.decode=DecodeMode::hardware;
    choice.max_height=2160;
    choice.exact_height=2160;
    choice.exact_itag=313;
    choice.audio_track="sv";
    Format ultra;
    ultra.url="sample";
    ultra.height=2160; ultra.width=3840; ultra.codec=Codec::vp9; ultra.itag=313;
    Format hd=ultra;
    hd.height=1080; hd.width=1920; hd.codec=Codec::avc; hd.itag=137;
    Format lower=hd;
    lower.height=720; lower.width=1280; lower.itag=136;
    std::vector<Format> formats{ultra,hd,lower};
    assert(select_video_format(formats,choice)->itag==313);
    limit_to_software(choice);
    assert(choice.audio_track=="sv" && choice.exact_itag==0 && choice.exact_height==0);
    assert(choice.decode==DecodeMode::software && choice.max_height==1080);
    assert(select_video_format(formats,choice)->itag==137);
    choice.max_height=720;
    limit_to_software(choice);
    assert(select_video_format(formats,choice)->itag==136);
    formats={ultra};
    assert(!select_video_format(formats,choice));
    for (int fps : {24,30,60,120}) {
        FrameHealth health;
        int signals=0;
        for(int i=0;i<fps*11;i++)
            signals+=health.sample(1.0f/fps, i/double(fps), i*5/fps);
        assert(signals==1);
        health={};
        for(int i=0;i<fps*16;i++)
            assert(!health.sample(1.0f/fps, i/double(fps),i<fps?i:fps));
    }
    FrameHealth h;
    for(int i=0;i<26;i++) assert(!h.sample(.25f,i*.25,i));
    assert(!h.sample(.25f,500,40) && !h.warm && !h.strikes);
    assert(!h.sample(.25f,10,5) && !h.warm && !h.strikes);
}
