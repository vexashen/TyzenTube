#include "app/viewing.hpp"
#include <cassert>
int main() {
 using namespace hui;
 using namespace hui::app;
 Settings guest, user, restored;
 user.home_order=2; user.mini_corner=3; user.mini_size=2; user.ambient=true; user.color_scheme=5;
 user.shortcut_l3=4; user.shortcut_r3=1;
 user.shortcut_touch=5; user.shortcut_square=0;
 user.speed_index=6; user.video_zoom=2; user.subtitle_size=2; user.seek_seconds=20;
 user.picked_quality=720; user.playback_mode=2;
 assert(decode_settings(encode_settings(user),&restored));
 assert(restored.shortcut_l3==4 && restored.shortcut_r3==1 &&
        restored.shortcut_touch==5 && restored.shortcut_square==0);
 Settings other;
 copy_viewing(other,restored);
 assert(restored.mini_corner==3 && restored.mini_size==2 && restored.ambient && restored.color_scheme==5);
 assert(other.home_order==2 && other.color_scheme==5);
 assert(other.shortcut_l3==1 && other.shortcut_r3==2);
 assert(other.speed_index==6 && other.video_zoom==2 && other.picked_quality==720 &&
        other.playback_mode==2 && other.subtitle_size==2 && other.seek_seconds==20);
 copy_viewing(other,guest);
 assert(other.speed_index==guest.speed_index && other.picked_quality==guest.picked_quality);
 assert(valid_profile("UC01234567890123456789_A"));
 assert(!valid_profile("UC01234567890123456789/A") && !valid_profile(""));
 ReplayPoint point;
 assert(point.jump(45)==35 && point.jump(37)==45);
 assert(point.jump(3)==0 && point.jump(1)==3);
 assert(point.jump(12)==2 && point.jump(13)==3);
}
