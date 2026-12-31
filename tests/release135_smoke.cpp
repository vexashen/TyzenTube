#include "core/settings.hpp"
#include "core/save_file.hpp"
#include "yt/update.hpp"
#include "update/update_check.h"
#include <cassert>
#include <filesystem>
#include <unistd.h>
int main(){
    using namespace hui;
    Settings source, loaded;
    source.auto_check_updates=false;
    source.music_volume=3;
    auto bytes=encode_settings(source);
    assert(decode_settings(bytes,&loaded) && !loaded.auto_check_updates);
    assert(!decode_settings(bytes.substr(0,bytes.size()-1),&loaded));
    auto legacy=bytes;
    auto key=legacy.find(std::string("\x70\0\0\0\0",5));
    assert(key!=std::string::npos);
    legacy[key]=char(246); // simulate an unknown extension and a missing update preference
    assert(decode_settings(legacy,&loaded) && loaded.auto_check_updates && loaded.music_volume==3);
    using namespace yt::update;
    assert(is_newer(normalise_version("v1.35.0"),"01.034.000"));
    assert(is_newer("01.035.001","01.035.000"));
    assert(!is_newer("1.35.0","01.035.000"));
    assert(!is_newer("v1.36.0-beta","01.035.000"));
    assert(!is_newer("1.9.9","01.035.000"));
    assert(std::string(UPDATE_CHECK_API)=="https://api.github.com/repos/vexashen/TyzenTube/releases/latest");
    char dir[]="/tmp/tyzen-test-XXXXXX";
    assert(mkdtemp(dir));
    std::string path=std::string(dir)+"/settings.bin", actual;
    assert(save::write_atomic(path,bytes).empty());
    assert(std::filesystem::create_directory(path+".tmp"));
    assert(!save::write_atomic(path,"new").empty());
    assert(save::read_file(path,&actual)&&actual==bytes);
    std::filesystem::remove_all(dir);
}
