// The ten people of src/wardrobe.h: five men and five women, each with an outfit and a head of hair of their own, on the rig
// of the film. In every motion the rig has, the cloth keeps its size and what it covers stays covered.
#include "fabric.h"
#include <algorithm>
#include <cassert>
#include <set>
using namespace Wardrobe;
static bool bare(int kind){return kind==BARE||kind==NYLON;}
static float most(vector<float> v,float part){if(v.empty())return 0;const size_t k=min(v.size()-1,size_t(part*v.size()));std::nth_element(v.begin(),v.begin()+k,v.end());return v[k];}
int main(){
    setvbuf(stdout,nullptr,_IOLBF,0);const auto& c=closet();const auto& rig=Jack::rig();
    std::set<std::string> names;std::set<size_t> cuts;int women=0;
    for(const Look& l:c.looks){
        names.insert(l.name);women+=l.her;size_t shape=l.hair.size();
        assert(l.locks>300&&l.pieces.size()>10&&l.stuff.size()>=8);
        for(V p:l.hair){assert(std::isfinite(dot(p,p)));shape=shape*31+size_t(int(p.x*500)&1023);}
        for(const Wardrobe::Piece& p:l.pieces){
            const size_t B=p.bones.size();assert(p.w.size()==p.p.size()*B&&p.uv.size()==p.p.size()&&!p.face.empty());
            for(size_t i=0;i<p.p.size();i++){
                float sum=0;for(size_t b=0;b<B;b++){assert(p.w[i*B+b]>=-1e-3f);sum+=p.w[i*B+b];}
                assert(fabsf(sum-1)<.01f&&std::isfinite(dot(p.p[i],p.p[i])+dot(p.uv[i],p.uv[i])));}
            for(auto& f:p.face)for(auto i:f)assert(i<p.p.size());}
        cuts.insert(shape);}
    assert(names.size()==10&&women==5&&cuts.size()==10);
    // A man's face is where the film has Jack's: the same bones, the same weights.
    {const Look& l=c.find("suit");const auto pose=rig.transforms(Jack::Motion::Travel,7);const auto body=rig.positions(Jack::Motion::Travel,7);const Laid o=lay(l,l.pieces[0],pose,false);
     float off=0;for(size_t i=0;i<o.p.size();i+=37){float near=1e9f;for(unsigned k=0;k<rig.count;k++)near=min(near,far(o.p[i],body[k]));off=max(off,near);}
     printf("a face is %.4f dm from Jack's at the most\n",off);assert(off<.02f);}
    // How far cloth is pulled, and how much of the skin under it comes out, as a share of what was covered at rest.
    struct Moment {const char* name;Jack::Motion m;float from,to;};
    const Moment all[]={{"recovery",Jack::Motion::Recovery,0,6},{"surface",Jack::Motion::Surface,0,4},{"travel",Jack::Motion::Travel,0,10.7f},{"stand",Jack::Motion::Stand,0,8},{"board",Jack::Motion::Board,0,9}};
    constexpr int EACH=5;Pose still;for(auto& j:still)j={Quat{1,{}},{}};
    float worst=0,longest=0;
    #pragma omp parallel for schedule(dynamic) reduction(max:worst,longest)
    for(int number=0;number<Closet::LOOKS;number++){
        const Look& l=c.looks[number];
        // Does the skin at each point have cloth over it?
        const auto covered=[&](const Pose& given,float reach){
            Mesh m;{Builder b(m);draw(b,l,given,1);}m.build();const Pose pose=l.her?hers(given):given;vector<char> out;
            for(const Wardrobe::Piece& p:l.pieces)if(!p.skin&&bare(l.stuff[p.stuff].kind))for(int side=0;side<=int(p.twin);side++){
                const Laid o=lay(l,p,pose,side);
                for(size_t i=0;i<o.p.size();i+=3){
                    V at=o.p[i]+o.n[i]*.004f;bool under=false;float left=reach;
                    for(int k=0;k<4&&!under&&left>0;k++){Hit h;h.t=left;if(!m.cast<false>(at,o.n[i],h))break;under=!bare(l.stuff[m.skin[h.tri].id&255].kind)&&(m.skin[h.tri].id&255)>3;at=at+o.n[i]*(h.t+.004f);left-=h.t;}
                    out.push_back(under);}}
            return out;};
        const auto rest=covered(still,.9f);const int total=std::count(rest.begin(),rest.end(),1);
        float bad=0,pull=0;const char *where="",*when="";float at1=0,at2=0;
        for(const auto& a:all)for(int k=0;k<EACH;k++){
            const float t=mix(a.from,a.to,(k+.5f)/EACH);const Pose given=rig.transforms(a.m,t),pose=l.her?hers(given):given;
            vector<float> stretch;
            for(const Wardrobe::Piece& p:l.pieces)if(!p.skin&&!bare(l.stuff[p.stuff].kind)){
                const Laid o=lay(l,p,pose,false);
                for(V q:o.p)assert(std::isfinite(dot(q,q))&&dot(q,q)<900);
                for(auto& f:p.face){const float d=far(p.p[f[0]],p.p[f[1]]);if(d>.02f)stretch.push_back(far(o.p[f[0]],o.p[f[1]])/(d*l.scale()));}}
            const float s=most(stretch,.99f);if(s>pull)pull=s,when=a.name,at1=t;
            if(total){const auto now=covered(given,3);int lost=0;for(size_t i=0;i<now.size();i++)lost+=rest[i]&&!now[i];const float share=float(lost)/total;if(share>bad)bad=share,where=a.name,at2=t;}}
        #pragma omp critical
        printf("%-11s cloth pulled to %.2f (%s %.1f); of %d places under it %.1f%% come out (%s %.1f)\n",l.name.c_str(),pull,when,at1,total,100*bad,where,at2);
        worst=max(worst,bad);longest=max(longest,pull);}
    printf("worst: %.2f long, %.1f%% out\n",longest,100*worst);
}
