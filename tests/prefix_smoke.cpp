#include "platform/ps5/range_stream.hpp"
#include "yt/video_prefix.hpp"
#include "yt/http.hpp"
#include <curl/curl.h>
#include <cassert>
#include <cstdio>
#include <chrono>
extern "C" void console_curl_setup(CURL*) {}
extern "C" void console_curl_describe_lookup(const char*,char*,size_t) {}
namespace yt::log {void line(const char*, ...) {}}
int main(int argc,char** argv){
    using P=yt::VideoPrefix;
    assert(argc==2);
    assert(!P::length(403,"bytes 0-3/4",4));
    assert(!P::length(200,"bytes 0-3/4",4));
    assert(!P::length(206,"bytes 1-4/7",4));
    assert(!P::length(206,"bytes 0-3/2",4));
    assert(!P::length(206,"bytes 0-3/9",3));
    assert(!P::length(206,"bytes 0-3/9x",4));
    assert(!P::length(206,"bytes 0-524288/600000",P::limit+1));
    yt::http::Request req;
    req.url=argv[1];
    req.headers={{"Range","bytes=0-524287"},{"Accept-Encoding","identity"}};
    P p;
    p.url=req.url;
    req.on_body=[&](std::string_view s){if(s.size()>P::limit-p.bytes.size())return false;p.bytes.append(s);return true;};
    auto reply=yt::http::perform(req);
    p.total=P::length(reply.status,reply.content_range,p.bytes.size());
    assert(reply.ok() && p.total==786432 && p.matches(req.url) && !p.matches(req.url+"x"));
    hui::ps5::RangeStream v(req.url,"video",nullptr,nullptr);
    assert(v.seed(p.bytes,p.total));
    assert(!v.seed(p.bytes,p.total));
    const auto t=std::chrono::steady_clock::now();
    assert(v.start(nullptr)==0);
    unsigned char buf[8192];
    int pos=0;
    while(pos<p.total) {
        int n=v.read(buf,sizeof buf);
        assert(n>0);
        if(!pos) printf("Seeded first read %.2f ms\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
        for(int i=0;i<n;++i) assert(buf[i]==(pos+i)%251);
        pos+=n;
    }
    assert(pos==p.total);
}
