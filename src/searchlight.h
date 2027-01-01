#pragma once
#include "shoal.h"
#include "aura.h"
// The searchlights of the city: some on its roofs, feeling about in the water, and some at the feet of its towers, washing them from
// below. Each stands on something, and what stands in its light throws a shadow into the water behind it. One set for every camera.
struct Searchlights {
    static constexpr int ROOFS=7,FEET=16,ACROSS=24;static constexpr float OPENS=.060f,FOOT=5,RIM=1.2f,LONG=900;      // how fast a beam widens, how wide it starts
    struct Lamp {V at,to,u,v;};
    Lamp lamp[ROOFS+FEET]={};int count=0;
    vector<float> stops;                                               // how far each part of each beam gets before it meets something
    struct Place {V at,wall;bool roof;};
    static V sway(float x,float z){return{.34f*x,1,.10f+.22f*z};}        // as far as one on a roof feels about
    // Where there is room for one: the city itself is asked, once.
    static const vector<Place>& places(){static const vector<Place> all=look();return all;}
    static vector<Place> look(){
        const Scene city=Fauna::Shoal::walls();const auto high=[&](float x,float z){Hit h;return city.nearest({x,1500,z},{0,-1,0},h)?1500-h.t:-999.f;};
        struct Found {Place p;float worth;};vector<Found> roof,foot;constexpr int X=160,Z=112;constexpr float STEP=12;constexpr P MIDDLE={170,-520};      // most of them where most is going on
        vector<Found> own[2][Z];
        #pragma omp parallel for schedule(dynamic,1)
        for(int k=0;k<Z;k++)for(int i=0;i<X;i++){
            const P at={-960+i*STEP,-1120+k*STEP};const float y=high(at.x,at.y),low=Rapture::ground(at);if(y<-900)continue;
            if(y>low+150){                                            // a roof of stone, not the statue or a dome of glass; level, and nothing higher close to it; rather at the front than behind the rest
                Hit h;city.nearest({at.x,y+1,at.y},{0,-1,0},h);const Mat m=city.all[h.inst].mesh->skin[h.tri].mat;
                bool level=m==CITY||m==CONCRETE;float round=0;for(int n=0;n<8;n++){const float a=n*TAU/8,near=high(at.x+5*cosf(a),at.y+5*sinf(a));level=level&&fabsf(near-y)<2;round=max(round,high(at.x+60*cosf(a),at.y+60*sinf(a)));}
                for(int n=0;n<8&&level;n++){const float a=n*TAU/8;const V to=norm(sway(cosf(a),sinf(a)));Hit up;if(city.nearest(V{at.x,y+3,at.y}+to*3,to,up)&&up.t<300)level=false;}
                if(level&&round<y+30)own[0][k].push_back({{{at.x,y+3,at.y},{},true},y+.25f*at.y});
                continue;}
            if(y>low+6)continue;
            for(int n=0;n<16;n++){const float a=n*TAU/16;const V to={cosf(a),0,sinf(a)},from={at.x,y+40,at.y};Hit h;if(!city.nearest(from,to,h)||h.t<9||h.t>30)continue;      // the foot of a tower
                Hit up;if(!city.nearest(from+V{0,170,0},to,up)||up.t>h.t+30)continue;const V p={at.x,y+3,at.y};const V aim=norm(V{0,1,0}+to*.035f);Hit free;if(city.nearest(p+aim*6,aim,free)&&free.t<230)continue;
                const V in=from+to*(up.t+12);own[1][k].push_back({{p,to,false},high(in.x,in.z)-.4f*h.t-.45f*len(at-MIDDLE)});break;}
        }
        for(int k=0;k<Z;k++){roof.insert(roof.end(),own[0][k].begin(),own[0][k].end());foot.insert(foot.end(),own[1][k].begin(),own[1][k].end());}
        vector<Place> all;const auto pick=[&](vector<Found>& from,int want,float apart){
            std::stable_sort(from.begin(),from.end(),[](const Found& a,const Found& b){return a.worth>b.worth;});int got=0;
            for(const Found& f:from){if(got==want)break;bool room=true;for(const Place& q:all)if(q.roof==f.p.roof&&len(P{q.at.x-f.p.at.x,q.at.z-f.p.at.z})<apart)room=false;if(room){all.push_back(f.p);got++;}}};
        pick(roof,ROOFS,230);pick(foot,FEET,110);return all;
    }
    void shine(const Scene& city,float seconds){
        const auto& all=places();count=int(all.size());stops.assign(size_t(count)*ACROSS*ACROSS,LONG);
        #pragma omp parallel for schedule(dynamic,1)
        for(int k=0;k<count;k++){const Place& p=all[k];Lamp& q=lamp[k];
            const float slow=.10f+.02f*(k%4),own=2.1f*k;
            q.at=p.at;q.to=norm(p.roof?sway(sinf(seconds*slow*2.2f+own),cosf(seconds*slow*1.7f+2*own)):V{0,1,0}+p.wall*.035f);q.u=norm(cross(q.to,V{0,0,1}));q.v=cross(q.to,q.u);
            for(int n=0;n<ACROSS*ACROSS;n++){const float x=((n%ACROSS+.5f)/ACROSS*2-1)*RIM,y=((n/ACROSS+.5f)/ACROSS*2-1)*RIM;if(x*x+y*y>sq(RIM+.1f))continue;
                const V side=q.u*x+q.v*y;Hit hit;if(city.nearest(q.at+side*FOOT,norm(q.to+side*OPENS),hit))stops[size_t(k)*ACROSS*ACROSS+n]=hit.t;}}
    }
    // How bright it is at `p` in the beam of lamp k, and how far up that is. Less where the beam is wider, as it is the same light.
    float in(int k,V p,float& a,float spare=0)const{
        const Lamp& q=lamp[k];const V m=p-q.at;a=dot(m,q.to);if(a<=0||a>=LONG)return 0;const float r=FOOT+a*OPENS,x=dot(m,q.u)/r,y=dot(m,q.v)/r,off=sqrtf(x*x+y*y);if(off>=RIM)return 0;
        const int cx=int(clamp((x/RIM+1)*.5f*ACROSS,0,ACROSS-1)),cy=int(clamp((y/RIM+1)*.5f*ACROSS,0,ACROSS-1));if(stops[(size_t(k)*ACROSS+cy)*ACROSS+cx]<a-spare)return 0;
        return ss(RIM,.25f,off)*ss(0,16,a)*expf(-a/330)/(r*r);}
    static constexpr V INK={.30f,.86f,.78f};static constexpr float RED=Aura::TAKES.x-Aura::TAKES.y;      // the water takes the red out of it on the way
    // What the water in the beams throws to a lens at `o`, as far as `far`.
    V water(V o,V d,float far,float sigma,float jitter)const{
        float sum=0,red=0;constexpr float T2=1+sq(OPENS*RIM),TIP=FOOT/OPENS;
        for(int k=0;k<count;k++){const Lamp& q=lamp[k];
            // Where the look goes into the cone and where it comes out.
            const V w=o-(q.at-q.to*TIP);const float b=dot(d,q.to),e=dot(w,q.to),A=b*b*T2-1,B=b*e*T2-dot(d,w),C=e*e*T2-dot(w,w),D=B*B-A*C;if(D<=0||fabsf(A)<1e-6f)continue;
            const float root=sqrtf(D);float s0=0,s1=far;
            if(A<0){s0=(-B+root)/A;s1=(-B-root)/A;}else if(b>0)s0=(-B+root)/A;else s1=(-B-root)/A;
            s0=max(s0,0.f);s1=min(s1,far);
            if(fabsf(b)>1e-4f){const float x=(TIP-e)/b,y=(TIP+LONG-e)/b;s0=max(s0,min(x,y));s1=min(s1,max(x,y));}if(s1<=s0)continue;
            constexpr int N=6;const float step=(s1-s0)/N;float a;
            for(int n=0;n<N;n++){const float t=s0+(n+jitter)*step;const float c=in(k,o+d*t,a)*step*expf(-t*sigma*.8f);sum+=c;red+=c*expf(-(a+t)*RED);}
        }
        return INK*V{red,sum,sum}*4.2f;}
    // And what falls on a wall.
    V falls(V p,V n)const{float sum=0,red=0,a=0;for(int k=0;k<count;k++){const float on=-dot(n,lamp[k].to);const float c=in(k,p,a,9);if(c>0){const float e=c*(.10f+max(0.f,on));sum+=e;red+=e*expf(-a*RED);}}return INK*V{red,sum,sum}*400;}
};
