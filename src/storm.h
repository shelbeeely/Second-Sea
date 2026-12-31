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
constexpr Fork WILD[]={
    {44.6f,0.8f,{-300,260},{-250,8},2.3f,7,-0.05f,23},{50.4f,0.6f,{120,264},{70,11},2.6f,6,0.05f,31},{56.9f,0.7f,{-200,282},{-260,7},2.5f,8,-0.05f,41},
    {63.7f,0.9f,{280,282},{315,9},2.1f,7,0.05f,17},{71.3f,0.9f,{-70,274},{-130,12},2.4f,7,-0.05f,23},{77,0.7f,{75,284},{22,6},2.7f,7,0.05f,31},
    {84.1f,0.8f,{-70,278},{-28,7},2.4f,6,-0.05f,41},{89.8f,0.6f,{190,271},{141,12},2.3f,6,0.05f,17},{96.6f,0.9f,{-120,286},{-164,6},2.8f,6,-0.05f,23},
    {102.5f,0.6f,{190,279},{240,11},2.5f,8,0.05f,31},{108.8f,0.7f,{-120,266},{-161,8},2.1f,7,-0.05f,41},{116.8f,0.6f,{420,272},{381,9},2.1f,6,0.05f,17},
    {124.3f,0.6f,{-70,276},{-28,9},2.4f,7,-0.05f,23},{132,0.7f,{75,284},{32,7},2.7f,6,0.05f,31},{139,0.6f,{-300,263},{-341,12},2.3f,6,-0.05f,41},
    {146.9f,0.6f,{75,267},{114,7},2.6f,6,0.05f,17},{154.4f,0.7f,{-70,271},{-109,10},2.7f,7,-0.05f,23},{161.7f,0.8f,{75,276},{19,12},2.7f,7,0.05f,31}};
inline float burns(const Fork& f,float t){                                             // it comes down, and gutters twice before it is out
    const float x=t-f.at;if(x<-.04f||x>.75f)return 0;
    return x<0?sq(1+x/.04f):max({expf(-x*7),.55f*bell((x-.17f)*15),.35f*bell((x-.36f)*11)})*ss(.75f,.5f,x);
}
// The strike that burns at t, or -1. They are too far apart for two at once.
inline int striking(float t){for(int k=0;k<STRIKES;k++)if(flare(k,t)>0)return k;return -1;}
// The moon stands in the north-east, low, in one place for every camera. How far the cloud has drawn over it at a time:
constexpr float MOON_YAW=-.50f,MOON_UP=.133f;
inline V moonwards(){return norm(V{-sinf(MOON_YAW),MOON_UP,-cosf(MOON_YAW)});}
inline float veiled(float t){return .66f+.16f*sinf(.17f*t)+.08f*sinf(.41f*t+1);}
// All the light the storm throws on cloud, sea, stone and rain. The first strike is
// heralded by a glow in the cloud, and what it lights is slower to go dark.
inline float stormlight(float t){
    const float x=t-STORM[0].at;float v=abs(x)<2.35f?.33f*bell((x+.26f)*20)+.62f*bell(x*12)+.31f*bell((x-.16f)*8):0;
    for(int k=1;k<STRIKES;k++)v+=STORM[k].power*flare(k,t);
    return v;
}
