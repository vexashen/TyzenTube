from pathlib import Path
src=Path('host/snapshot_main.cpp').read_text()
src=src.replace('    service.inject_feed(yt::FeedKind::home, shelves,','''    shelves.clear();
    for (int n=0;n<600;++n) {
        auto card = items[n%12];
        card.video_id=std::to_string(10000000000LL+n);
        card.title="Video "+std::to_string(n)+" - "+card.title;card.author+=" "+std::to_string(n);
        card.shelf="Group "+std::to_string(n/10);
        shelves.push_back(card);
    }
    service.inject_feed(yt::FeedKind::home, shelves,''')
a=src.index('    for (int frame = 0; frame < 20000')
b=src.index('    if (pictures == 0)',a)
src=src[:a]+'''    using namespace std::chrono;
    for(int pass=0;pass<5;++pass) {
        keys.clear();
        auto start=steady_clock::now();
        for(int frame=0;frame<1440;++frame) {
            hui::InputFrame input{};
            if(frame%12==0) input.nav = frame < 720 ? hui::Direction::down : hui::Direction::up;
            app.update(input,1.f/60.f);
            app.rehearse();
        }
        printf("1440 update and draw-list frames: %.1f ms; distinct cards: %zu\\n",
            duration<double,std::milli>(steady_clock::now()-start).count(),keys.size());
    }
    return 0;
'''+src[b:]
src='''#include <string>
#include <set>
#include <chrono>
static std::set<std::string> keys;
extern "C" unsigned __wrap__ZN3hui3app10ThumbCache7textureERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE(void*,const std::string& u){
 if(u.find("/vi/1000000")!=std::string::npos) keys.insert(u);
 return 0;
}
'''+src
Path('build/test600.cpp').write_text(src)
