#pragma once
#include "model.h"
// The bathysphere: a round ball that rides down into the city on a track. It
// waits in the lock, runs out over the sill when the doors are open and follows
// the line all the way down.
// All of it is worked out from the clock, in the lighthouse's own frame, so the
// running sea of shot 7 and the one in the bottle have it in the same place.
struct Dive {
    static constexpr float LEAVE=40.4f;                     // the doors are open
    static inline bool lit=true;                            // tests/bottle.cpp puts the lamps out, to see what they add
    float seconds;V at,lamp[2],head,beam;                   // its middle; two amber lamps; the searchlight and where it points
    V x,y,z;                                                // how it stands on the line: right, up, ahead
    static constexpr int WAKE=16;
    V bubble[WAKE];float air[WAKE];                         // what it leaves behind it: where, and how large
    static V round(float a,V p){return{p.x*cosf(a)+p.z*sinf(a),p.y,p.z*cosf(a)-p.x*sinf(a)};}
    // How far down the line it has come. Off at a run, then slower as the roofs come up.
    static float gone(float t){return Track::LOCK+80*Track::run(LEAVE,LEAVE+1.1f,t)-50*Track::run(44.6f,47.6f,t);}
    explicit Dive(float t):seconds(t){
        const Track::Stand s=track().stand(gone(t));at=s.at;x=s.x;y=s.y;z=s.z;
        auto on=[&](V p){return x*p.x+y*p.y+z*p.z;};
        lamp[0]=at+on(World::LAMP[0]);lamp[1]=at+on(World::LAMP[1]);head=at+on(World::SEEK);
        beam=norm(on({.05f*sinf(.8f*t),-.42f-.05f*sinf(.55f*t),1}));        // down the line, and a little below it
        // Its breath, let go now and then, climbs behind it.
        for(int k=0;k<WAKE;k++){
            const float every=.17f,born=(floorf(t/every)-k)*every,age=t-born;const uint32_t id=hash32(uint32_t(int(floorf(t/every))-k)*97u+11);
            air[k]=born<LEAVE+.9f?0:(.55f+1.1f*rnd(id))*ss(0,.12f,age)*ss(WAKE*every,WAKE*every-.7f,age);
            const V r={rnd(id+1)-.5f,rnd(id+2)-.5f,rnd(id+3)-.5f};
            bubble[k]=track().stand(gone(born)).at+V{0,16,0}+r*V{20,12,20}+V{3.5f*sinf(age*4+id%7),age*(27+16*rnd(id+4)),0};
        }
    }
    Instance stand(const Mesh& m)const{Instance i;i.mesh=&m;i.x=x;i.y=y;i.z=z;i.at=at;return i;}
    // The same in a frame that has been turned round the tower.
    Dive turned(float yaw)const{
        Dive q=*this;for(V* p:{&q.at,&q.lamp[0],&q.lamp[1],&q.head,&q.beam,&q.x,&q.y,&q.z})*p=round(yaw,*p);
        for(V& p:q.bubble)p=round(yaw,p);
        return q;
    }
    // What its lamps and its wake add along a ray, up to where the ray ends.
    V light(V o,V d,float far)const{
        V sum;const float on=lit?ss(40.0f,41,seconds):0;if(on<=0)return sum;
        const V w=o-head;const float dw=dot(d,w),near=dot(w,w)-dw*dw;
        if(near>sq(420.f))return sum;
        auto spot=[&](V p,V ink,float core,float r,float halo){
            const V l=p-o;const float b=dot(l,d);if(b<=0||b>far+6)return;
            const float q=dot(l,l)-b*b;if(q<sq(130))sum+=ink*(core*expf(-q/(r*r))+halo*sq(1/(1+q/200))*ss(sq(130),0,q));};
        for(int k=0;k<2;k++)spot(lamp[k],V{1,.60f,.20f}*on,1.5f,1.9f,.040f);
        spot(head,V{.72f,1,.94f}*on,1.9f,2.4f,.05f);
        if(near<sq(170.f))for(int k=0;k<WAKE;k++)if(air[k]>0){
            const V l=bubble[k]-o;const float b=dot(l,d);if(b<=0||b>far)continue;
            const float q=(dot(l,l)-b*b)/sq(air[k]+.5f);if(q<6)sum+=V{.20f,.42f,.38f}*(.55f*expf(-q)*min(1.f,air[k]));}
        // The cone, by the nearest points of the ray and the beam.
        const float b=dot(d,beam),bw=dot(beam,w),den=max(1e-4f,1-b*b),s=(b*bw-dw)/den,a=(bw-b*dw)/den;
        if(s>0&&a>-2){
            const V m=w+d*s-beam*a;const float r=2.4f+max(0.f,a)*.235f,e=sqrtf(dot(m,m))/r;
            if(e<1.25f)sum+=V{.34f,.66f,.62f}*(on*.30f*ss(1.25f,.45f,e)*ss(-2,5,a)*expf(-max(0.f,a)/150)/(1+max(0.f,a)/90)*ss(-r,r,far-s)
                *(1+.28f*field.f((o.x+d.x*s)*1.3f,(o.y+d.y*s)*1.3f-seconds*22)));
        }
        return sum;
    }
};
