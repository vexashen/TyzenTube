#pragma once
#include "app/viewing.hpp"
#include "core/save_file.hpp"
#include <vector>
namespace hui::app {
struct Personal {
    std::string order="ABCDEFGHIJKL";
    std::vector<std::string> hidden, searches;
    std::vector<yt::ChannelItem> favorites;
    bool excludes(const yt::FeedItem &item,const Settings &s) const {
        if((s.home_no_live && item.live)||(s.home_no_channels && item.is_channel())) return true;
        const std::string_view shelf=item.shelf.empty()?std::string_view("Recommended"):std::string_view(item.shelf);
        return std::find(hidden.begin(),hidden.end(),shelf)!=hidden.end();
    }
};
inline bool label_ok(std::string_view x){
    return !x.empty() && x.size()<=512 && x.find_first_of("\r\n\t\0",0,4)==x.npos;
}
inline std::string pack_profile(const Settings &source,const Personal &p){
    Settings filtered;
    copy_viewing(filtered,source);
    std::string raw=p.order+"\n";
    for(auto &s:p.hidden) raw+="H"+s+"\n";
    for(auto &s:p.searches) raw+="S"+s+"\n";
    for(auto &v:p.favorites) raw+="F"+v.channel_id+v.name+"\n";
    return save::encode(save::Kind::prefs,124,raw+"!"+encode_settings(filtered));
}
inline bool unpack_profile(const std::string &bytes,Settings &s,Personal &out){
    auto d=save::decode(save::Kind::prefs,bytes);
    if(!d.ok || d.version!=124 || d.payload.size()<14 || d.payload[12]!='\n')return false;
    Personal p;
    auto sorted=p.order=d.payload.substr(0,12);
    std::sort(sorted.begin(),sorted.end());
    if(sorted!="ABCDEFGHIJKL")return false;
    size_t i=13;
    while(i<d.payload.size() && d.payload[i]!='!'){
        char type=d.payload[i++];
        auto end=d.payload.find('\n',i);
        if(end==std::string::npos)return false;
        auto value=d.payload.substr(i,end-i);
        if(type=='H' && p.hidden.size()<48 && label_ok(value))p.hidden.push_back(value);
        else if(type=='S' && p.searches.size()<8 && label_ok(value))p.searches.push_back(value);
        else if(type=='F' && p.favorites.size()<8 && valid_profile(value.substr(0,24)) &&
                (value.size()==24 || label_ok(value.substr(24))))
            p.favorites.push_back({value.substr(0,24),value.substr(24),{},{},{}});
        else return false;
        i=end+1;
    }
    Settings decoded;
    if(i>=d.payload.size() || !decode_settings(std::string_view(d.payload).substr(i+1),&decoded))return false;
    copy_viewing(s,decoded);
    out=std::move(p);
    return true;
}
}
