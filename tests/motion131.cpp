#include "ui/components/card.hpp"
#include <initializer_list>
#include "app/row_scroll.hpp"
#include <cassert>
#include <cmath>
using hui::app::RowScroll;
int main(){
    hui::ui::CardItem card;
    card.update_art(9, .016f, false);
    assert(card.reveal>0 && card.reveal<1);
    for(int i=0;i<10;i++) card.update_art(9,.016f,false);
    assert(card.reveal==1);
    card.update_art(10,.016f,false);
    assert(card.reveal==1);
    card.update_art(0,.016f,false);
    card.update_art(11,.016f,true);
    assert(card.reveal==1);
    for(int fps : {30,60,120}){
        RowScroll r;
        r.set_pitch(400);
        for(int i=0;i<fps/10;i++){
            float prev=r.offset();
            r.glide(1,1.f/fps);
            assert(r.offset()>=prev && r.offset()<=400);
        }
        assert(std::fabs(r.offset()-400*(1-std::pow(1-.1/.215,3)))<.01);
        float before=r.offset();
        r.set_pitch(500);
        assert(std::fabs(r.offset()-before*1.25)<.01);
        for(int i=0;i<fps/4;i++){
            float prev=r.offset();
            r.glide(0,1.f/fps);
            assert(r.offset()<=prev && r.offset()>=0);
        }
        assert(r.offset()==0);
        r.jump_to(21);
        r.glide(20,1);
        assert(r.offset()==10000);
    }
}
