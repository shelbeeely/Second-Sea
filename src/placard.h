#pragma once
#include "core.h"

// Printed lock advertisements. Coordinates are centered on each physical sheet.
inline V lockPrint(P p, bool coffee, float wear) {
    const V paper{.52f,.64f,.44f}, ink{.012f,.052f,.056f}, red{.49f,.047f,.016f};
    const float edge=min((coffee?10.f:6.5f)-abs(p.x),(coffee?12.f:15.f)-abs(p.y));
    if(edge<.65f)return edge<.25f?ink:V{.44f,.29f,.089f};
    const float x=p.x,y=p.y;
    auto oval=[&](float u,float v,float a,float b){
        return sq((x-u)/a)+sq((y-v)/b);
    };
    V print=paper*(.65f+.19f*ss(-.2f,.2f,sinf(16*atan2f(x,y+3))));
    if(coffee){
        // Saucer, loop handle, porcelain highlights and dark coffee.
        if(oval(-1,-3,7,1.3f)<1) print=ink;
        if(oval(-1,-2.8f,6.5f,1)<1) print=paper;
        if(oval(-6,1,2,2.15f)<1 && oval(-6,1,1.25f,1.45f)>1)print=paper;
        if(y>=-2.8f && y<=3 && abs(x+1)<4.6f+.24f*y)
            print=mix(V{.045f,.14f,.105f},paper,ss(-5,3,x));
        if(oval(-1,3,5.34f,1.36f)<1)print=paper;
        if(oval(-1,3,4.9f,1)<1)print=ink;
        if(y>4 && y<10 && abs(x+1+.62f*sinf(1.35f*y))<.35f)print=V{.87f,.91f,.66f};
        if(y>3 && abs(x-.89f*y+1.65f)<.35f)print=ink;
        if(y<-5.5f)print=V{.024f,.087f,.067f};
    }else{
        // Fluted crimson cocktail shaker with a chrome shoulder and cap.
        if(y>-7 && y<5 && abs(x)<2.8f+.09f*y)
            print=red*(.48f+.84f*ss(-3,1,x)+.4f*bell((x-1.4f)*3));
        if((y>=5 && y<7 && abs(x)<3.3f-.86f*(y-5)) ||
           (y>=7 && y<=9 && abs(x)<1.45f) || (abs(y+7)<.32f && abs(x)<2.4f))
            print=mix(ink,paper,.5f+.45f*cosf(2.4f*x));
        if(y<-10)print=ink;
    }
    return print*(.93f+.26f*wear);
}
