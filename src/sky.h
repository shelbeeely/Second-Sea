#pragma once
#include "bolt.h"
// The clouds stand in the world (volume.h), and this looks up into them from where the lens is.
void Plate::strikes(P top,P foot,float power,float lift){
    const V up=cam.ray(top.x,top.y),down=cam.ray(foot.x,min(foot.y,c.horizon-1)),eye=aloft();const float far=afar(top);
    bolts.push_back({eye+up*far+V{0,lift,0},eye+down*far+V{0,lift,0},V{.80f,.68f,1.f}*(.30f*power)});
}
void Plate::sky(){
    const int now=striking(c.beat);P arm[14];
    if(now>=0){
        const float on=STORM[now].power*flare(now,c.beat);P top,foot;span(now,top,foot);
        if(now==3)bolts.push_back({{-20,640,0},{0,37,0},V{.80f,.68f,1.f}*(.30f*on)});      // this one goes to the lamp
        else strikes(top,foot,on,now==6?230:0);                                            // and that one stays in the cloud
        channel(now);
        for(int k=0;k<14;k++){const float r=STAND[now].soft*sqrtf((k+.5f)/14),q=k*2.39996f;arm[k]={r*cosf(q),r*sinf(q)};}
    }
    if(c.shot==6&&c.t>=36)for(const Fork& f:WILD)if(const float on=f.power*burns(f,c.now);on>.004f)strikes({c.lamp.x+f.top.x,c.horizon-f.top.y},{c.lamp.x+f.foot.x,c.horizon-f.foot.y},on);
    // Cloud is soft: a grid of three units will do, two looks to a point, the same for every size of picture.
    const float G=(close()?6:3)/look.near,floor=c.horizon-.3f;const V eye=aloft();                    // from near, finer
    const int looks=close()?8:2;                        // fewer places and more looks there, or the grain shows
    const int W=close()?int(w*px/G)+4:WIDTH/3+4,H=close()?std::clamp(int((c.horizon+oy)/G),0,int(h*px/G))+4:int((c.horizon+oy)/G)+4;vector<V> light(W*H);vector<float> through(W*H);
    #pragma omp parallel for schedule(dynamic)
    for(int j=0;j<H;j++)for(int i=0;i<W;i++)for(int k=0;k<looks;k++){
        const float one=1.f/looks,off=(k+.5f)*one-1.5f;
        const auto l=cloud.look(eye,cam.ray((i+off)*G-ox,min(floor,(j+off)*G-oy)),c.now,bolts,fract(rnd(hash32(i*7919+j*104729))+one*k));
        light[j*W+i]+=l.light*one;through[j*W+i]+=l.through*one;
    }
    // The sea covers everything under the horizon, so stop just below it.
    const float end=ocean.ready()&&c.size>0?min(float(HEIGHT),c.horizon+4*px+4):HEIGHT;
    box(0,0,WIDTH,end,[&](V& out,float x,float y){
        y=min(y,floor);const float u=(x+ox)/G+1,v=(y+oy)/G+1;V sum;float clear=0,all=0;
        for(int m=max(0,int(v)-1);m<=min(H-1,int(v)+2);m++)for(int n=max(0,int(u)-1);n<=min(W-1,int(u)+2);n++){
            const float k=max(0.f,1.5f-fabsf(n-u))*max(0.f,1.5f-fabsf(m-v));sum+=light[m*W+n]*k;clear+=through[m*W+n]*k;all+=k;}
        clear/=all;out=cloud.heaven(cam.ray(x,y));
        const float mx=(x-c.sun.x)/max(1.f,c.radius),my=(y-c.sun.y)/max(1.f,c.radius),mr=sqrtf(mx*mx+my*my);
        if(mr<28&&c.cover<1){                                   // the moon behind it
            const float shows=1-c.cover,f=field.f(x*.89f+c.now*3,y*1.14f);
            float albedo=1;
            if(mr<1.08f){
                const float z=sqrtf(max(0.f,1-mr*mr));
                const float rock=field.f(mx*246+492+z*71,my*236+735+z*18),crater=field.f(mx*867+z*112,my*830),detail=field.n(mx*104,my*104);
                albedo=(.92f-.62f*ss(-.225f,.08f,rock+.24f*crater)+.28f*crater+.10f*detail)*(.8f+.2f*z);
            }
            // It is brighter than all the rest by far, so what haze leaves of it is still a moon.
            out+=rgb(0xffefd2)*(albedo*45*ss(1.05f,.95f,mr)*sq(shows)*(1+.2f*f));
            out+=rgb(0xd3ecff)*((2.4f*bell(mr*.42f)+.7f*bell(mr*.13f))*ss(28,14,mr)*shows);
        }
        out=out*clear+sum/all;
        if(now<0)return;
        out+=halo.tap(0,x,y)*.5f;                              // what the rain near a channel makes of it
        if(now==3||now==6)return;                              // one comes forward, see hits(); one stays in the cloud
        float core=0;const float soft=STAND[now].soft;         // out of focus or not
        if(soft>0){const float l=arc.depth(soft*.45f);for(int k=0;k<14;k++)core+=arc.blend(x+arm[k].x,y+arm[k].y,l).x/14;}
        else core=arc.tap(0,x,y).x;
        out+=V{1,.84f,1}*core;
    });
    if(now!=3)arc={};
}

void Plate::bird(P o,float size,float phase){
    float a=sinf(phase),b=sinf(phase-.83f);
    for(int k:{-1,1}){
        float d=size*k;
        bez(o,o+P{d*.33f,-size*(.18f+a*.32f)},o+P{d*.7f,-size*(.28f+b*.53f)},o+P{d,-size*(.1f+b*.74f)+d*.14f},size*.135f,rgb(0x17283a),.94f,false,.07f,8);
    }
    disc(o,size*.16f,size*.095f,dark);
}
// A loose flock around the light, each bird on its own slow circuit.
void Plate::birds(){
    if(c.shot!=6)return;
    RNG r{714};
    for(int i=0;i<17;i++){
        float a=r(0,TAU),q=r(.35f,1),rate=r(.16f,.30f),z=r(.6f,1.5f),up=r(-1,1),beat=r(4.2f,6.f);
        P home=c.lamp+P{-130*c.size,-40*c.size};
        P p=home+P{q*430*cosf(a+rate*c.now),q*96*sinf(a+rate*c.now)+up*70}*(.45f+.62f*c.size);
        // Flap in bursts, then glide.
        float glide=ss(-.1f,.5f,sinf(c.now*.9f+i*2.3f));
        bird(p,(2.3f+4.4f*q)*z*(.55f+.55f*c.size),mix(c.now*beat+i*3.f,.6f+.2f*sinf(c.now+i),glide*.0f)+i);
    }
}
