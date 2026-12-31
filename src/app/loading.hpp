#pragma once
#include "ui/components/component.hpp"
#include <cmath>
namespace hui::app {
inline void loading_cards(ui::Canvas &canvas,gfx::Rect area,bool reduced)
{
    const float step=area.w/4,w=step-22,h=w*9/16;
    for(int row=0; row<2; ++row)
    {
        const float y=area.y+row*(h+102);
        if(y+h+64>area.y+area.h) break;
        for(int col=0; col<4; ++col)
        {
            const float x=area.x+step*col;
            const float a=reduced?.09f:.095f+.034f*std::sin(canvas.time*3.6f-col*.65f-row);
            const auto ink=gfx::Color::rgb(0xffffff,a);
            canvas.list.rounded_rect({x,y,w,h},16,ink);
            canvas.list.rounded_rect({x,y+h+16,w*.81f,17},8,ink);
            canvas.list.rounded_rect({x,y+h+45,w*.48f,13},6,ink.with_alpha(.65f));
        }
    }
}
}
