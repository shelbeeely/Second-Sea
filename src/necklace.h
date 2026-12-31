#pragma once
#include "bubble.h"
#include "luggage.h"
// A string of pearls that has torn, after the owner's clip (37243): a thread, and beads that slide along it, off its ends
// and go down by themselves. The fifties wore them of glass filled with wax, and those sink slowly. Everything in decimetres.
namespace Crash {
struct Necklace {
    static constexpr float LONG=6.6f,STEP=.11f,SINKS=1.13f,THREAD=.013f,BEGINS=-.35f,RUBS=6.7f,FRAME=1/24.f;static constexpr int NODES=61,BEADS=36,STEPS=20;
    struct Bead {float s,ds,r;bool on;V at,move;float left=1e9f;};     // how far along the thread, how fast that goes, and when it came off
    vector<V> x,v;vector<Bead> beads;vector<V> track;
    static float heavy(float r){return 4.18879f*r*r*r;}                // the water it takes the place of
    V along(float s)const{const float f=clamp(s/STEP,0.f,NODES-1.001f);const int i=int(f);return mix(x[i],x[i+1],f-i);}
    V way(float s)const{const int i=int(clamp(s/STEP,0.f,NODES-1.001f));return norm(x[i+1]-x[i]);}
    void begin(V at,Quat turn,float shaken){
        for(int i=0;i<NODES;i++)x.push_back(at+turn.rotate(Luggage::pearl(i)));
        for(int n=0;n<60;n++)taut();
        v.assign(NODES,{});RNG r{37243};float s=.30f;
        for(int i=0;i<BEADS;i++){                                      // the largest in the middle; they were shaken into groups when it tore
            const float size=mix(.060f,.090f,sinf(PI*(i+.5f)/BEADS));s+=size;const float end=min(s,LONG-s),group=.35f*shaken*sinf(2.3f*(i/7)+1);
            beads.push_back({s,(s<LONG/2?-1:1)*shaken*expf(-end/2.0f)+group+r(-.1f,.1f)*shaken,size,true,{},{}});s+=size+.004f;
        }
    }
    void taut(){
        const auto hold=[&](int i,int j,float far,bool least){const V d=x[j]-x[i];const float l=sqrtf(dot(d,d))+1e-6f;if(least&&l>far)return;const V p=d*(.5f*(l-far)/l);x[i]+=p;x[j]=x[j]-p;};
        for(int i=0;i+2<NODES;i++)hold(i,i+2,1.35f*STEP,true);
        for(int i=0;i+1<NODES;i++)hold(i,i+1,STEP,false);
        for(int i=NODES-1;i-->0;)hold(i,i+1,STEP,false);
    }
    // `flow` is how the water moves there, and `meets` how far and which way out of what is solid.
    template<class Flow,class Meets> void step(float t,float dt,Flow flow,Meets meets){
        constexpr float G=Bubble::G,HOLDS=.5f*.6f*PI;const V down{0,-1,0};
        vector<V> push(NODES);vector<float> mass(NODES,4e-4f),drag(NODES,.6f*2*THREAD*STEP);
        const vector<V> was=x,before=v;
        for(const Bead& b:beads)if(b.on){const float f=clamp(b.s/STEP,0.f,NODES-1.001f);const int i=int(f);const float w=heavy(b.r);
            for(int e:{0,1}){const float k=e?f-i:1-f+i;mass[i+e]+=k*w*(SINKS+.5f);push[i+e]+=down*(k*w*(SINKS-1)*G);drag[i+e]+=k*HOLDS*b.r*b.r;}}
        for(int i=0;i<NODES;i++){const V stream=flow(x[i],t);V u=v[i]+push[i]*(dt/mass[i])-stream;u=u/(1+drag[i]/mass[i]*sqrtf(dot(u,u))*dt);v[i]=u+stream;x[i]+=v[i]*dt;}
        for(int n=0;n<14;n++)taut();
        const auto shove=[&](Bead& b,V d){if(!b.on){b.at+=d;return;}const float f=clamp(b.s/STEP,0.f,NODES-1.001f);const int i=int(f);const float a=1-f+i,c=f-i,k=1/(a*a+c*c);x[i]+=d*(a*k);x[i+1]+=d*(c*k);b.at+=d;};
        for(Bead& b:beads){
            if(b.on)b.at=along(b.s);
            else{const V stream=flow(b.at,t);const float w=heavy(b.r);V u=b.move+down*((SINKS-1)/(SINKS+.5f)*G*dt)-stream;u=u/(1+HOLDS*b.r*b.r/(w*(SINKS+.5f))*sqrtf(dot(u,u))*dt);b.move=u+stream;b.at+=b.move*dt;}
        }
        for(int sweep=0;sweep<3;sweep++)for(size_t i=0;i<beads.size();i++)for(size_t j=i+1;j<beads.size();j++){
            Bead &a=beads[i],&b=beads[j];const V d=b.at-a.at;const float far=a.r+b.r,l2=dot(d,d);if(l2>=far*far)continue;
            const float l=sqrtf(l2)+1e-6f;const V p=d*(.5f*(far-l)/l);shove(a,p*-1);shove(b,p);if(!a.on)a.move=a.move-p*(.5f/dt);if(!b.on)b.move+=p*(.5f/dt);
        }
        for(Bead& b:beads){const V d=meets(b.at,b.r);if(dot(d,d)==0)continue;shove(b,d);if(!b.on){const V n=norm(d);b.move=b.move-n*min(0.f,dot(b.move,n));}}
        for(int i=0;i<NODES;i+=2)x[i]+=meets(x[i],THREAD);
        for(int i=0;i<NODES;i++)v[i]=(x[i]-was[i])/dt;
        // Along the thread nothing holds them but the rubbing of a tight hole on waxed silk, a little less than they weigh there,
        // the next one, and the water, which a row of them parts once.
        for(Bead& b:beads){
            if(!b.on)continue;
            const int i=int(clamp(b.s/STEP,0.f,NODES-1.001f));const V e=way(b.s),u=v[i]+e*b.ds-flow(b.at,t);const float m=heavy(b.r)*(SINKS+.5f);
            const V pull=down*(heavy(b.r)*(SINKS-1)*G/m)-u*(.25f*HOLDS*b.r*b.r/m*sqrtf(dot(u,u)))-(v[i]-before[i])/dt;
            b.ds+=clamp(dot(pull,e),-30.f,30.f)*dt;const float rub=RUBS*dt;b.ds=fabsf(b.ds)>rub?b.ds-std::copysign(rub,b.ds):0;b.s+=b.ds*dt;
        }
        for(int n=0;n<4;n++)for(size_t i=1;i<beads.size();i++){Bead &a=beads[i-1],&b=beads[i];if(!a.on||!b.on)continue;const float deep=a.r+b.r-(b.s-a.s);if(deep<=0)continue;a.s-=deep/2;b.s+=deep/2;if(a.ds>b.ds)std::swap(a.ds,b.ds);}
        for(Bead& b:beads)if(b.on&&(b.s<0||b.s>LONG)){b.on=false;b.left=t;const V e=way(b.s);b.at=along(b.s)+e*(b.s<0?b.s:b.s-LONG);b.move=v[b.s<0?0:NODES-1]+e*b.ds;}
    }
    void keep(){track.insert(track.end(),x.begin(),x.end());for(const Bead& b:beads)track.push_back(b.at);}
    static constexpr int EACH=NODES+BEADS;
    V at(int i,float t)const{const int last=int(track.size()/EACH)-1;const float f=clamp((t-BEGINS)/FRAME,0.f,last-.001f);const int k=int(f);return mix(track[size_t(k)*EACH+i],track[size_t(k+1)*EACH+i],f-k);}
    void draw(Mesh& m,float t)const{
        Builder b(m);b.mat=BRASS;b.id=PAPER;vector<V> thread;for(int i=0;i<NODES;i++)thread.push_back(at(i,t));b.tube(thread,THREAD,THREAD,4);
        b.id=PEARL;for(int i=0;i<BEADS;i++)b.ball(at(NODES+i,t),beads[i].r,14);
    }
};
}
