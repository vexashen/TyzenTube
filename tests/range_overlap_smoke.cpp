// Host harness. Supply the URL of a local delayed HTTP fixture serving byte 'a'.
#include "platform/ps5/range_stream.hpp"
#include <curl/curl.h>
#include <chrono>
#include <cstdio>
#include <cassert>
extern "C" void console_curl_setup(CURL*) {} // Localhost only, desktop libcurl defaults
namespace yt::log {void line(const char*, ...) {}}
int main(int argc,char** argv){
    assert(argc==2);
    curl_global_init(CURL_GLOBAL_DEFAULT);
    for (bool parallel : {false,true}){
        using namespace std::chrono;
        hui::ps5::RangeStream a(argv[1],"audio",nullptr,nullptr),v(argv[1],"video",nullptr,nullptr);
        auto t=steady_clock::now();
        if (parallel) assert(a.begin(nullptr)==0);
        assert(v.start(nullptr)==0 && a.start(nullptr)==0);
        unsigned char c;
        assert(v.read(&c,1)==1 && c=='a');
        assert(a.read(&c,1)==1 && c=='a');
        printf("%s %.1f ms\n",parallel?"overlap":"serial",duration<double,std::milli>(steady_clock::now()-t).count());
    }
}
