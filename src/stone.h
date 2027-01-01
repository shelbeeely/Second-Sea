#pragma once
#include "trace.h"
// The finer layers of stone, and of old bronze and iron, each about four times as fine as the one before ("Maybe we just need more lod", 2027-01-01): broken edges,
// then cracks, pits and the marks of the chisel, then crystals, then the grain in those. A layer comes in, never at once, as soon as a
// pixel is small enough for it: so for every lens and size of picture, and not by how far off the stone is. 10 units are 1 metre.
struct Stone {
    enum Kind {BLOCK,ROCK,ICE,CRUST,SAND};                   // CRUST: what years of salt leave on metal; SAND: the sea bed, in ripples
    struct Face {float ink=1;V tilt;float joint=0;};         // `tilt` is to be added to the normal
    Kind kind;float px,edge=1e3f;uint32_t one=0;              // what a pixel covers; how far it is to the edge of the block, and which block
    float seen(float size)const{return ss(.5f*size,.15f*size,px);}
    // Noise is made on a grid. Turned out of the way of the faces, the grid does not show in them.
    static V turned(V q){return{.36f*q.x+.48f*q.y-.80f*q.z,-.80f*q.x+.60f*q.y,.48f*q.x+.64f*q.y+.60f*q.z};}
    // Lines a hair wide that run on through the stone, in some places.
    static float crack(V q,float wide){const float way=noise3(q*.62f+V{3,7,1})+.16f*noise3(q*2.9f)+.06f*noise3(q*8.3f);wide*=.55f+.9f*noise3(q*4.1f+V{2,2,8});return sq(max(0.f,1-fabsf(way)/max(.006f,wide)))*ss(-.05f,.25f,noise3(q*.21f+V{9,2,5}));}
    float broken(V q)const{return edge+.11f*noise3(q*2.3f)+.05f*noise3(q*7.1f);}       // how far it is to the edge as it is now
    // How high it stands, and in `ink` how dark or pale it is there.
    float at(V place,float& ink)const{
        const V q=turned(place);float h=0;ink=1;
        if(const float k=seen(kind==ICE?2.4f:.9f);k>0){
            if(kind==ICE)h+=.16f*k*noise3(q*.7f);
            else if(kind==SAND){const float r=sinf(TAU*(place.x*.86f+place.z*.50f)/1.7f+2.6f*noise3(place*.33f)+.9f*noise3(place*.9f));h+=.055f*k*r;ink*=1+.16f*k*r;}
            else{h+=(kind==CRUST?.012f:.030f)*k*noise3(q*1.6f);if(edge<.6f)h-=.075f*k*sq(ss(.17f,-.02f,broken(place)));}}
        if(const float k=seen(.24f);k>0){
            const float pit=kind==ICE?0:ss(.20f,.50f,noise3(q*(kind==ROCK?6.1f:4.3f)+V{1,8,3})+.34f*noise3(q*11.7f)+.16f*noise3(q*29)),line=kind==CRUST||kind==SAND?0:crack(q,kind==ICE?.030f:.020f);
            h-=k*((kind==SAND?-.022f:.022f)*pit+.030f*line);ink*=1+k*(.069f*(kind!=ICE)-.30f*pit-(kind==ICE?-.20f:.50f)*line);        // and as bright as before, all in all
            if(kind==BLOCK&&one%3){const float a=.5f+2.2f*rnd(one),u=(place.x+place.z)*cosf(a)+place.y*sinf(a);h+=.0055f*k*sinf(TAU*u/.19f+3*noise3(q*1.1f))*ss(-.2f,.3f,noise3(q*.8f+V{4,4,2}));}
        }
        if(const float k=seen(.065f);k>0){
            const float pale=ss(.12f,.42f,noise3(q*19)),dark=ss(.16f,.44f,noise3(q*24+V{7,1,4}));h+=.0050f*k*(noise3(q*17)+.5f*pale);
            if(kind!=ICE)ink*=1+k*((kind==ROCK?.55f:.34f)*pale-.38f*dark-(kind==ROCK?.05f:-.006f));
        }
        if(const float k=seen(.016f);k>0){const float fine=noise3(q*78);h+=.0013f*k*fine;ink*=1+.22f*k*fine;}
        return h;
    }
    Face face(V q,V n)const{
        Face f;if(px>.45f*(kind==ICE?2.4f:.9f))return f;
        V a,b;basis(n,a,b);const float e=max(.0025f,.7f*px);float none;const float h=at(q,f.ink);const P d=P{at(q+a*e,none)-h,at(q+b*e,none)-h}*(-1/e);
        f.tilt=(a*d.x+b*d.y)/max(1.f,len(d)/.9f);if(edge<.6f){const float e=broken(q);f.joint=max(ss(.09f,.02f,e),.42f*ss(.48f,.04f,e));}      // and dirt that stands beside it
        return f;
    }
};
