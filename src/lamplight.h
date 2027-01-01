#pragma once
#include "aura.h"
#include "shoal.h"
// What fills the light field of aura.h: the city is looked at from everywhere in its water.
inline uint32_t Aura::made(){
    uint32_t h=MADE;for(const Instance& i:Fauna::Shoal::walls().all){const auto& all=i.mesh->face;h=hash32(h^uint32_t(all.size()));for(size_t k=0;k<all.size();k+=31){uint32_t u[3];memcpy(u,&all[k].a,12);h=hash32(h^u[0]);h=hash32(h^u[1]);h=hash32(h^u[2]);}}
    return h;}
inline void Aura::gather(){
    const Scene city=Fauna::Shoal::walls();Rig g;g.under=true;g.lamp=0;g.gate=0;g.dir={0,1,0};g.key={};g.zenith=V{.004f,.020f,.030f};g.ground=V{.006f,.120f,.055f};g.city=1.45f;g.neon=1;
    own.assign(size_t(X)*Y*Z,{});vector<char> good(own.size());
    #pragma omp parallel for schedule(dynamic,1)
    for(int n=0;n<Y*Z;n++){const int y=n/Z,z=n%Z;for(int x=0;x<X;x++){
        const V o=LOW+V{float(x),float(y),float(z)}*CELL;Cell& c=own[at(x,y,z)];const uint32_t seed=hash32(uint32_t(at(x,y,z))*2654435761u);const float turn=TAU*rnd(seed),up=rnd(seed+1);int open=0,near=0;
        for(int k=0;k<LOOKS;k++){
            const float h=1-2*(k+up)/LOOKS,r=sqrtf(max(0.f,1-h*h)),a=turn+k*2.3999632f;const V d{r*cosf(a),h,r*sinf(a)};Hit hit;if(!city.nearest(o,d,hit)){open++;continue;}
            // From inside a house one sees the backs of its walls.
            const auto& skin=city.all[hit.inst].mesh->skin[hit.tri];const V n_=skin.n[0]+skin.n[1]+skin.n[2];if(dot(city.all[hit.inst].out(n_),d)>0){near++;continue;}open++;
            Shader sh{city,g,seed+k*977u,0};V col=sh.shade(o,d,hit,1);if(!(fabsf(col.x+col.y+col.z)<1e9f))continue;const float peak=max({col.x,col.y,col.z});col*=min(1.f,5/(peak+1e-5f));
            col=col*V{expf(-hit.t*TAKES.x),expf(-hit.t*TAKES.y),expf(-hit.t*TAKES.z)}*(1.f/LOOKS);const float e[3]={col.x,col.y,col.z};
            for(int q=0;q<3;q++){c.v[4*q]+=e[q];c.v[4*q+1]+=e[q]*d.x;c.v[4*q+2]+=e[q]*d.y;c.v[4*q+3]+=e[q]*d.z;}
        }
        good[at(x,y,z)]=near<LOOKS/4;
    }}
    // Inside the houses it is what it is at their walls, or a dark seam would stand before every one.
    for(int pass=0;pass<6;pass++){vector<Cell> next=own;vector<char> now=good;
        #pragma omp parallel for
        for(int n=0;n<Y*Z;n++){const int y=n/Z,z=n%Z;for(int x=0;x<X;x++){if(good[at(x,y,z)])continue;Cell sum{};int got=0;
            for(int k=0;k<27;k++){const int a=x+k%3-1,b=y+k/3%3-1,c=z+k/9-1;if(a<0||b<0||c<0||a>=X||b>=Y||c>=Z||!good[at(a,b,c)])continue;for(int q=0;q<12;q++)sum.v[q]+=own[at(a,b,c)].v[q];got++;}
            if(got){for(float& q:sum.v)q/=got;next[at(x,y,z)]=sum;now[at(x,y,z)]=1;}}}
        own=next;good=now;}
}
