#include "gfx/font.hpp"
#include "gfx/emoji.hpp"
#include "core/save_file.hpp"
#include <cassert>
#include <cstdio>
using namespace hui::gfx;
int main() {
    Font primary,arabic,cjk;
    std::string data;
    auto load=[&](Font& font, const char* name){
        assert(hui::save::read_file(std::string("assets/fonts/")+name+".huifont",&data,32u<<20));
        assert(font.load(data));
    };
    load(primary,"google-sans-regular");
    load(arabic,"dejavu-sans-arabic");
    load(cjk,"noto-sans-cjk");
    primary.add_fallback(&arabic,2);
    primary.add_fallback(&cjk,3);
    assert(hui::save::read_file("assets/emoji/twemoji.pack",&data,8u<<20));
    assert(emoji::load(data));
    for(std::string s : {"", "AV AV We  mix", "    Hello    ", "Åäö — Västerås • 2 dagar sedan",
        "日本語とEnglish", "مرحبا بالعالم 123", "XYZ שלום 42", "Family 👩‍👩‍👧‍👦 and 1️⃣", "😀👍🏽🔥", "01234 #* 9.0",
        "News and highlights from the weekend  |  Full episode", "中文 – தமிழ் – 한국어"}) {
        for(float t : {-0.2f,0.f,1.f}) for(float size : {17.f,29.5f,52.f}) {
            for(int w=0;w<801;w+=4) {
                auto fitted=primary.fit(s,size,w,t);
                std::vector<GlyphQuad> q;
                const auto width=primary.layout(fitted,0,0,size,Align::left,q,t);
                assert(width==primary.measure(fitted,size,t));
                printf("%s|%.6f|%zu\n",fitted.c_str(),width,q.size());
            }
        }
    }
}
