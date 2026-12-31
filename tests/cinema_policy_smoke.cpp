#include "app/cinema_policy.hpp"
#include <cassert>
#include <string>
int main()
{
    using namespace hui::app;
    assert(cinema_color({},10,10)==0);
    assert(cinema_color({240,55,33,255},1,1)==0xf03721);
    assert(cinema_color({240,55,33,0},1,1)==0);
    assert(cinema_color({0,0,0,255},1,1)==0);
    struct Video {float watched;bool live=false;std::string video_id="12345678901";};
    std::vector<Video> list{{.5f},{.98f},{.4f,true},{.02f},{.25f}};
    assert(next_unfinished(list,0)==4);
    assert(next_unfinished(list,4)==0);
    list.pop_back();
    assert(next_unfinished(list,0)==-1);
    list.clear();
    assert(next_unfinished(list,-1)==-1);
}
