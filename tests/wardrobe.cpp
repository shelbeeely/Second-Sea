// The ten people of src/wardrobe.h: five men and five women, each with an outfit and a head of hair of their own, on the rig
// of the film. In the wildest of its motions the cloth keeps its size, what it covers stays covered, and what is sewn on
// stays on. Their eyes move and their pupils close as those of people do.
#include "cloth.h"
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
    for(int number=0;number<Closet::LOOKS;number++){const Look& l=c.looks[number];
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
    // The splicer's version is of the clothes alone: the same person, standing the same. Each has holes and blood, and none where it would undress them.
    for(int number=0;number<Closet::LOOKS;number++){
        const Look &l=c.looks[number],&s=c.looks[number+Closet::LOOKS];assert(s.spliced&&!l.spliced&&s.name==l.name+"_splicer"&&s.face==l.face&&s.her==l.her);
        assert(s.locks==l.locks&&!memcmp(s.hair.data(),l.hair.data(),l.hair.size()*sizeof(V))&&!memcmp(s.stance,l.stance,sizeof l.stance));
        size_t holes=0,bloody=0;
        for(size_t k=0;k<s.pieces.size();k++){const Wardrobe::Piece& p=s.pieces[k];const int kind=s.stuff[p.stuff].kind;
            if(k<l.pieces.size()){assert(p.p.size()==l.pieces[k].p.size()&&!memcmp(p.p.data(),l.pieces[k].p.data(),p.p.size()*sizeof(V)));if(kind==FACE||kind==HAND||kind==EYE||kind==LASH||kind==SCALP)assert(p.torn.empty());}
            else for(const Torn& t:p.torn)for(auto& f:t.face){const float y=p.p[f[0]].y,x=fabsf(p.p[f[0]].x);assert(kind==BARE&&(x>2.3f||y<-2.2f||(y>1.2f&&(!l.her||x>.9f))));}
            for(const Torn& t:p.torn){holes+=t.edge.size();for(P h:t.harm)bloody+=h.x>.6f;}}
        for(size_t i=0;i<l.stuff.size();i++)assert(!memcmp(&s.stuff[i],&l.stuff[i],sizeof(Material)));
        printf("%s: %zu edges of tears, %zu places with blood\n",s.name.c_str(),holes,bloody);assert(holes>150&&bloody>200);}
    // A man's face is where the film has Jack's: the same bones, the same weights.
    {const Look& l=c.find("suit");const auto pose=rig.transforms(Jack::Motion::Travel,7);const auto body=rig.positions(Jack::Motion::Travel,7);const Laid o=lay(l,l.pieces[0],pose,false);
     float off=0;for(size_t i=0;i<o.p.size();i+=37){float near=1e9f;for(unsigned k=0;k<rig.count;k++)near=min(near,far(o.p[i],body[k]));off=max(off,near);}
     printf("a face is %.4f dm from Jack's at the most\n",off);assert(off<.02f);}
    // Masks, hats and the rest: each on both heads, near them and outside of them, and the skull does not come through a hat.
    {const auto& T=things();std::set<std::string> kinds;Pose still;for(auto& j:still)j={Quat{1,{}},{}};
     for(const Look& t:T.looks){
        const Thing& g=*t.thing;kinds.insert(g.name);for(const Material& m:t.stuff)assert(m.kind>=0&&m.kind<KINDS&&m.scale>0);
        for(const auto& c:g.parts[0])for(size_t i=0;i<c.p.size();i++)assert(std::isfinite(dot(c.p[i],c.p[i])+dot(c.uv[i],c.uv[i]))&&fabsf(dot(c.n[i],c.n[i])-1)<1e-3f);
        if(g.worn!=1)continue;
        Mesh m;Builder b(m);wear(b,t,still,1);m.build();const float s=t.scale(),low=t.her?NECK:0;const V mid=V{0,7.5f-low,-.46f};
        int near=0;for(const auto& c:g.parts[0])for(size_t i=0;i<c.p.size();i+=11)near+=far(c.p[i],{0,7.5f,-.46f})<3.6f;assert(near>12);
        if(g.name=="cap"||g.name=="fedora"||g.name=="trilby"||g.name=="sack"||g.name=="fish"){                // from within, over the top of the head
            const Wardrobe::Piece& head=c.looks[t.her?5:0].pieces[0];int open=0,all=0;
            for(V p:head.p){if(p.y<8.35f-low)continue;const V d=norm(p-mid);Hit h;h.t=1.5f;all++;open+=!m.cast<true>((p+d*.005f)*s,d,h);}
            if(open)printf("%s: %d of %d places of the head come through\n",t.name.c_str(),open,all);
            assert(all>50&&open==0);}}
     assert(kinds.size()==35);
     // The belt finds the outermost cloth on everybody.
     for(int i=0;i<Closet::LOOKS;i++){const Look& l=c.looks[i];const Look& t=*T.find("dynamite",l.her);const auto& u=t.thing->units[l.her];vector<V> from,out;for(const auto& k:u){from.push_back(k.at);out.push_back(k.out);}
        const auto d=over(l,own(l,still),{},from,out);const float top=*std::max_element(d.begin(),d.end());printf("%s: the belt stands %.2f dm off at the most\n",l.name.c_str(),top);assert(u.size()>60&&top<1.05f);
        for(size_t k=0;k<from.size();k++)from[k]+=out[k]*d[k];
        for(float left:over(l,own(l,still),{},from,out))assert(left<.02f);}}
    // Scans: threads are lighter and darker about one, whatever the distance.
    for(int i=0;i<Scan::COUNT;i++){const auto& t=Scan::tile(i);for(float px:{.002f,.05f,1.f}){float sum=0;for(int k=0;k<400;k++)sum+=t({k*.371f,k*.217f},px).light/400;assert(fabsf(sum-1)<.12f);}}
    // Pupils: 7 mm in the dark, 2 in the sun; they close in well under a second and take seconds to open.
    assert(fabsf(Pupil::rest(.001f)*200-7.5f)<.5f&&fabsf(Pupil::rest(5000)*200-2.2f)<.3f);
    {Pupil p;p.to(1,0);const float wide=p.half,small=Pupil::rest(300);const auto way=[&](float from,float to){return (p.half-from)/(to-from);};
     p.to(300,1/24.f);assert(way(wide,small)<.1f&&p.half<=wide);
     for(int i=0;i<16;i++)p.to(300,1/24.f);
     assert(way(wide,small)>.75f&&p.glare>.1f);
     for(int i=0;i<480;i++)p.to(300,1/24.f);
     assert(way(wide,small)>.99f&&p.glare<.02f);const float shut=p.half;
     for(int i=0;i<16;i++)p.to(1,1/24.f);
     assert(way(shut,wide)<.6f);}
    // They blink, a few times in half a minute, and look at whoever they look at in between.
    for(int l=0;l<Closet::LOOKS;l++){int blinks=0;bool was=false;P mean;for(int i=1;i<=720;i++){const Glance g=glance(l,i/24.f,{.02f,0});assert(fabsf(g.look.x)<=.058f&&g.shut>=-.2f&&g.shut<=1);mean=mean+g.look*(1/720.f);const bool shut=g.shut>.7f;blinks+=shut&&!was;was=shut;}
        assert(blinks>=6&&blinks<=12&&len(mean-P{.02f,0})<.006f);}
    // How far cloth is pulled, and how much of the skin under it comes out, as a share of what was covered at rest.
    struct Moment {const char* name;Jack::Motion m;float from;int frames;};
    const Moment all[]={{"a kick",Jack::Motion::Travel,6.6f,20},{"a stride",Jack::Motion::Travel,9,18},{"up a step",Jack::Motion::Board,2.4f,18}};
    Pose still;for(auto& j:still)j={Quat{1,{}},{}};
    const auto pose_at=[&](const Moment& a,int k){Pose p=rig.transforms(a.m,a.from+k/24.f);const V away=p[0].t;for(auto& j:p)j.t=j.t-away;return p;};
    {const Look& l=c.find("bobbysoxer");vector<V> end[2];                // the same beginning gives the same folds
     for(auto& e:end){Cloth cloth(l,pose_at(all[0],0));for(int k=1;k<6;k++)cloth.to(pose_at(all[0],k));for(size_t k=0;k<l.pieces.size();k++){const auto d=cloth.shift(int(k),0);e.insert(e.end(),d.begin(),d.end());}}
     assert(end[0].size()>10000&&end[0].size()==end[1].size());for(size_t i=0;i<end[0].size();i++)assert(end[0][i].x==end[1][i].x&&end[0][i].y==end[1][i].y&&end[0][i].z==end[1][i].z);}
    // A coat lies on the trousers, on both legs: one of them is cut as a mirror image, and once let the coat through.
    for(const char* name:{"suit","dinner"}){
        const Look& l=c.find(name);Pose own;for(int j=0;j<Closet::JOINTS;j++)own[j]={l.stance[0][j].q,l.stance[0][j].t};Cloth cloth(l,own);cloth.floor=-9.33f;vector<V> legs,ways,coat;
        for(size_t k=0;k<l.pieces.size();k++){const Wardrobe::Piece& p=l.pieces[k];if(p.layer!=1&&p.layer!=3)continue;
            for(int side=0;side<=int(p.twin);side++){const auto d=cloth.shift(int(k),side);const Laid o=lay(l,p,own,side,&d);if(p.layer==3){for(V q:o.p)if(q.y<1)coat.push_back(q);}else{legs.insert(legs.end(),o.p.begin(),o.p.end());ways.insert(ways.end(),o.n.begin(),o.n.end());}}}
        int in=0,all_=0;for(size_t i=0;i<coat.size();i+=7){float best=.09f;int at=-1;for(size_t j=0;j<legs.size();j++){const float d=dot(coat[i]-legs[j],coat[i]-legs[j]);if(d<best)best=d,at=int(j);}if(at>=0)all_++,in+=dot(coat[i]-legs[at],ways[at])<-.01f;}
        printf("%s: %d of %d places of the coat are inside the trousers\n",name,in,all_);assert(all_>200&&in*100<all_*3);}
    float worst=0,longest=0,loose=0;
    #pragma omp parallel for schedule(dynamic) reduction(max:worst,longest,loose)
    for(int number=0;number<Closet::LOOKS;number++){
        const Look& l=c.looks[number];
        // Does the skin at each point have cloth over it?
        const auto covered=[&](const Pose& given,float reach,const Moved& moved){
            Mesh m;{Builder b(m);draw(b,l,given,1,moved);}m.build();const Pose pose=own(l,given);vector<char> out;
            for(const Wardrobe::Piece& p:l.pieces)if(!p.skin&&bare(l.stuff[p.stuff].kind))for(int side=0;side<=int(p.twin);side++){
                const Laid o=lay(l,p,pose,side);
                for(size_t i=0;i<o.p.size();i+=3){
                    V at=o.p[i]+o.n[i]*.004f;bool under=false;float left=reach;
                    for(int k=0;k<4&&!under&&left>0;k++){Hit h;h.t=left;if(!m.cast<false>(at,o.n[i],h))break;under=!bare(l.stuff[m.skin[h.tri].id&255].kind)&&(m.skin[h.tri].id&255)>4;at=at+o.n[i]*(h.t+.004f);left-=h.t;}
                    out.push_back(under);}}
            return out;};
        const auto rest=covered(still,.9f,{});const int total=std::count(rest.begin(),rest.end(),1);
        float bad=0,pull=0,off=0;const char *where="",*when="";
        for(const auto& a:all){
            Cloth cloth(l,pose_at(a,0));const Moved moved=[&](int k,int side){return cloth.shift(k,side);};
            for(int half=1;half<3;half++){
                for(int k=(half-1)*a.frames/2+1;k<=half*a.frames/2;k++)cloth.to(pose_at(a,k));
                const Pose given=pose_at(a,half*a.frames/2),pose=own(l,given);vector<float> stretch;
                for(size_t k=0;k<l.pieces.size();k++){const Wardrobe::Piece& p=l.pieces[k];if(p.skin||bare(l.stuff[p.stuff].kind))continue;
                    for(int side=0;side<=int(p.twin);side++){
                        const auto shift=cloth.shift(int(k),side);const Laid o=lay(l,p,pose,side,&shift);
                        for(V q:o.p)assert(std::isfinite(dot(q,q))&&dot(q,q)<900);
                        if(p.layer&&p.layer<8)for(auto& f:p.face){const float d=far(p.p[f[0]],p.p[f[1]]);if(d>.02f)stretch.push_back(far(o.p[f[0]],o.p[f[1]])/(d*l.scale()));}
                        if(p.parent>=0&&!shift.empty()){                // from what is sewn on to its cloth, now and as it was cut
                            const Wardrobe::Piece& on=l.pieces[p.parent];const int own=on.twin?side^int(p.crossed):0;const auto d=cloth.shift(p.parent,own);const Laid w=lay(l,on,pose,own,&d);
                            for(size_t i=0;i<o.p.size();i+=23){float now=1e9f,was=1e9f;V q=p.p[i];if(side!=own)q.x=-q.x;for(size_t j=0;j<w.p.size();j+=3){now=min(now,far(o.p[i],w.p[j]));was=min(was,far(q,on.p[j])*l.scale());}off=max(off,now-was);}}}}
                const float s=most(stretch,.99f);if(s>pull)pull=s,when=a.name;
                if(total){const auto now=covered(given,3,moved);int lost=0;for(size_t i=0;i<now.size();i++)lost+=rest[i]&&!now[i];const float share=float(lost)/total;if(share>bad)bad=share,where=a.name;}}}
        #pragma omp critical
        printf("%-11s cloth pulled to %.2f (%s); of %d places under it %.1f%% come out (%s); what is sewn on is %.2f dm off\n",l.name.c_str(),pull,when,total,100*bad,where,off);
        worst=max(worst,bad);longest=max(longest,pull);loose=max(loose,off);}
    printf("worst: %.2f long, %.1f%% out, %.2f dm off\n",longest,100*worst,loose);
    // Measured on 2026-12-30: 2.41, 16.8 % (a narrow skirt rides up over her calves in a stride) and .10. Bones alone pull the same cloth to 5.4.
    assert(longest<2.7f&&worst<.20f&&loose<.13f);
}
