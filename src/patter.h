#pragma once
#include <array>
#include "core.h"
// Rain on the sea. Every drop has its place in the world and its moment, so all cameras see the same ones, on the waves as
// they lie there. It throws up a crown, then a thin stalk of water, and a ring of short waves runs out from it. Those
// tilt the water: they glitter, and they bend what is seen through them.
struct Patter {
    // A few large drops and many small ones, 22 and 220 to a square metre each second. For each: how many sheets of cells lie over
    // one another, the side of a cell, which has one drop at a time, how long its ring lasts, how fast that runs, how steep it is, and
    // how close its waves are, 3.7 and 2.4 cm. That is where waves on water are slowest: 23 cm in a second.
    struct Kind {int sheets;float cell,life,pace,steep,tight;};
    static constexpr Kind KINDS[2]={{3,4.2f,.75f,1.75f,.62f,17},{4,2.1f,.41f,2.1f,.34f,26}};
    static constexpr float turned(int kind,int sheet){return .4f+1.13f*sheet+.61f*kind;}                // no two sheets lie alike
    // It comes in gusts, which the wind drives over the water. From afar they are dull patches.
    static float gust(P at,P wind,float now){at=at-wind*(90*now);return mix(.45f,1.f,ss(-.45f,.5f,field.f(at.x*.16f,at.y*.16f)+.5f*field.f(at.x*.05f+70,at.y*.05f)));}
    struct Drop {P at;float age;uint32_t id;};                          // where in its cell, seconds since it struck, and its number, 0 if there is none
    static Drop drop(int kind,int sheet,int i,int j,float now,float much){
        const Kind& q=KINDS[kind];const uint32_t cell=hash32(uint32_t(i)*73856093u^uint32_t(j)*19349663u^uint32_t(sheet+8*kind)*83492791u);
        const float beat=now/q.life+rnd(cell);const uint32_t id=hash32(cell+uint32_t(int(floorf(beat)))*7919u)|1u;
        const float room=min(.48f,q.pace*q.life/q.cell);                 // its ring stays in the cell
        return {{mix(room,1-room,rnd(id+5))*q.cell,mix(room,1-room,rnd(id+6))*q.cell},fract(beat)*q.life,rnd(id+7)<much?id:0};
    }
    struct Slope {float x=0,z=0,s=0;};                                   // and the square of what is too small to be seen
    // The tilt it gives the water. `side` is as wide as a pixel is there.
    static Slope on(P at,float now,float much,float side){
        Slope o;if(much<=0)return o;
        static const float mean[2]={average(0),average(1)};
        for(int k=0;k<2;k++){
            const float seen=ss(2.4f,.6f,side*KINDS[k].tight);o.s+=much*mean[k]*(1-seen*seen);
            if(seen>0){const P t=rings(k,at,now,much);o.x+=seen*t.x;o.z+=seen*t.y;}
        }
        return o;
    }
private:
    static P rings(int kind,P at,float now,float much){
        static const auto turns=[]{std::array<std::array<P,4>,2> t;for(int k=0;k<2;k++)for(int m=0;m<4;m++)t[k][m]={cosf(turned(k,m)),sinf(turned(k,m))};return t;}();
        const Kind& q=KINDS[kind];P sum;
        for(int m=0;m<q.sheets;m++){
            const P t=turns[kind][m],u={at.x*t.x-at.y*t.y,at.y*t.x+at.x*t.y};const int i=int(floorf(u.x/q.cell)),j=int(floorf(u.y/q.cell));
            const Drop p=drop(kind,m,i,j,now,much);if(!p.id)continue;
            const P off=u-P{i*q.cell,j*q.cell}-p.at;const float d=len(off)+1e-3f,front=q.pace*p.age,e=d-front;
            if(e>.35f)continue;
            // The shortest waves run ahead. Behind them it is soon smooth again.
            const float ring=q.steep*sq(1-p.age/q.life)/(1+.8f*front)*expf(-sq((e+.12f)/.26f))*sinf((q.tight+7*e)*e);
            const P r=off*(ring/d);sum=sum+P{r.x*t.x+r.y*t.y,r.y*t.x-r.x*t.y};
        }
        return sum;
    }
    static float average(int kind){RNG r{77};float s=0;for(int i=0;i<6000;i++){const P t=rings(kind,{r(0,900),r(0,900)},r(0,60),1);s+=dot(t,t)/6000;}return s;}
};
