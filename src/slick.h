#pragma once
#include "core.h"

namespace Crash {
// A vertical slice through the burning slick. Velocity is in cells per step.
// Run once per process, including the seconds before the opening fade.
// Keeping only heat and soot lets every worker seek the same simulation.
struct Slick {
    static constexpr int W=384,H=96,N=W*H,HZ=36,END=9*HZ/2;
    struct Gas {float x=0,y=0,heat=0,soot=0;};
    struct Sample {uint8_t heat,soot;};
    vector<Sample> frames;
    Slick():frames((END+1)*N){
        vector<Gas> a(N),b(N);
        vector<float> pressure(N),next(N),div(N);
        for(int k=-3*HZ;k<=END;k++){
            const float t=k/float(HZ);
            // Broken pools of fuel, interrupted where the tail emerges.
            for(int i=1;i<W-1;i++){
                float u=(i-W*.5f)/180;
                float fuel=0;
                for(auto pool:{P{-.82f,.09f},P{-.48f,.15f},P{-.19f,.056f},
                               P{.08f,.115f},P{.28f,.048f},P{.74f,.16f}})
                    fuel+=sq(bell((u-pool.x)/pool.y));
                float pulse=field.n(i*.087f,t*2.3f)+.45f*field.n(i*.43f,t*5);
                float feed=ss(.21f,1.08f,fuel+.33f*pulse);
                for(int j=0;j<3;j++)
                    a[i+j*W]={.13f+.32f*field.n(i*.13f,t*3),.12f+feed*(.79f+.39f*pulse),feed,.08f*feed};
            }
            // Trace back through the velocity field. Cooling gas leaves
            // soot behind and entrains the crosswind above the wave tops.
            for(int j=1;j<H-1;j++)for(int i=1;i<W-1;i++){
                int n=i+j*W;
                float x=clamp(i-a[n].x,.01f,W-1.01f),y=clamp(j-a[n].y,0,H-1.01f);
                int l=int(x)+int(y)*W;
                x-=int(x);y-=int(y);
                auto get=[&](float Gas::*m){
                    return mix(mix(a[l].*m,a[l+1].*m,x),mix(a[l+W].*m,a[l+W+1].*m,x),y);
                };
                Gas& g=b[n];
                float h=get(&Gas::heat);
                g.heat=h*.948f;
                g.soot=min(1.f,.982f*get(&Gas::soot)+.046f*h);
                float wind=.52f+.26f*field.n(j*.07f,t);
                g.x=mix(get(&Gas::x),wind,.036f)+.075f*field.n(i*.08f,j*.09f-t*1.6f);
                g.y=.97f*get(&Gas::y)+.108f*h+.028f*g.soot;
            }
            for(int i=0;i<W;i++)b[i]=a[i];
            // Pressure projection prevents the rising jets from collapsing.
            for(int j=1;j<H-1;j++)for(int n=j*W+1;n<(j+1)*W-1;n++)
                div[n]=.5f*(b[n+1].x-b[n-1].x+b[n+W].y-b[n-W].y);
            for(int pass=0;pass<6;pass++){
                for(int j=1;j<H-1;j++)for(int n=j*W+1;n<(j+1)*W-1;n++)
                    next[n]=.25f*(pressure[n-1]+pressure[n+1]+pressure[n-W]+pressure[n+W]-div[n]);
                pressure.swap(next);
            }
            for(int j=1;j<H-1;j++)for(int n=j*W+1;n<(j+1)*W-1;n++){
                b[n].x-=.5f*(pressure[n+1]-pressure[n-1]);
                b[n].y-=.5f*(pressure[n+W]-pressure[n-W]);
            }
            a.swap(b);
            if(k>=0)for(int n=0;n<N;n++)
                frames[k*N+n]={uint8_t(255*clamp(a[n].heat)),uint8_t(255*clamp(a[n].soot))};
        }
    }
    P sample(float u,float v,float t)const{
        float x=clamp(W*.5f+180*u,0,W-1.01f),y=clamp(v*180,0,H-1.01f),z=clamp(t*HZ,0,END-.001f);
        int i=int(x)+W*int(y)+N*int(z);
        x-=int(x);y-=int(y);z-=int(z);
        auto at=[&](int n){return P{frames[n].heat/255.f,frames[n].soot/255.f};};
        auto layer=[&](int n){return mix(mix(at(n),at(n+1),x),mix(at(n+W),at(n+W+1),x),y);};
        return mix(layer(i),layer(i+N),z);
    }
};
inline const Slick& slick(){static const Slick sim;return sim;}
}
