#pragma once
#include "model.h"
// Jack's way from the wreck to the door of the lighthouse, in its own frame: swim.h moves him along it, and what floats there gives way.
namespace Swim {
constexpr float LANDS=5.7f;                                            // in seconds of the swim
// In from the south to the foot of the western flight, up it to the landing with the four lamps, and about to the
// door, which looks east. It is quicker than a man goes: the swell carries him in, and he has reason to run.
// director/act_jack.py has the same way and puts his hands and boots on it: change both, and pack him again.
struct Key {float s;V at;};
constexpr Key WAY[]={{-2.6f,{-14,-375,246}},{0,{-3,-375,190}},{3.f,{11,-375,126}},{LANDS,{37,-361.4f,56}},{8.f,{54,-350.3f,38}},{8.68f,{64,-347.8f,22}},{9.22f,{64,-342.1f,8}},{9.62f,{63.6f,-342.1f,1.2f}},{10.1f,{56.6f,-342.1f,-1.6f}},{11.6f,{56.5f,-342.1f,-2.4f}}};
inline V way(float s){
    constexpr int N=sizeof WAY/sizeof*WAY;int k=1;while(k<N-3&&s>WAY[k+1].s)k++;
    const Key &a=WAY[k],&b=WAY[k+1];const float d=b.s-a.s,u=clamp((s-a.s)/d);
    const V in=(b.at-WAY[k-1].at)*(d/(b.s-WAY[k-1].s)),out=(WAY[k+2].at-a.at)*(d/(WAY[k+2].s-a.s));
    return a.at*((1+2*u)*sq(1-u))+in*(u*sq(1-u))+b.at*(u*u*(3-2*u))+out*(u*u*(u-1));
}
}
