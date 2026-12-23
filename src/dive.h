#pragma once
#include "model.h"
// The bathysphere: a round ball that rides down into the city on a track. It
// waits in the lock, runs out over the sill when the doors are open and follows
// the line all the way down.
// All of it is worked out from the clock, in the lighthouse's own frame, so the
// running sea of the farewell and the one in the bottle have it in the same place.
struct Dive {
    static constexpr float LEAVE=40.4f;                     // the doors are open
    static inline bool lit=true;                            // tests/bottle.cpp puts the lamps out, to see what they add
    static constexpr V CRABS={-80,-645,146};               // a ledge of the rock
    static constexpr V CITY={-578,1168,-900};               // what to add for the same place in the frame of the city, abyss.h
    static constexpr V STATUE={746,-816,600};                // the face of the great statue: {168,352,-300} in the city
    float glare=0;                                          // far off, a lamp spreads this much further than it is wide
    float seconds;V at,lamp[2],head,beam;                   // its middle; two amber lamps; the searchlight and where it points
    V x,y,z;                                                // how it stands on the line: right, up, ahead
    static constexpr int WAKE=16;
    V bubble[WAKE];float air[WAKE];                         // what it leaves behind it: where, and how large
    static V round(float a,V p){return{p.x*cosf(a)+p.z*sinf(a),p.y,p.z*cosf(a)-p.x*sinf(a)};}
    // How far it has come. Slowly past the rock and what lives on it; then something
    // takes hold of it, and it runs, out over the city. It slows at the statue, turns, and
    // goes in through the arches at one every beat, and is gone before the sign is up.
    static float gone(float t){return Track::LOCK+50*ramp(LEAVE,LEAVE+1.2f,t)+154.73f*ramp(46.5f,48.6f,t)-86.73f*ramp(51.6f,53,t)-43*ramp(54,54.9f,t)-75*ramp(59.75f,61.35f,t);}
    static constexpr float ARCH[4]={55.5f,56.25f,57,57.75f},IN=58.65f;    // when it is at each arch, and at the rim
    explicit Dive(float t):seconds(t){
        // It keeps nearly level, leans into its turns and is never quite still.
        const Track::Stand s=track().stand(gone(t));at=s.at;z=norm(V{s.z.x,s.z.y*mix(1.f,.45f,ss(41,42.5f,t)),s.z.z});x=norm(cross(V{0,1,0},z));y=cross(z,x);
        const float sway=ss(43,45.5f,t)*ss(54.8f,53,t),turn=cross(track().stand(gone(t-.15f)).z,track().stand(gone(t+.15f)).z).y/.3f,lean=clamp(.16f*turn,-.26f,.26f)+.03f*sway*sinf(1.1f*t);
        {const V a=x*cosf(lean)-y*sinf(lean);y=y*cosf(lean)+x*sinf(lean);x=a;}
        at+=s.x*(1.5f*sway*sinf(.83f*t+1))+V{0,2.2f*sway*sinf(.71f*t),0};
        auto on=[&](V p){return x*p.x+y*p.y+z*p.z;};
        lamp[0]=at+on(World::LAMP[0]);lamp[1]=at+on(World::LAMP[1]);head=at+on(World::SEEK);
        // The searchlight looks ahead and a little down. Beside the rock it is turned on the
        // rock, close by, and rests on what clings there; then it swings out over open
        // water. At the statue it looks that in the face, and in the arches straight ahead.
        beam=norm(on({.05f*sinf(.8f*t),mix(-.42f,-.03f,ss(53.2f,54.8f,t))-.05f*sinf(.55f*t)*ss(54.8f,53,t),1}));
        static const struct {float t;V d;} look[]={{42.2f,{.86f,-.42f,.28f}},{42.8f,{.70f,-.68f,-.22f}},{43.5f,{-.50f,-.58f,-.64f}},{44.2f,{-.58f,-.44f,-.70f}},
            {45.4f,{-.36f,-.38f,-.86f}},{47.7f,{-.05f,-.40f,-.91f}}};
        const int n=std::size(look);V aim=look[n-1].d;
        for(int k=1;k<n;k++)if(t<look[k].t){aim=norm(mix(look[k-1].d,look[k].d,smooth((t-look[k-1].t)/(look[k].t-look[k-1].t))));break;}
        aim=norm(mix(aim,norm(CRABS-head),ss(45.0f,45.6f,t)*ss(47.2f,46.5f,t)));
        beam=norm(mix(beam,aim,ss(41.4f,42.3f,t)*ss(48.2f,46.9f,t)));
        beam=norm(mix(beam,norm(STATUE-head),ss(49.8f,51.3f,t)*ss(54.2f,53.0f,t)));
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
    // Its searchlight, pale and a little blue, for what it falls on.
    V glow()const{return V{.62f,.88f,1.14f}*(lit?ss(40.0f,41,seconds):0);}
    // What its lamps and its wake add along a ray, up to where the ray ends.
    V light(V o,V d,float far)const{
        V sum;const float on=lit?ss(40.0f,41,seconds):0;if(on<=0)return sum;
        const V w=o-head;const float dw=dot(d,w),near=dot(w,w)-dw*dw;
        if(near>sq(420.f))return sum;
        auto spot=[&](V p,V ink,float core,float wide,float halo){
            const float r=wide+glare;
            const V l=p-o;const float b=dot(l,d);if(b<=0||b>far+6)return;
            const float q=dot(l,l)-b*b;if(q<sq(130))sum+=ink*(core*expf(-q/(r*r))+halo*sq(1/(1+q/200))*ss(sq(130),0,q));};
        for(int k=0;k<2;k++)spot(lamp[k],V{1,.60f,.20f}*on,1.5f,1.9f,.040f);
        spot(head,V{.74f,.94f,1}*on,1.9f,2.4f,.05f);
        if(near<sq(170.f))for(int k=0;k<WAKE;k++)if(air[k]>0){
            const V l=bubble[k]-o;const float b=dot(l,d);if(b<=0||b>far)continue;
            const float q=(dot(l,l)-b*b)/sq(air[k]+.5f);if(q<6)sum+=V{.20f,.42f,.38f}*(.55f*expf(-q)*min(1.f,air[k]));}
        // The cone, by the nearest points of the ray and the beam.
        const float b=dot(d,beam),bw=dot(beam,w),den=max(1e-4f,1-b*b),s=(b*bw-dw)/den,a=(bw-b*dw)/den;
        if(s>0&&a>-2){
            const V m=w+d*s-beam*a;const float r=2.4f+max(0.f,a)*.235f,e=sqrtf(dot(m,m))/r;
            if(e<1.25f)sum+=V{.42f,.62f,.70f}*(on*.30f*ss(1.25f,.45f,e)*ss(-2,5,a)*expf(-max(0.f,a)/150)/(1+max(0.f,a)/90)*ss(-r,r,far-s)
                *(1+.28f*field.f((o.x+d.x*s)*1.3f,(o.y+d.y*s)*1.3f-seconds*22)));
        }
        return sum;
    }
};
