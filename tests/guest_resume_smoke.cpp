// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/guest_resume.hpp"
#include <cassert>
int main() {
 std::vector<yt::FeedItem> feed;
 for(int i=0;i<20;i++) {
   yt::FeedItem item;
   item.video_id=std::to_string(10000000000LL+i);
   item.length_s=100;
   item.shelf="Recommended";
   item.live=i==0;
   feed.push_back(item);
 }
 feed.insert(feed.begin()+4,feed[3]);
 hui::app::guest_resume(feed,[](const std::string& id){
   return id=="10000000001"?9.0:id=="10000000002"?85.0:50.0;});
 assert(feed.size()==33);
 assert(feed.front().video_id=="10000000003");
 assert(feed[1].video_id=="10000000004");
 for(int i=0;i<12;i++){
   assert(feed[i].watched==0.5f);
   assert(feed[i].shelf=="Continue watching");
 }
 assert(feed[12].shelf=="Recommended");
}
