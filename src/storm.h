#pragma once
#include "core.h"
// The strikes, in seconds of the clock. `score.STRIKES` has the same ones, with the
// thunder that follows. None falls in the bottle: there only the lamp moves.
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
// The strike that burns at t, or -1. They are too far apart for two at once.
inline int striking(float t){for(int k=0;k<STRIKES;k++)if(flare(k,t)>0)return k;return -1;}
// All the light the storm throws on cloud, sea, stone and rain. The first strike is
// heralded by a glow in the cloud, and what it lights is slower to go dark.
inline float stormlight(float t){
    const float x=t-STORM[0].at;float v=abs(x)<2.35f?.33f*bell((x+.26f)*20)+.62f*bell(x*12)+.31f*bell((x-.16f)*8):0;
    for(int k=1;k<STRIKES;k++)v+=STORM[k].power*flare(k,t);
    return v;
}
