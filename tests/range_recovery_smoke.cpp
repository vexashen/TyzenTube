// Desktop-only byte integrity and retry checks against range_recovery_fixture.py
#include "platform/ps5/range_stream.hpp"
#include <curl/curl.h>
#include <cassert>
#include <cstdio>
extern "C" void console_curl_setup(CURL*) {}
namespace yt::log {void line(const char*, ...) {}}
int main(int argc,char** argv){
    assert(argc==2);
    curl_global_init(CURL_GLOBAL_DEFAULT);
    const std::string url=argv[1];
    hui::ps5::RangeStream s(url+"/recover","audio",nullptr,nullptr);
    assert(s.start(nullptr)==0);
    unsigned char buf[32461];
    auto check=[&](int pos,int end){
        while(pos<end){
            int n=s.read(buf,std::min(int(sizeof buf),end-pos));
            assert(n>0);
            for(int i=0;i<n;++i) assert(buf[i]==(pos+i)%251);
            pos+=n;
        }
    };
    constexpr int size=9*1024*1024+121;
    check(0,size);
    assert(s.available()==0);
    assert(s.read(buf,1)<0);
    // The fixture checks for requests starting in the last 64 KiB. These
    // backwards jumps must reuse consumed bytes, even after ring wrap.
    for(int i=1;i<=16;++i){
        int at=size-i*4096;
        assert(s.seek(at,SEEK_SET)==at);
        assert(s.available()==static_cast<std::size_t>(size-at));
        check(at,size);
    }
    assert(s.seek(50001,SEEK_SET)==50001);
    check(50001,200000);
    hui::ps5::RangeStream bad(url+"/empty","audio",nullptr,nullptr);
    std::string reason;
    assert(bad.start(&reason)<0 && reason=="Empty media response");
    puts("PASS: cut transfer, empty response, retry, wraparound, EOF, seek and bounded failure");
}
