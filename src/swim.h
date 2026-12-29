#pragma once
#include "crash.h"
// Between the wreck and the bathysphere: he swims to the lighthouse and climbs its steps. There is one swim, in the
// lighthouse's own frame, and each camera has its own place in it: his eyes, close behind him, or outside and drawing away.
namespace Swim {
constexpr float FROM=25.5f,TO=36,LANDS=5.7f;                           // on the clock of the story; the last in seconds of the swim
inline bool on(const Cut& c){return c.shot==6&&c.t>=FROM-.001f&&c.t<TO;}
// In from the south to the foot of the western flight, up it to the landing with the four lamps, and about to the
// door, which looks east. It is quicker than a man goes: the swell carries him in, and he has reason to run.
struct Key {float s;V at;};
constexpr Key WAY[]={{-2.6f,{-14,-375,246}},{0,{-3,-375,190}},{3.f,{11,-375,126}},{LANDS,{25,-369.5f,68}},{8.1f,{54,-349,38}},{8.9f,{64,-347,22}},{9.6f,{62,-343.4f,8}},{10.3f,{61,-343,-1.6f}},{11.6f,{60.4f,-343,-2.4f}}};
inline V way(float s){
    constexpr int N=sizeof WAY/sizeof*WAY;int k=1;while(k<N-3&&s>WAY[k+1].s)k++;
    const Key &a=WAY[k],&b=WAY[k+1];const float d=b.s-a.s,u=clamp((s-a.s)/d);
    const V in=(b.at-WAY[k-1].at)*(d/(b.s-WAY[k-1].s)),out=(WAY[k+2].at-a.at)*(d/(WAY[k+2].s-a.s));
    return a.at*((1+2*u)*sq(1-u))+in*(u*sq(1-u))+b.at*(u*u*(3-2*u))+out*(u*u*(u-1));
}
// Which way he faces, smoothed over so much time.
inline V ahead(float s,float over){V d=way(min(10.3f,s+over))-way(s-over);d.y=0;d=norm(d);return norm(mix(d,V{-1,0,-.05f},ss(9.2f,10.1f,s)));}
inline float upright(float s){return ss(LANDS-.7f,LANDS+.9f,s);}
constexpr float STROKE=2.1f;                                           // seconds for both arms
struct Man {V hip,up,fwd,side;float water,pose;};
inline Man man(const Plate& p){
    const float s=p.c.t-FROM,stands=upright(s);const V at=way(s),flat=ahead(s,.35f);Man m;
    m.water=SEA+p.ocean.height({at.x,at.z},9);
    const float lean=mix(1.02f+.07f*sinf(TAU*s/STROKE),mix(.30f,.06f,ss(8.4f,9.6f,s)),stands),roll=.07f*sinf(TAU*s/STROKE)*(1-stands);
    m.side=norm(cross(flat,V{0,1,0}));                                 // to his right
    m.up=norm(V{0,cosf(lean),0}+flat*sinf(lean)+m.side*roll);m.fwd=norm(cross(m.up,m.side));m.side=norm(cross(m.fwd,m.up));
    const float afloat=m.water+2.1f-7.4f*m.up.y+.35f*sinf(2*TAU*s/STROKE),afoot=at.y+8.6f+.35f*fabsf(sinf(PI*s/.45f))*ss(10.4f,9.8f,s);
    m.hip={at.x,mix(afloat,s<LANDS?max(afoot,afloat):max(afoot,min(afloat,afoot+2)),stands),at.z};
    m.pose=s<LANDS-.4f?.45f+fract(s/STROKE)*4.2f:4.4f+1.55f*(.5f-.5f*cosf(TAU*(min(s,10.2f)-LANDS)/.9f));
    return m;
}
inline V eyes(const Man& m){return m.hip+m.up*7.7f+m.fwd*1.2f;}
// Put the lens there. It stays level, as everywhere; `row` is where the horizon stands.
inline void look(Plate& p,V eye,float yaw,float lens,float row){
    Cut& c=p.c;const V fwd={-sinf(yaw),0,-cosf(yaw)},right={cosf(yaw),0,-sinf(yaw)};
    c.yaw=yaw;c.lens=lens;c.size=lens/max(20.f,-dot(eye,fwd));c.horizon=row;c.line=1500;
    c.lamp={960-dot(eye,right)*c.size,row+eye.y*c.size};
    p.ocean.crest-=1.15f*p.ocean.roll*Ocean::HIGH;                     // toss() adds it again
    p.cam=c.view();p.toss(mix(.42f,1.8f,c.gale));p.ocean.calm=max(p.ocean.calm,.35f);
    p.set=Scene{};p.rig=Rig{};p.stage();
}
inline void frame(Plate& p){
    const float s=p.c.t-FROM,stands=upright(s);
    if(p.pov==Plate::WIDE)return;                                      // its way out is in cut.h, for it goes on into the descent
    for(int k=0;k<2;k++){                                              // twice, for the sea near the lens lies as the lens does
        const Man m=man(p);
        const V back=ahead(s-.35f,.8f);
        auto yaw=[](V d){return atan2f(-d.x,-d.z);};
        if(p.pov==Plate::JACK){const float sway=(1-stands)*sinf(TAU*s/STROKE);look(p,eyes(m)+m.side*(.5f*sway)+V{0,1.2f*(1-stands),0},yaw(ahead(s+.25f,.6f))+.03f*sway,980,mix(470.f,560.f,stands)+16*sway*sway);}
        else{V e=m.hip-back*mix(60.f,46.f,stands)+m.side*mix(9.f,4.f,stands);e.y=max(SEA+p.ocean.height({e.x,e.z},9)+13,m.hip.y+12);look(p,e,yaw(back)+.05f,1150,430);}
    }
}
}
// The man himself, and the white water he makes. Not with his own eyes: there he sees his hands.
void Plate::swimmer(){
    if(!Swim::on(c)||c.size<=0)return;
    const float s=c.t-Swim::FROM,stroke=fract(s/Swim::STROKE),wet=1-Swim::upright(s);
    const Swim::Man man=Swim::man(*this);
    Mesh m;Builder b(m);
    if(pov==JACK){
        // His own arms over the water, one after the other, and at the end his hand on the door.
        b.X=cam.right;b.Y=cam.up;b.Z=cam.fwd*-1;b.O=cam.eye;
        const float push=ss(9.7f,10.3f,s),down=ss(Swim::LANDS-.8f,Swim::LANDS-.2f,s);
        for(float e:{-1.f,1.f}){
            const float a=TAU*(stroke+(e>0?.5f:0));
            V wrist={e*(1.45f+.35f*cosf(a)),-1.75f+1.25f*cosf(a)-5*down,-3.5f-2.3f*sinf(a)},elbow={e*(2.5f+.4f*cosf(a)),-2.9f+.7f*cosf(a)-5*down,-1.2f-1.3f*sinf(a)};
            if(e>0&&push>0){wrist=mix(V{2.4f,-4.4f,-2.6f},V{1.25f,-.95f,-5.2f},push);elbow=mix(V{2.8f,-5.4f,-.8f},V{2.2f,-2.5f,-2.9f},push);}
            else if(down>=1)continue;
            Crash::arm(b,e,{e*2.5f,-3.3f-5*down*(push>0?0:1),.6f},elbow,wrist,e>0&&push>0?1.f:.75f);
        }
    }else{
        b.O=man.hip;b.X=man.side*-1;b.Y=man.up;b.Z=man.fwd;
        JackSwim::draw(b,man.pose);
    }
    if(m.face.empty())return;
    m.build();
    // Foam round him and behind him, and what his hands throw up.
    if(wet>.05f){
        const V along=Swim::ahead(s,.35f);RNG r{uint32_t(1907)};
        for(int i=0;i<520;i++){
            const float life=r(.5f,2.2f),born=s-fract(s/life+r())*life,age=s-born,arm=i%2?1.f:-1.f;const V was=Swim::way(born),side=norm(cross(along,V{0,1,0}));
            const bool thrown=i%5==0;const float a=r(-1.f,1.f),b=r(-1.f,1.f);
            V q=was+along*(thrown?10+3*b:4*b-2)+side*((thrown?arm*4.2f:0)+(2.5f+2.2f*age)*a);
            q.y=SEA+ocean.height({q.x,q.z},5)+.25f;float light=.085f*ss(life,.3f*life,age)*min(1.f,age*8),size=r(.25f,.8f)*(1+.5f*age);
            if(thrown){if(age>.6f||born<0)continue;q.y+=r(6.f,17.f)*age-40*age*age;q+=side*(a*7*age);size=r(.12f,.34f);light=.5f*(1-age/.6f);}
            const float far=dot(q-cam.eye,cam.fwd);if(far<9)continue;
            const P at=cam.project(q);const float w=size*c.lens/far;if(w<.25f)continue;
            disc(at,w*(thrown?1.f:1.9f),w*(thrown?1.f:.45f),V{.30f,.38f,.41f}*(.55f+3*squall),light*wet*ss(9,30,far));
        }
    }
    const P mid=cam.project(man.hip+man.up*3);const float far=dot(man.hip-cam.eye,cam.fwd),r=16*c.lens/max(20.f,far);
    const V lampward=norm(V{58,-325,0}-man.hip);
    const bool mine=pov==JACK;
    box(mine?0:mid.x-r,mine?0:mid.y-r,mine?WIDTH:mid.x+r,mine?HEIGHT:mid.y+r,[&](V& out,float x,float y){
        V sum;float cover=0;constexpr int N=6;
        for(int k=0;k<N;k++){
            const float jx=(fract(.7548777f*(k+1))-.5f)*px,jy=(fract(.5698403f*(k+1))-.5f)*px;const V d=cam.ray(x+jx,y+jy);Hit h;
            if(!m.cast<false>(cam.eye,d,h))continue;
            const V q=cam.eye+d*h.t;if(q.y<SEA+ocean.height({q.x,q.z},3)-.2f&&s<Swim::LANDS+1.2f)continue;
            const Mesh::Skin& t=m.skin[h.tri];const V n=norm(t.n[0]*(1-h.u-h.v)+t.n[1]*h.u+t.n[2]*h.v);
            const float rim=sq(1-fabsf(dot(n,d))),glow=max(0.f,dot(n,lampward)),sky=.5f+.5f*n.y;
            cover++;sum+=V{.010f,.017f,.022f}*((t.mat==SKIN?1.5f:1.f)*(.25f+sky*(.8f+4*squall)))+V{1.f,.50f,.18f}*(.10f*glow+.22f*rim*max(0.f,.3f-n.z))+V{.30f,.42f,.50f}*(rim*(.05f+1.6f*squall));
        }
        if(cover>0)out=mix(out,sum/cover,cover/N);
    });
}
