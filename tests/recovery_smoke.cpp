// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/recovery.hpp"
#include "app/playback_end.hpp"
#include <cassert>
int main() {
 using namespace hui::app;
 static_assert(recovery_height(2160)==1080 && recovery_height(1440)==1080);
 static_assert(recovery_height(1080)==720 && recovery_height(720)==480);
 static_assert(recovery_height(480)==360 && recovery_height(360)==360);
 for(int h=1;h<=4320;h++) assert(recovery_height(h)>0 && recovery_height(h)<=h);
 StreamRetries r;
 assert(r.take("a") && r.take("a") && !r.take("a"));
 assert(r.take("b") && r.used()==1);
 r.reset(); assert(r.used()==0);
 assert(ended_early("timeout",45,90));
 assert(!ended_early("",88,90));
}
