#pragma once
#include "core.h"
// The strikes, in seconds of the clock. `score.STRIKES` has the same ones, with the
// thunder that follows.
// They stand in the order they were made in. The first is seen fourth: see `EDIT` in core.h.
struct Strike {float at,power;};
constexpr Strike STORM[]={{33.65f,.62f},{6.75f,.45f},{7.5f,.70f},{9,1.15f},{37.5f,.30f},{38.25f,.22f},{39.75f,.14f},{57,.10f}};
constexpr int STRIKES=sizeof STORM/sizeof*STORM;
constexpr float FALL=1/24.f,OUT=.41f;            // how long a channel takes to come down, and when nothing is left of it
// How brightly strike k burns: 1 at its own moment, when it has come all the way down.
// It flickers once more on the same path and dies away. Only the first and the big one
// do so plainly. Others stand less than a second apart, and four full flashes in a second
// are more than eyes should be given: three is the limit. There it is only a shiver.
inline float flare(int k,float t){
    const float x=t-STORM[k].at,y=x-(k?.125f:.16f);const bool plain=k==0||k==3;
    if(x<=-FALL||x>=OUT)return 0;
    if(x<0)return sq(1+x/FALL)*(1+x/FALL);
    return (bell(x*(plain?30:20))+(plain?.62f:.14f)*(y<0?ss(-.035f,0,y):bell(y*15)))*ss(OUT,.27f,x);
}
// The bolts of the owner's painting stand behind the tower: in the opening, and over the wide shot for as long as it lasts.
// When they fall, and where, in pixels of the picture above the horizon; in the wide shot x is counted from the lamp, and the
// time is the one that really passes. `score.WILD` has the same times.
struct Fork {float at,power;P top,foot;float wide;int forks;float bow;uint32_t seed;};
constexpr Fork WILD[]={{47.2f,.75f,{-70,262},{-118,8},2.2f,7,.05f,23},{61.5f,.55f,{205,280},{150,10},2.0f,6,-.05f,31},{74.1f,.85f,{-215,285},{-170,6},2.3f,8,.05f,41},
    {88.6f,.6f,{390,240},{345,8},1.8f,6,.05f,17},{101.3f,.8f,{105,284},{62,12},2.2f,7,-.05f,23},{113.9f,.6f,{-330,250},{-300,8},1.9f,6,.05f,31},{126.4f,.85f,{170,285},{118,8},2.3f,8,.05f,17},
    {138.2f,.6f,{560,235},{520,6},1.8f,6,-.05f,41},{151.7f,.8f,{-60,275},{-104,10},2.2f,7,.05f,31},{163.5f,.6f,{-300,262},{-255,8},2.0f,6,-.05f,23}};
inline float burns(const Fork& f,float t){                                             // it comes down, and gutters twice before it is out
    const float x=t-f.at;if(x<-.04f||x>.75f)return 0;
    return x<0?sq(1+x/.04f):max({expf(-x*7),.55f*bell((x-.17f)*15),.35f*bell((x-.36f)*11)})*ss(.75f,.5f,x);
}
// The strike that burns at t, or -1. They are too far apart for two at once.
inline int striking(float t){for(int k=0;k<STRIKES;k++)if(flare(k,t)>0)return k;return -1;}
// All the light the storm throws on cloud, sea, stone and rain. The first strike is
// heralded by a glow in the cloud, and what it lights is slower to go dark.
inline float stormlight(float t){
    const float x=t-STORM[0].at;float v=abs(x)<2.35f?.33f*bell((x+.26f)*20)+.62f*bell(x*12)+.31f*bell((x-.16f)*8):0;
    for(int k=1;k<STRIKES;k++)v+=STORM[k].power*flare(k,t);
    return v;
}
