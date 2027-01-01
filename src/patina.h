#pragma once
#include "trace.h"
#include "fuselage.h"
// What the wreckage and the passengers' things are made of, for every camera and from every distance: dirt, soot and wear, the laps and
// rivets of the skin, and from near the grain of leather, cloth and paint. In decimetres, in the piece's own frame.
namespace Crash {
inline bool hide(uint32_t id){return id==LEATHER||id==STRAP||(id>=NAVY&&id<=BROWN)||id==DARK||id==FAIR||id==YELLOW;}
inline bool woven(uint32_t id){return id==CLOTH||id==COVER||id==TWEED;}
inline bool metal(uint32_t id){return id==BARE||id>=LIVERY;}
// Two ways along the face that looks to `n`.
inline P across(V q,V n){const V a{fabsf(n.x),fabsf(n.y),fabsf(n.z)};return a.y>=a.x&&a.y>=a.z?P{q.x,q.z}:a.x>a.z?P{q.z,q.y}:P{q.x,q.y};}
// How high it stands at a place. What is finer than a pixel, `px` wide, is left out.
inline float relief(uint32_t id,V q,V n,float px){
    const auto seen=[&](float size){return ss(.5f*size,.15f*size,px);};float h=0;
    if(hide(id)){
        if(const float k=seen(.09f);k>0)h+=.006f*k*fabsf(noise3(q*19));                      // pebbled
        if(const float k=seen(.3f);k>0)h-=.012f*k*sq(max(0.f,1-fabsf(noise3(q*V{1.1f,1.5f,1.3f}+V{5,1,3}))/.05f))*ss(.1f,.5f,noise3(q*.9f+V{2,8,4}));      // creased, here and there
    }else if(woven(id)){
        if(const float k=seen(.06f);k>0){const P a=across(q,n);const float w=TAU/.06f;h+=.005f*k*sinf(a.x*w)*sinf(a.y*w);}
    }else if(metal(id))h+=.016f*noise3(q*.8f)*seen(1.2f);                                    // dented
    else if(const float k=seen(.10f);k>0)h+=.004f*k*noise3(q*16);
    return h;
}
struct Patina {V ink,tilt;float gloss,power;};            // `tilt` is to be added to the normal
inline Patina patina(uint32_t id,Mat m,V q,V n,float px){
    Patina o;const float dry=soaked(id),dirt=ss(-.15f,.45f,fbm3(q*.45f,4));o.gloss=dry<1?.10f:.30f;o.power=dry<1?14:40;
    o.ink=ink(id,m)*(.78f*dry*(1-.45f*dirt)*(1+.3f*fbm3(q*1.7f,3)));
    if(metal(id)){                                         // it has its laps and rivets, and is black where it tore
        const float fx=(fabsf(fract(q.x/5.1f)-.5f))*5.1f,fz=(fabsf(fract(q.z/4.8f)-.5f))*4.8f,edge=min(2.55f-fx,2.4f-fz),along=2.4f-fz<2.55f-fx?q.x:q.z,near_=ss(.4f,.1f,px);
        const float line=ss(.10f+px,.02f,edge),stud=ss(.13f,.07f,len(P{(fract(along/.62f)-.5f)*.62f,edge-.34f}))*ss(.10f,.03f,px),burnt=ss(.05f,.5f,fbm3(q*.16f+V{3,1,9},4)+.030f*(fabsf(q.x)+fabsf(q.z))-.48f);
        o.ink=o.ink*(1-.5f*near_*line)*(1-.25f*stud)*(1-.8f*burnt);
    }
    if(px<.05f){                                           // scratched and rubbed, which only shows from near
        const P a=across(q,n);const float k=ss(.05f,.015f,px)*(1-dirt);
        const float cut=max(ss(.05f,0,fabsf(noise3({a.x*.5f+a.y*.3f,a.y*6-a.x*3.2f,1}))),ss(.04f,0,fabsf(noise3({a.y*.4f,a.x*7+a.y*1.3f,9}))))*ss(.15f,.5f,noise3({a.x*.7f,a.y*.7f,5}));
        if(!woven(id)&&id!=PAPER)o.ink=mix(o.ink,o.ink*1.5f+V{.03f,.03f,.028f},.4f*k*cut);
        const float e=max(.006f,.7f*px),h=relief(id,q,n,px);
        V d=V{relief(id,q+V{e,0,0},n,px)-h,relief(id,q+V{0,e,0},n,px)-h,relief(id,q+V{0,0,e},n,px)-h}/e;d=d-n*dot(d,n);o.tilt=d*(-1/max(1.f,sqrtf(dot(d,d))/.9f));
    }
    return o;
}
}
