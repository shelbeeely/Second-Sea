// Air in the sea: how fast it rises, and what a great deal of it does.
#include "bubble.h"
#include <cassert>
#include <cstdio>
int main(){
    // Mendelson's law in SI units, with the skin of water at .0728 N/m, holds from 3 to 80 mm; the largest are caps (Davies and Taylor).
    for(float mm:{3.f,5.f,10.f,20.f,50.f,80.f}){const float d=mm/1e3f,known=sqrtf(2*.0728f/(1000*d)+.505f*9.81f*d),v=Bubble::speed(mm*.01f)/10;
        printf("%3.0f mm: %.2f m/s\n",mm,v);assert(fabsf(v/known-1)<.05f);if(mm>40)assert(fabsf(v/(.707f*sqrtf(9.81f*d))-1)<.05f);}
    assert(Bubble::speed(.002f)<Bubble::speed(.01f)&&Bubble::speed(.01f)<Bubble::speed(.02f));       // the finest hardly rise
    // Six cubic metres at once: it starts from where it got out, slows down all the way, grows, and outruns each of its bubbles at first.
    float high=0,pace=1e9f,wide=0;
    for(float t=0;t<8;t+=.05f){const float l=Bubble::lift(6000,t),r=Bubble::reach(6000,t);assert(t==0?l<1e-3f:l>high&&l-high<pace);assert(r>=wide);if(t>0)pace=l-high;high=l;wide=r;}
    const float start=Bubble::lift(6000,.02f)/.02f;printf("Six cubic metres leave at %.1f m/s and have come %.0f m in eight seconds, %.0f m wide.\n",start/10,high/10,wide/5);
    assert(start>3*Bubble::speed(.4f)&&pace/.05f<.5f*start);
    // Its bubbles are inside it, all round its middle, and move without a jump.
    V mean;for(uint32_t i=0;i<4000;i++){const float age=2;const uint32_t id=hash32(i*17+1);const V p=Bubble::inside(6000,.4f,age,id),q=Bubble::inside(6000,.4f,age+1/24.f,id),m=p-V{0,Bubble::lift(6000,age),0};
        const float r=Bubble::reach(6000,age);assert(hypotf(m.x,m.z)<1.05f*r+.5f&&fabsf(m.y)<.6f*r+3);assert(sqrtf(dot(q-p,q-p))*24<3*start);mean+=p/4000.f;}
    assert(fabsf(mean.x)<1&&fabsf(mean.z)<1);
    puts("Bubbles rise as bubbles do.");
}
