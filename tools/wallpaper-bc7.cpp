// SPDX-License-Identifier: GPL-3.0-or-later
// Encode opaque RGB8 3840x2160 input as BC7 mode 6 with one subset and no mipmaps.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>
int main(){
    constexpr unsigned w=3840,h=2160;
    std::vector<unsigned char> data(3*w*h);
    if(fread(data.data(),1,data.size(),stdin)!=data.size())return 1;
    uint32_t header[37]={0x20534444,124,0x81007,h,w,w*h,0,1};
    header[19]=32;header[20]=4;header[21]=0x30315844;header[27]=0x1000;
    header[32]=98;header[33]=3;header[35]=1;
    fwrite(header,1,148,stdout);
    for(unsigned y=0;y<h;y+=4)for(unsigned x=0;x<w;x+=4){
        int lo[4]={255,255,255,255},hi[4]={0,0,0,255},ix[16];
        auto pixel=[&](int i){return data.data()+3*((y+i/4)*w+x+i%4);};
        for(int i=0;i<16;++i)for(int c=0;c<3;++c){
            int v=pixel(i)[c];lo[c]=std::min(lo[c],v);hi[c]=std::max(hi[c],v);
        }
        int norm=0;
        for(int c=0;c<3;++c)norm+=(hi[c]-lo[c])*(hi[c]-lo[c]);
        for(int i=0;i<16;++i){
            int dot=0;
            for(int c=0;c<3;++c)dot+=(hi[c]-lo[c])*(pixel(i)[c]-lo[c]);
            ix[i]=norm?(dot*15+norm/2)/norm:0;
        }
        if(ix[0]>7){std::swap(lo,hi);for(int &v:ix)v=15-v;}
        unsigned __int128 block=64;
        int n=7;
        auto put=[&](int v,int count){block|=static_cast<unsigned __int128>(v)<<n;n+=count;};
        for(int c=0;c<4;++c){put(lo[c]>>1,7);put(hi[c]>>1,7);}
        put(1,1);put(1,1);
        for(int i=0;i<16;++i)put(ix[i],i?4:3);
        if(n!=128 || fwrite(&block,1,16,stdout)!=16)return 2;
    }
    return fflush(stdout)!=0;
}
