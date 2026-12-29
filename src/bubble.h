#pragma once
#include "core.h"
// How air rises through the sea, the same for every bubble in the film. Ten units are a metre, and the seconds are the
// ones that pass, not those of the story.
namespace Bubble {
constexpr float G=98.1f;
// How fast one climbs that is `wide` units across. The skin of the water drives the small ones and their own lift the
// large ones (Mendelson 1967); under two millimetres it is a stiff little ball, and slower. 5 mm: .24 m/s. 20 cm: 1 m/s.
inline float speed(float wide){const float d=max(wide,.001f);return min(sqrtf(.155f/d+49.5f*d),110*d);}
// It does not go straight: it rolls from side to side of the eddies it leaves, a large one slowly.
inline V sway(float wide,float age,uint32_t id){
    const float turn=2*PI*clamp(.2f*speed(wide)/max(wide,.02f),.5f,5.f)*age,much=.45f*min(wide,.8f);
    return {much*sinf(turn+6.28f*rnd(id)),0,much*cosf(turn*.93f+6.28f*rnd(id+1))};
}
// Much air at once lifts the water with it (Scorer 1957): it goes up fast, takes in water, grows and slows down.
// `volume` is in cubic units. How high the middle of it has come, and how far out it reaches.
inline float lift(float volume,float age){
    const float push=2.66f*powf(G*volume,.25f),r=cbrtf(.239f*volume),since=sq(4*r/push);
    return push*(sqrtf(max(0.f,age)+since)-sqrtf(since));
}
inline float reach(float volume,float age){return cbrtf(.239f*volume)+.25f*lift(volume,age);}
// Where one of its bubbles is from where the air got out. It rolls up through the middle and down the outside, and
// when the water has spent itself the bubble goes on alone.
inline V inside(float volume,float wide,float age,uint32_t id){
    const float r=reach(volume,age),round=2*PI*rnd(id+2),deep=sqrtf(rnd(id+3)),roll=2*PI*rnd(id+4)+1.9f*logf(r/reach(volume,0));
    const float out=r*(.58f-.40f*deep*cosf(roll)),up=hypotf(lift(volume,age),speed(wide)*max(0.f,age));
    return V{out*cosf(round),up+.40f*r*deep*sinf(roll),out*sinf(round)}+sway(wide,age,id);
}
}
