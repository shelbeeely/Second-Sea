#pragma once
#include "shoal.h"
// What swims and drifts round the city at one moment, as one mesh for the fish and one for the jellyfish, both in the frame of the city.
namespace Fauna {
// What pushes through the water opens a way in a school: nobody is nearer to it than `r`, and far off nothing changes. The room that the
// fish have between them stays what it was.
inline V parted(V p,const vector<Body>& all){
    for(const Body& q:all){const V d=q.b-q.a;const V on=q.a+d*clamp(dot(p-q.a,d)/max(1e-6f,dot(d,d))),off=p-on;const float l=sqrtf(dot(off,off))+1e-4f;if(l<6*q.r)p=on+off*(cbrtf(l*l*l+q.r*q.r*q.r)/l);}
    return p;}

inline void put(Mesh& fry,Mesh& gels,const std::string& cache,float t,const View& lens,const vector<Body>& all){
    fry=Mesh();gels=Mesh();gels.clear=true;if(t<0)return;
    // How long it is on a picture 1920 wide, and whether it can be on it at all.
    const auto on=[&](V p,float len,float& big,float& far){const V l=lens.local(p-lens.eye);if(l.z<-len||l.z>2600)return false;far=max(2.f,l.z);big=lens.F*len/far;const float x=lens.center.x+lens.F*l.x/far,y=lens.center.y-lens.F*l.y/far;return x>-big-120&&x<WIDTH+big+120&&y>-big-1300&&y<HEIGHT+big+1300;};
    const Shoal& s=shoal(cache);const auto& bands=schools();Builder b(fry);b.mat=FISH;float big,far;
    for(size_t k=0;k<bands.size();k++){const Build& like=build(bands[k].kind);const Swims& w=SWIMS[bands[k].kind];
        for(int i=0;i<bands[k].count;i++){
            const auto q=s.at(k,i,t);const V at=parted(q.at,all);if(!on(at,like.length,big,far)||big<.7f)continue;
            const uint32_t h=hash32(uint32_t(k*100003+i));Pose p;p.at=at;p.ahead=norm(parted(q.at+q.go,all)-at+V{0,0,1e-5f});p.beat=q.beat+rnd(h);p.size=.88f+.24f*rnd(h+1);
            p.push=clamp(.55f+.5f*q.pace/w.cruise,.35f,1.5f);const float slow=max(q.pace,.3f*w.cruise);p.turn=clamp(q.turn*like.length/slow,-.9f,.9f);
            // It leans into a turn, and no fish hangs quite upright: that is what makes a school glitter, in waves that run
            // through it.
            const float roll=clamp(q.turn*.30f,-.6f,.6f)+.11f*sinf(t*(1.1f+.9f*rnd(h+2))+TAU*rnd(h+3))+.16f*(rnd(h+4)-.5f)+(bands[k].kind==HERRING?.42f*field.n(at.x*.030f+at.z*.022f-.55f*t,at.y*.035f+.2f*t):0);const V side=norm(cross(p.ahead,V{0,1,0}));p.up=norm(cross(side,p.ahead)*cosf(roll)-side*sinf(roll));
            fish(b,bands[k].kind,p,big<9?0:big<46?1:2);}}
    fry.build();
    for(const Drift& d:drifters()){Jelly j=drifter(d,t);j.at=parted(j.at,all);if(!on(j.at-V{0,d.mane?3*d.wide:0,0},d.wide*(d.mane?9:2),big,far))continue;jelly(gels,j,lens.F*d.wide/far>26,far/lens.F);}
    gels.build();
}
}
