#pragma once
#include "core.h"
// The bottle of the last shot, as a shape only: a tall, square-shouldered decanter
// with its corners cut off, on a heavy foot. Three steps go up to a round neck, and
// the corners carry upright ribs. Lengths are centimetres; the bottle stands on
// the y axis, looks down +z, and its sea lies at y = 0.
// Its proportions are the owner's and hang on its height alone, from the foot of the
// glass to the top of the cap: a third of that wide, walls of 0.015 and a foot of 0.06.
// Everything is a distance, never more than the true one, so a ray can walk to it.
constexpr float TALL=32.5f,BROAD=TALL/3,WALL=.015f*TALL,BASE_=.06f*TALL;
// `UP` is how much higher the whole bottle is set round its sea than it was drawn at first:
// the city stands about halfway down the water, and there is more night over the lighthouse.
constexpr float UP=3.7f,FOOT=UP-11.4f,FLOOR=FOOT+BASE_,DESK=UP-12.9f,CORKED=UP+15.4f;
inline float edge(float a,float b,float k){const float h=max(0.f,k-abs(a-b))/k;return max(a,b)+h*h*k*.25f;}   // the harder of two faces, the edge between them eased
inline float join(float a,float b,float k){return -edge(-a,-b,k);}                                           // the nearer of two solids, the crease filled
struct Tier {                                           // an eight-sided block
    float w,d,cut,lo,hi;                                // half its width and depth at the top, what is off each corner, and its height
    float lean,fall,ease,pitch=1/(1+.5f*fall*fall);      // what it narrows by further down, how its top slopes to the sides, how round its edges are
    float side(float y)const{return w-lean*(hi-y);}
    float front(float y)const{return d-lean*(hi-y);}
    // Upright ribs stand on the cut corners, `rib` high.
    float at(V p,float in,float rib=0)const{
        const float X=abs(p.x),Z=abs(p.z),W=side(p.y)-in,D=front(p.y)-in;
        float corner=(X+Z-W-D+cut)*.70711f+in*.41421f;   // inside, the wall is as thick there as elsewhere
        if(rib>0){const float u=((X-W)-(Z-D))*.70711f/(cut*.4714f),v=2*(u-floorf(u+.5f));corner=(corner-rib*(1-v*v)*ss(1.62f,1.40f,abs(u)))*.86f;}
        const float top=(p.y-hi+fall*X)*pitch+in,foot=lo+in-p.y,far=max(max(max(X-W,Z-D),corner),max(top,foot));
        if(far>1)return far;                            // a way off, its edges do not matter
        return edge(edge(edge(edge(X-W,Z-D,ease),corner,ease),top,ease),foot,ease);
    }
};
// Walk to the first crossing of `f`, from outside (side 1) or from inside (-1).
template<class F> float walk(const F& f,V o,V d,float side,float t,float far,V& n){
    auto grad=[&](V p){constexpr float e=.008f;const float a=f(p+V{e,-e,-e}),b=f(p+V{-e,-e,e}),c=f(p+V{-e,e,-e}),g=f(p+V{e,e,e});return norm(V{a-b-c+g,-a-b+c+g,-a+b-c+g});};
    auto met=[&](float s){n=grad(o+d*s);return s;};
    float was=0,at=t,slope=0;bool off=false;            // off the wall it may have started on
    for(int i=0;i<240&&t<far;i++){
        const float v=side*f(o+d*t);
        if(!off){if(v>2e-4f)off=true;else{if(i>5)return met(t);at=t;was=v;t+=.004f*(1<<i);continue;}}
        else if(v<=0){float a=at,b=t;for(int k=0;k<14;k++){const float m=(a+b)/2;(side*f(o+d*m)>0?a:b)=m;}return met((a+b)/2);}
        // Close to a wall that has been flat for two steps, straight on to it.
        float step=v;if(i){const float rate=(was-v)/(t-at);if(v<.03f&&rate>.01f&&abs(rate-slope)<.02f*rate)step=max(v,v/rate*1.002f+2e-5f);slope=rate;}
        if(v<5e-5f)return met(t);
        at=t;was=v;t+=i>40?max(step,.006f+.0004f*(i-40)):step;       // along a face it all but touches it would never arrive
    }
    return -1;
}
struct Flask {
    static constexpr float WIDE=BROAD/2,DEEP=4.55f;
    static constexpr Tier BODY={WIDE,DEEP,.86f,FOOT+1.2f,UP+10.6f,.015f,.13f,.26f},ONE={4.5f,3.85f,.84f,UP+7.2f,UP+11.95f,0,.13f,.2f},TWO={3.7f,3.3f,.80f,UP+8.4f,UP+13.2f,0,.13f,.2f},THREE={2.95f,2.75f,.76f,UP+9.6f,UP+14.3f,0,.13f,.2f},
        BASE={WIDE,DEEP,.86f,FOOT,FLOOR-.45f,0,0,.32f};
    static constexpr float NECK=2.1f,BAND=UP+16.55f,CAP=UP+18.9f,TOP=CAP+.4f;     // the neck, the middle of its band, and where the cap sits
    // Each part is only asked for where it can be the nearest.
    static float outer(V p){
        const auto round=[](V p){return sqrtf(p.x*p.x+p.z*p.z)-NECK;};
        float a=BODY.at(p,0,.065f);
        if(p.y-BASE.hi<a+.35f)a=join(a,BASE.at(p,0),.30f);
        if(UP+9.5f-p.y<a+.3f)a=join(a,ONE.at(p,0),.22f);
        if(UP+11-p.y<a+.3f)a=join(a,TWO.at(p,0),.22f);
        if(UP+12.2f-p.y<a+.6f)a=join(join(a,THREE.at(p,0),.22f),edge(max(round(p),UP+10-p.y),p.y-TOP,.2f),.5f);
        return a;
    }
    // Smooth inside, however sharp the steps are outside.
    static float inner(V p){
        static constexpr Tier HOLD={BODY.w,BODY.d,BODY.cut,FLOOR-WALL,BODY.hi,BODY.lean,BODY.fall,BODY.ease};
        float a=HOLD.at(p,WALL);
        if(UP+8.5f-p.y<a+.75f)a=join(a,ONE.at(p,WALL+.1f),.7f);
        if(UP+10-p.y<a+.75f)a=join(a,TWO.at(p,WALL+.1f),.7f);
        if(UP+11.2f-p.y<a+.75f)a=join(join(a,THREE.at(p,WALL+.1f),.7f),max(max(sqrtf(p.x*p.x+p.z*p.z)-NECK+WALL,UP+10-p.y),p.y-TOP),.5f);
        return a;
    }
    // How much room there is between a point inside and the wall.
    static float room(V p){return -inner(p);}
    // First crossing of the outer or the inner wall. The normal points outward either way.
    static float hit(V o,V d,bool in,float side,float from,V& n,float far=1e9f){
        float a=from,b=far;const V m={WIDE+.2f,TOP+.1f,DEEP+.2f};
        auto slab=[&](float o,float d,float lo,float hi){if(abs(d)<1e-7f){if(o<lo||o>hi)b=-1;return;}const float u=(lo-o)/d,v=(hi-o)/d;a=max(a,min(u,v));b=min(b,max(u,v));};
        slab(o.x,d.x,-m.x,m.x);slab(o.y,d.y,FOOT-.1f,m.y);slab(o.z,d.z,-m.z,m.z);
        if(b<=a)return -1;
        return in?walk(inner,o,d,side,a,b,n):walk(outer,o,d,side,a,b,n);
    }
};
// How the film's world is laid out in it: its one scale, which lighthouse, sign and city share, and the point of the city's plan that
// stands over the middle of the foot. It is the top of a mountain that rises from the
// floor of the bottle: the city on a shelf high up, the lighthouse on the summit.
struct Kept {
    // `PLAN` is the scale at which the city was cut to the shape of the glass. It stands there smaller
    // than that, by `SMALL`, with open water on either side.
    static constexpr float SMALL=.70f,PLAN=1/262.f,CITY=PLAN*SMALL,GROUND=-2.60f*SMALL;
    static constexpr P MIDDLE={-34,-440};
    static constexpr float WEST=-1400,EAST=1330;            // where the shelf breaks off on either side
    static V place(P at){return{(at.x-MIDDLE.x)*CITY,GROUND,(at.y-MIDDLE.y)*CITY};}
    // A whole building, by its footprint, with a little to spare while the walls come in.
    static bool holds(P at,float half){
        for(int i=0;i<8;i++){const float a=TAU*i/8;V p=place({at.x+half*sinf(a),at.y+half*cosf(a)})*(1/SMALL);p.y=GROUND+.3f;if(Flask::room(p)<.08f||Flask::room({p.x*1.02f-.05f,p.y,p.z*1.02f+(p.z>0?.05f:0)})<.02f)return false;}
        return true;
    }
};
