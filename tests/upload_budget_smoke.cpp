#include <initializer_list>
#include "app/upload_budget.hpp"
#include <cassert>
int main() {
    using hui::app::UploadBudget;
    constexpr auto small=320u*180u*4u, large=1280u*720u*4u;
    UploadBudget calm(false), busy(true), background(false), mixed(false);
    assert(calm.take(small) && calm.take(small) && calm.take(small) && !calm.take(small));
    assert(busy.take(small) && !busy.take(small));
    assert(background.take(large) && !background.take(small));
    assert(mixed.take(small) && !mixed.take(large));
    for(bool pressure : {true,false}) {
        for(auto bytes : {0u,1u,small,large,768u*1024u,768u*1024u+1}) {
            UploadBudget frame(pressure);
            assert(frame.take(bytes));
            assert(frame.remaining<=768u*1024u);
        }
    }
}
