// The fish and the jellyfish of src/shoal.h and src/life.h: they swim as such animals do, in real time, and go through nothing.
#include "pipeline.h"
#include <cassert>
using namespace Fauna;
int main(){
    setvbuf(stdout,nullptr,_IOLBF,0);const Shoal& s=shoal("build/cache");const auto& all=schools();const Scene city=Shoal::walls();const size_t shark=all.size()-1;
    {const Shoal again("");assert(!memcmp(again.key,s.key,Shoal::fish()*Shoal::KEYS*sizeof(Shoal::Key)));}                     // the same in every process
    for(size_t k=0;k<all.size();k++){
        const School& q=all[k];const float len=build(q.kind).length;const Swims& w=SWIMS[q.kind];double walls=0,through=0,close=0,pairs=0;float fast=0,least=1e9f,high=0,jump=0,lag=0,inside=1e9f,stung=1e9f,together=0;
        #pragma omp parallel for schedule(dynamic,8) reduction(+:walls,through) reduction(max:fast,high,jump,lag) reduction(min:inside,stung)
        for(int i=0;i<q.count;i++){auto last=s.at(k,i,0);
            for(float t=.25f;t<=178;t+=.25f){
                const auto o=s.at(k,i,t);const V d=o.at-last.at;const float l=sqrtf(dot(d,d));Hit h;h.t=l+.4f*len;walls++;if(l>1e-4f&&city.nearest(last.at,d/l,h))through++;
                assert(std::isfinite(o.at.x+o.at.y+o.at.z+o.beat+o.turn));fast=max(fast,o.pace);high=max(high,o.at.y);jump=max(jump,l-.25f*w.burst*1.15f);
                // The tail beats as fast as the way it makes asks for.
                const float beats=float(uint32_t(lroundf((o.beat-last.beat)*Shoal::STROKE))&0xffff)/Shoal::STROKE,way=beats*.66f*len;lag=max(lag,fabsf(way-l)-.35f*l-.15f*len);
                if(k!=shark){const auto big=s.at(shark,0,t);const V off=length(big.at,big.go).off(o.at);inside=min(inside,sqrtf(dot(off,off)));for(const Drift& d:drifters())if(d.mane){const V off=stings(d,t).off(o.at);stung=min(stung,sqrtf(dot(off,off))/d.wide);}}
                last=o;}}
        for(float t=1;t<178;t+=11){vector<V> p;V go;for(int i=0;i<q.count;i++){const auto o=s.at(k,i,t);p.push_back(o.at);go+=o.go/float(q.count);}together+=sqrtf(dot(go,go))/17;
            #pragma omp parallel for reduction(+:close,pairs) reduction(min:least)
            for(size_t i=0;i<p.size();i++){float b=1e9f;for(size_t j=0;j<p.size();j++)if(j!=i){const V d=p[i]-p[j];b=min(b,dot(d,d));}b=sqrtf(b)/len;pairs++;close+=b<.25f;least=min(least,b);}}
        printf("%zu: %4d of kind %d. Fastest %.1f m/s, highest %.1f m under the sea, %.4f %% of its ways through a wall, %.2f %% nearer than a quarter of a length, together %.2f, the shark's middle no nearer than %.1f m, a lion's mane than %.1f of its width, jump %.2f\n",
            k,q.count,q.kind,fast/10,(SEA+Dive::CITY.y-high)/10,100*through/walls,100*close/pairs,together,k==shark?0:inside/10,k==shark?0:stung,jump);
        assert(through==0);assert(high<SEA+Dive::CITY.y-8);assert(fast<w.burst*1.2f);assert(jump<=0);assert(lag<=0);assert(close<=.01*pairs);assert(k==shark||(inside>7&&stung>1));
        assert(q.kind!=HERRING||together>.6f);                                                                                       // a school is one because it goes one way
    }
    // What pushes through opens a way, and what is far off is not moved.
    {const vector<Body> craft={{{0,0,0},{0,0,0},30}};float least=1e9f;for(int i=0;i<4000;i++){const V p{60*(rnd(i*3)-.5f),60*(rnd(i*3+1)-.5f),60*(rnd(i*3+2)-.5f)};const V q=parted(p,craft);least=min(least,sqrtf(dot(q,q)));}
     assert(least>=29.9f);const V far{170,0,0};const V q=parted(far,craft);assert(fabsf(q.x-170)<.5f);}
    // The jellyfish hold their depth, and none is in a house.
    float least=1e9f,rises=0,apart=1e9f;for(const Drift& d:drifters())for(float t=0;t<=178;t+=2){const Jelly j=drifter(d,t);if(d.mane){const auto big=s.at(shark,0,t);const Body on=length(big.at,big.go);for(int k=0;k<=8;k++){const V off=stings(d,t).off(mix(on.a,on.b,k/8.f));apart=min(apart,sqrtf(dot(off,off)));}}assert(j.at.y+.5f*j.wide<SEA+Dive::CITY.y-4);rises=max(rises,fabsf(drifter(d,t+.1f).at.y-j.at.y)*10);
        for(int k=0;k<40;k++){const float up=1-(2*k+1)/40.f,r=sqrtf(1-up*up),a=k*2.39996f;Hit h;h.t=400;if(city.nearest(j.at,{r*cosf(a),up,r*sinf(a)},h))least=min(least,h.t/d.wide);}}
    printf("%zu jellyfish, no wall nearer than %.1f of their width, up and down at %.2f m/s at the most, the shark %.1f m off\n",drifters().size(),least,rises/10,apart/10);assert(least>.6f&&rises<8&&apart>20);
}
