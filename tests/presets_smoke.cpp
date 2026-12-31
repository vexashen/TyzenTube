// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/presets.hpp"
#include <cassert>
int main(){
 using namespace hui; using namespace hui::app;
 for(auto layout : {LayoutPreset::cinema, LayoutPreset::compact, LayoutPreset::large})
 for(auto mode : {SkipPreset::sponsors, SkipPreset::ask, SkipPreset::quiet}){
   Settings settings,roundtrip;
   assert(settings.focus_preload);
   settings.focus_preload = mode == SkipPreset::ask;
   settings.performance_monitor = mode != SkipPreset::ask;
   settings.sb_enabled=false;
   settings.sb_act[8]=0;
   settings.sb_act[9]=4;
   settings.sb_stats=false;
   settings.remote_control=false;
   apply_layout(settings,layout);
   apply_skips(settings,mode);
   assert(decode_settings(encode_settings(settings),&roundtrip));
   assert(roundtrip.focus_preload == settings.focus_preload);
   assert(roundtrip.performance_monitor == settings.performance_monitor);
   assert(roundtrip.grid_columns==(layout==LayoutPreset::compact?5:layout==LayoutPreset::large?3:4));
   assert(roundtrip.title_lines==6-roundtrip.grid_columns);
   assert(roundtrip.ui_layout==(layout==LayoutPreset::compact?0:1));
   assert(roundtrip.sb_enabled && !roundtrip.sb_stats && !roundtrip.remote_control);
   assert(roundtrip.sb_act[8]==0 && roundtrip.sb_act[9]==4);
   for(int i=0;i<8;i++)
      assert(roundtrip.sb_act[i]==(mode==SkipPreset::ask?3:mode==SkipPreset::quiet?(i==7?0:1):(i==0?2:0)));
 }
}
