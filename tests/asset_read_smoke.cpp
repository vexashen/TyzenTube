#include "core/save_file.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <string>
#include <vector>
#include <fcntl.h>
#include <unistd.h>
int main() {
    using namespace std::chrono;
    for(const char *file : {"assets/icons/audio.png","assets/fonts/google-sans-bold.huifont",
        "assets/fonts/noto-sans-cjk.huifont","assets/icons/textures.bin"}) {
        std::vector<double> old_times,new_times;
        std::string original;
        for(int i=0;i<11;++i){
            std::string a,b;
            auto before=steady_clock::now();
            int fd=open(file,O_RDONLY);
            assert(fd>=0);
            char buf[4096];
            for(;;){
                auto n=read(fd,buf,sizeof buf);
                assert(n>=0);
                if(!n) break;
                a.append(buf,n);
            }
            close(fd);
            auto mid=steady_clock::now();
            assert(hui::save::read_file(file,&b,32u<<20));
            auto after=steady_clock::now();
            assert(a==b);
            if(!i) original=b;
            else{
                old_times.push_back(duration<double,std::milli>(mid-before).count());
                new_times.push_back(duration<double,std::milli>(after-mid).count());
            }
        }
        std::sort(old_times.begin(),old_times.end());
        std::sort(new_times.begin(),new_times.end());
        printf("%s %zu bytes old %.3f new %.3f ms\n",file,original.size(),old_times[5],new_times[5]);
        std::string test="keep";
        assert(!hui::save::read_file(file,&test,original.size()-1) && test=="keep");
        assert(hui::save::read_file(file,&test,original.size()) && test==original);
    }
}
