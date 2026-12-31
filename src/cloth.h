#pragma once
#include "wardrobe.h"
// The clothes of wardrobe.h as cloth. Each garment is a net of threads with weight. The threads do not stretch, they give a
// little on the slant and resist a fold; the net hangs where it is sewn on, falls, swings and lies on the body, which moves
// under it, and on what is worn under it. Small steps, one round each (Macklin et al. 2019), in one fixed order: the same
// beginning gives the same folds, whoever looks and however many threads of the machine there are.
namespace Wardrobe {
struct Air {V weight{0,-98.1f,0},wind;float drag=.9f,rub=1,reach=1;};   // dm/s2, dm/s, how much of the air a cloth takes with it, how much of its rub it has, and how far a wide skirt may go from the legs. Water: a tenth of the weight, forty times the drag.
struct Hang {float slant,fold,drag,rub;};                               // how a cloth is: 1 gives nothing in one small step
inline Hang hang(int kind){
    switch(kind){
    case LEATHER:return {.55f,.30f,.3f,.35f};
    case FELT:return {.30f,.16f,.8f,.5f};
    case WOOL:case TWEED:case CORD:return {.30f,.10f,.6f,.45f};
    case DENIM:return {.40f,.14f,.5f,.45f};
    case SATIN:return {.12f,.012f,1.1f,.15f};
    case KNIT:return {.10f,.020f,.7f,.5f};
    case LACE:return {.25f,.12f,1.6f,.3f};
    default:return {.20f,.035f,1.f,.35f};
    }
}
class Cloth {
    struct Net {                                                        // one garment on one side: every few threads of its sheet
        int piece=0,side=0,n=0,m=0,layer=0;bool closed=false;float out=1;Hang how{};               // `out`: which way round it was cut
        vector<int> vertex; // imported triangle corners -> welded particles
        vector<std::array<int,3>> triangles;
        vector<int> row,column;vector<V> x,was,v,now,next,normal,seen;  // `seen`: as it is drawn. `now` and `next`: where the skin alone would have it, at both ends of a picture
        vector<float> loose;vector<float> gap[2];                       // how far it may go from there; how near it lay to the body, and to the cloth under it
        float keep=0;                                                   // how much of its cut a tailor has built into it, in one step
        struct Tie {int a,b;float rest,firm;};vector<Tie> ties;size_t threads=0;                 // from `threads` on: those that do not give
        struct Near {int at=-1;};vector<Near> near[2];
    };
    // What cloth cannot go into: points with the way out of them, in cells.
    struct Wall {
        vector<V> p,n,p0,p1,n0,n1;std::unordered_map<uint64_t,vector<int>> cell;static constexpr float SIZE=.45f;
        static uint64_t key(int x,int y,int z){return (uint64_t(uint32_t(x)&0x1fffff)<<42)|(uint64_t(uint32_t(y)&0x1fffff)<<21)|(uint32_t(z)&0x1fffff);}
        static int in(float x){return int(floorf(x/SIZE));}
        void sort(){cell.clear();for(size_t i=0;i<p.size();i++)cell[key(in(p[i].x),in(p[i].y),in(p[i].z))].push_back(int(i));}
        int nearest(V q)const{
            float best=SIZE*SIZE;int at=-1;const int x=in(q.x),y=in(q.y),z=in(q.z);
            for(int a=-1;a<2;a++)for(int b=-1;b<2;b++)for(int c=-1;c<2;c++){const auto it=cell.find(key(x+a,y+b,z+c));if(it==cell.end())continue;
                for(int i:it->second){const float d=dot(p[i]-q,p[i]-q);if(d<best||(d==best&&i<at)){best=d;at=i;}}}
            return at;}
    };
    float taken=1;const Piece* fitted;
    const Look& l;Air air;vector<Net> nets;Wall walls[2],under;vector<std::pair<int,int>> from;   // whose point each one of `under` is
    struct Follow {float out=1;vector<std::array<int,3>> at;vector<std::array<float,3>> w;bool stiff=false;};
    Pose posed;std::map<std::pair<int,int>,Follow> follow;struct Hard {int piece,side;bool inner;};vector<Hard> hard;   // walls: her body in her shoes, and in her shirt and belt, for a jacket
    static constexpr int STEPS=20,LOOK=4,ROUNDS=4;                       // steps in a picture, how often the nearest place is looked for, and how often the threads are pulled straight in one
    static float smooth(float p,float a,float b,float q,float t){return a+.5f*t*(b-p+t*(2*p-5*a+4*b-q+t*(3*(a-b)+q-p)));}
    static vector<V> skinned(const Look& l,const Piece& c,const Pose& pose,bool side){Laid o=lay(l,c,pose,side,nullptr,false);for(V& p:o.p)p=p/l.scale();return o.p;}
    static void normals(Net& g){
        if(!g.vertex.empty()){
            std::fill(g.normal.begin(),g.normal.end(),V{});
            for(auto [a,b,c]:g.triangles){
                V n=cross(g.x[b]-g.x[a],g.x[c]-g.x[a]);
                g.normal[a]+=n;g.normal[b]+=n;g.normal[c]+=n;
            }
            for(V& n:g.normal)n=dot(n,n)>1e-14f?norm(n):V{0,1,0};
            return;
        }
        const auto at=[&](int i,int j){return g.x[size_t(i)*g.m+j];};const float s=g.out;
        for(int i=0;i<g.n;i++)for(int j=0;j<g.m;j++){
            const int i0=max(i-1,0),i1=min(i+1,g.n-1),j0=g.closed?(j+g.m-1)%g.m:max(j-1,0),j1=g.closed?(j+1)%g.m:min(j+1,g.m-1);
            const V n=cross(at(i,j1)-at(i,j0),at(i1,j)-at(i0,j))*s;g.normal[size_t(i)*g.m+j]=dot(n,n)>1e-14f?norm(n):V{0,1,0};}
    }
    // Whether the rows and columns of a sheet turn so that the face is where cross(along, up) points, or the other way. Some are cut as mirror images.
    static float outward(const Look& l,int piece,bool side){
        const Piece& c=l.pieces[piece];Pose still;for(auto& j:still)j={Quat{1,{}},{}};const Laid o=lay(l,c,still,side);const int wide=c.across,tall=int(o.p.size())/wide;float sum=0;
        for(int i=0;i+1<tall;i+=2)for(int j=0;j+1<wide;j+=2){const size_t a=size_t(i)*wide+j;const V n=cross(o.p[a+1]-o.p[a],o.p[a+wide]-o.p[a]);sum+=dot(n,o.n[a]);}
        return sum<0?-1.f:1.f;}
    vector<V> coarse(const Net& g,const vector<V>& fine)const{const int wide=l.pieces[g.piece].across;vector<V> o(size_t(g.n)*g.m);for(int i=0;i<g.n;i++)for(int j=0;j<g.m;j++)o[size_t(i)*g.m+j]=fine[size_t(g.row[i])*wide+g.column[j]];return o;}
    void pose_to(const Pose& given){
        const Pose p=own(l,given);posed=p;
        #pragma omp parallel for schedule(dynamic)
        for(size_t k=0;k<nets.size();k++){Net& g=nets[k];g.now=g.next;if(!fitted)g.next=coarse(g,skinned(l,l.pieces[g.piece],p,g.side));
            else{
                auto target=skinned(l,*fitted,p,false);
                for(size_t i=0;i<target.size();i++)g.next[g.vertex[i]]=target[i];
            }}
        for(Wall& w:walls){w.p0=w.p1;w.n0=w.n1;solid(p,&w!=walls,w.p1,w.n1);}
    }
    const Wall& wall(const Net& g)const{return walls[g.layer==3];}
    void solid(const Pose& p,bool inner,vector<V>& at,vector<V>& n)const{
        at.clear();n.clear();const auto add=[&](const Piece& c,bool side,int every){const Laid o=lay(l,c,p,side);for(size_t i=0;i<o.p.size();i+=every){at.push_back(o.p[i]/l.scale());n.push_back(o.n[i]);}};
        add(closet().body[l.her],false,1);for(const Hard& h:hard)if(h.inner==inner)add(l.pieces[h.piece],h.side,2);
    }
    // The nearest place of the body and of the cloth worn under this one.
    void look(){
        for(Wall& w:walls)w.sort();
        for(size_t k=0;k<nets.size();k++){
            Net& g=nets[k];
            if(k==0||nets[k-1].layer!=g.layer){                         // the layers go from within outwards
                under.p.clear();under.n.clear();from.clear();
                for(size_t j=0;j<k;j++)if(nets[j].layer<g.layer)for(size_t i=0;i<nets[j].x.size();i++){under.p.push_back(nets[j].x[i]);under.n.push_back(nets[j].normal[i]);from.push_back({int(j),int(i)});}
                under.sort();}
            #pragma omp parallel for schedule(static)
            for(size_t i=0;i<g.x.size();i++){g.near[0][i].at=g.loose[i]>0?wall(g).nearest(g.x[i]):-1;const int u=g.loose[i]>0&&!under.p.empty()?under.nearest(g.x[i]):-1;g.near[1][i].at=u<0?-1:from[u].first<<24|from[u].second;}
        }
    }
    void step(float f,float dt){
        for(Wall& w:walls)for(size_t i=0;i<w.p.size();i++){w.p[i]=mix(w.p0[i],w.p1[i],f);w.n[i]=norm(mix(w.n0[i],w.n1[i],f));}
        for(size_t a=0;a<nets.size();){                                 // garments of one layer do not touch, and go side by side
            size_t b=a;while(b<nets.size()&&nets[b].layer==nets[a].layer)b++;
            #pragma omp parallel for schedule(dynamic)
            for(size_t k=a;k<b;k++)step(nets[k],f,dt);
            a=b;}
    }
    void step(Net& g,float f,float dt){
        const size_t N=g.x.size();const Wall& body=wall(g);const float slow=expf(-.6f*dt);
        for(size_t i=0;i<N;i++){
            g.was[i]=g.x[i];if(g.loose[i]<=0){g.x[i]=mix(g.now[i],g.next[i],f);continue;}
            V v=(g.v[i]+air.weight*dt)*slow;const V through=air.wind-v;const float into=dot(through,g.normal[i]);
            v+=g.normal[i]*(into*min(1.f,air.drag*g.how.drag*(1+.05f*fabsf(into))*dt))+through*min(1.f,.12f*air.drag*g.how.drag*dt);
            g.v[i]=v;g.x[i]+=v*dt;}
        for(int round=0;round<ROUNDS;round++)for(size_t k=round?g.threads:0;k<g.ties.size();k++){
            const auto& t=g.ties[k];const float wa=g.loose[t.a]>0,wb=g.loose[t.b]>0;if(wa+wb<=0)continue;
            const V d=g.x[t.b]-g.x[t.a];const float now=sqrtf(dot(d,d));if(now<1e-6f)continue;
            const V push=d*(t.firm*(now-t.rest)/(now*(wa+wb)));g.x[t.a]+=push*wa;g.x[t.b]+=push*(-wb);}
        for(size_t i=0;i<N;i++)if(g.loose[i]>0){
            V& x=g.x[i];
            if(g.loose[i]<50){const V home=mix(g.now[i],g.next[i],f),off=(x-home)*(1-g.keep);const float d=sqrtf(dot(off,off)),most=g.loose[i]*(g.keep>0?1:air.reach);x=home+off*(d>most?most/d:1.f);}
            for(int k=1;k>=0;k--){                                      // the cloth under it first, the body last: that one gives nothing
                const int at=g.near[k][i].at;if(at<0)continue;V p,n,moved;
                if(k){const Net& u=nets[at>>24];p=u.x[at&0xffffff];n=u.normal[at&0xffffff];moved=p-u.was[at&0xffffff];}
                else{p=body.p[at];n=body.n[at];moved=(body.p1[at]-body.p0[at])*(1.f/STEPS);}
                const V away=x-p;if(dot(away,away)>Wall::SIZE*Wall::SIZE*2)continue;
                const float deep=g.gap[k][i]-dot(away,n);if(deep<=0)continue;
                x+=n*deep;V slip=(x-g.was[i])-moved;slip=slip-n*dot(slip,n);const float s=sqrtf(dot(slip,slip));
                if(s>1e-7f)x=x-slip*min(1.f,air.rub*(g.how.rub*(k?.2f:1.f)*deep/s+(k?0:.02f)));}
            if(bound)bound(x,g.layer,taken);
            if(x.y<floor){x.y=floor;const V slip=x-g.was[i];x=x-V{slip.x,0,slip.z}*.5f;}
            V v=(x-g.was[i])/dt;const float fast=sqrtf(dot(v,v));if(fast>250)v=v*(250/fast);g.v[i]=v;}
        normals(g);
    }
    static vector<int> pick(int n,int step,bool closed){                // which threads: all of a small sheet's, or every `step`-th
        const int c=closed?max(8,(n+step/2)/step):max(4,(n-1+step/2)/step+1);vector<int> o(c);for(int i=0;i<c;i++)o[i]=int(int64_t(i)*(closed?n:n-1)/(closed?c:c-1));return o;}
    // Keep UV seams closed. Structural ties span each edge, bend ties
    // join the opposite corners of adjacent triangles, as in a folded sheet.
    void triangulate(const Piece& c,int kind,bool skirt){
        Net g;g.layer=1;g.how=hang(kind);g.keep=skirt?.0015f:.006f;
        std::map<std::array<int,3>,int> weld;
        for(V p:c.p){
            auto key=[](float x){return int(roundf(x*10000));};
            auto [it,added]=weld.emplace(std::array<int,3>{key(p.x),key(p.y),key(p.z)},int(g.x.size()));
            g.vertex.push_back(it->second);
            if(!added)continue;
            g.x.push_back(p);
            // Distances in dm. Pin neckline, shoulder seams, waistband and shoes.
            const float x=fabsf(p.x),y=p.y;
            float room=0;
            if(y> -7.45f&&y<4.65f){
                if(y<-.35f)room=skirt?min(1.15f,(-y-.35f)*.25f):.09f*clamp((y+7.45f)*2);
                else if(y>.4f)room=.11f*clamp((4.65f-y)*2)*clamp((y-.4f)*2);
                if(x>2.35f&&y> -1.6f)room=.075f*clamp(4.65f-y);
            }
            g.loose.push_back(room);
        }
        std::map<std::pair<int,int>,int> edge;
        auto tie=[&](int a,int b,float firm){
            if(a!=b)g.ties.push_back({a,b,far(g.x[a],g.x[b]),firm});
        };
        for(auto f:c.face){
            std::array<int,3> t={g.vertex[f[0]],g.vertex[f[1]],g.vertex[f[2]]};
            if(t[0]==t[1]||t[1]==t[2]||t[0]==t[2])continue;
            g.triangles.push_back(t);
            for(int i=0;i<3;i++){
                auto [it,added]=edge.emplace(std::minmax(t[i],t[(i+1)%3]),t[(i+2)%3]);
                if(!added)tie(it->second,t[(i+2)%3],g.how.fold);
            }
        }
        g.threads=g.ties.size();
        for(const auto& e:edge)tie(e.first.first,e.first.second,1);
        g.was=g.now=g.next=g.x;g.v.resize(g.x.size());g.normal=g.v;
        for(auto& q:g.near)q.resize(g.x.size());
        normals(g);nets.push_back(std::move(g));
    }
public:
    vector<V> fittedShift()const{
        if(!fitted)return {};
        const Net& g=nets.front();vector<V> result;result.reserve(g.vertex.size());
        for(int i:g.vertex)result.push_back(g.seen[i]-g.next[i]);
        return result;
    }
    using Bound=std::function<void(V&,int layer,float taken)>;Bound bound;   // what else there is that it lies on: puts a point of it where it can be. `taken`: how far they have taken up their first pose
    void into(Air a){air=a;}                                            // from the air into the water
    float floor=-1e9f;                                                  // where the ground is under her pelvis, if there is one to lie on
    Cloth(const Look& look_,const Pose& first,Air a={},const Piece* garment=nullptr,int kind=COTTON,bool skirt=false,Bound on={}):fitted(garment),l(look_),air(a),bound(std::move(on)){
        Pose still;for(auto& j:still)j={Quat{1,{}},{}};
        if(fitted)triangulate(*fitted,kind,skirt);
        else for(size_t k=0;k<l.pieces.size();k++){
            const Piece& c=l.pieces[k];if(!c.layer)continue;
            if(c.layer>=8){for(int side=0;side<=int(c.twin);side++)hard.push_back({int(k),side,c.layer==8});continue;}
            for(int side=0;side<=int(c.twin);side++){
                Net g;g.piece=int(k);g.side=side;g.layer=c.layer;g.closed=c.round;g.how=hang(l.stuff[c.stuff].kind);if(c.layer==3)g.how.fold=max(g.how.fold,.45f),g.how.slant=max(g.how.slant,.45f);   // a coat has canvas and a lining in it
                const bool swings=*std::max_element(c.loose.begin(),c.loose.end())>4;g.keep=swings?0:c.layer==1?(l.stuff[c.stuff].kind==LACE?.0035f:.004f):c.layer==2?.004f:c.layer==3?.03f:.008f;
                const int wide=c.across,tall=int(c.p.size())/wide,m=g.closed?wide-1:wide;
                g.row=pick(tall,2,false);g.column=pick(m,m>300?3:2,g.closed);g.n=int(g.row.size());g.m=int(g.column.size());
                vector<V> flat=c.p;if(side)for(V& p:flat)p.x=-p.x;
                g.x=coarse(g,flat);g.was=g.now=g.next=g.x;g.v.assign(g.x.size(),{});g.normal=g.v;g.loose.resize(g.x.size());
                for(int i=0;i<g.n;i++)for(int j=0;j<g.m;j++)g.loose[size_t(i)*g.m+j]=c.loose[size_t(g.row[i])*wide+g.column[j]];
                for(auto& q:g.near)q.assign(g.x.size(),{});
                const auto id=[&](int i,int j){return i*g.m+(g.closed?(j+g.m)%g.m:j);};
                const auto tie=[&](int a,int b,float firm){g.ties.push_back({a,b,far(g.x[a],g.x[b]),firm});};
                // First what folds, then the slant, then the threads themselves: those have the last word.
                for(int i=0;i<g.n;i++)for(int j=0;j<g.m;j++){if(i+2<g.n)tie(id(i,j),id(i+2,j),g.how.fold);if(j+2<g.m||g.closed)tie(id(i,j),id(i,j+2),g.how.fold);}
                for(int i=0;i+1<g.n;i++)for(int j=0;j<g.m;j++)if(j+1<g.m||g.closed){tie(id(i,j),id(i+1,j+1),g.how.slant);tie(id(i,j+1),id(i+1,j),g.how.slant);}
                g.threads=g.ties.size();
                for(int odd=0;odd<2;odd++){for(int i=0;i<g.n;i++)for(int j=odd;j<g.m;j+=2)if(j+1<g.m||g.closed)tie(id(i,j),id(i,j+1),1);for(int i=odd;i+1<g.n;i+=2)for(int j=0;j<g.m;j++)tie(id(i,j),id(i+1,j),1);}
                g.out=outward(l,int(k),side);normals(g);nets.push_back(std::move(g));}}
        std::stable_sort(nets.begin(),nets.end(),[](const Net& a,const Net& b){return a.layer<b.layer;});
        // How it lay when it was cut is how near it may come.
        for(Wall& w:walls){solid(still,&w!=walls,w.p,w.n);w.p0=w.p1=w.p;w.n0=w.n1=w.n;}
        look();
        for(Net& g:nets)for(int k=0;k<2;k++){g.gap[k].assign(g.x.size(),-1e3f);
            for(size_t i=0;i<g.x.size();i++){const int at=g.near[k][i].at;const float most=k?(g.layer==3?.12f:g.layer==2?.09f:.05f):g.layer>2?.13f:.05f,least=k?(g.layer==3?.04f:g.layer==2?.07f:.02f):-1e3f;   // off the creases of what is under it
                if(at<0){g.gap[k][i]=k?least:most*.7f;continue;}
                const V p=k?nets[at>>24].x[at&0xffffff]:wall(g).p[at],n=k?nets[at>>24].normal[at&0xffffff]:wall(g).n[at];const float d=dot(g.x[i]-p,n);
                g.gap[k][i]=k&&d<0&&g.layer>3?-1e3f:min(max(d*.9f,least),most);}}       // a sleeve begins inside the armhole, and stays there
        // Everybody begins as they were cut, and takes up the first pose in three quarters of a second.
        // Where he is and which way he lies is so from the start; only his limbs come to it.
        const auto& root=first[0];const auto put=[&](V& p){p=root.q.rotate(p)+root.t;};
        for(Net& g:nets){for(auto* v:{&g.x,&g.was,&g.now,&g.next})for(V& p:*v)put(p);for(V& n:g.normal)n=root.q.rotate(n);}
        for(Wall& w:walls){for(auto* v:{&w.p,&w.p0,&w.p1})for(V& p:*v)put(p);for(auto* v:{&w.n,&w.n0,&w.n1})for(V& n:*v)n=root.q.rotate(n);}
        for(int f=1;f<=30;f++){
            const float t=min(1.f,f/18.f),s=t*t*(3-2*t);Pose p;taken=s;
            for(int j=0;j<Closet::JOINTS;j++){Quat q=root.q.conj()*first[j].q;if(q.w<0)q=q*-1.f;const V at=root.q.conj().rotate(first[j].t-root.t);
                q=(Quat{1,{}}*(1-s)+q*s).unit();p[j]={(root.q*q).unit(),root.q.rotate(at*s)+root.t};}
            to(f==30?first:p,1/24.f);}
    }
    // One picture on: they stand so now, `seconds` after the last.
    void to(const Pose& pose,float seconds=1/24.f){
        pose_to(pose);
        for(int k=0;k<STEPS;k++){if(k%LOOK==0)look();step(float(k+1)/STEPS,seconds/STEPS);}
        // In a wild kick a petticoat can get through the skirt between two steps. It is drawn under it all the same, as far as the skirt goes.
        Wall over;vector<char> rim;
        for(const Net& g:nets)if(g.layer==2)for(size_t i=0;i<g.x.size();i++){over.p.push_back(g.x[i]);over.n.push_back(g.normal[i]);rim.push_back(int(i)/g.m==0||int(i)/g.m==g.n-1);}
        over.sort();
        #pragma omp parallel for schedule(dynamic)
        for(size_t k=0;k<nets.size();k++){
            Net& g=nets[k];g.seen=g.x;if(fitted||l.stuff[l.pieces[g.piece].stuff].kind!=LACE)continue;
            for(size_t i=0;i<g.x.size();i++)for(int round=0;round<3&&g.loose[i]>0;round++){
                const int at=over.nearest(g.seen[i]);if(at<0||rim[at])break;
                const float out=dot(g.seen[i]-over.p[at],over.n[at])+.09f;if(out<=0)break;g.seen[i]=g.seen[i]-over.n[at]*out;}}
    }
    // How far each point of a piece is from where its bones alone would have it, in the room of that pose. Empty for what is no cloth.
    vector<V> shift(int number,int side){
        const Piece& c=l.pieces[number];
        for(const Net& g:nets)if(g.piece==number&&g.side==side)return spread(g);
        if(c.parent<0)return {};
        const int pside=side^int(c.crossed);const Piece& p=l.pieces[c.parent];const int own=p.twin?pside:0;
        const auto it=follow.find({number,side});const Follow* f=it==follow.end()?nullptr:&it->second;
        if(!f){                                                         // what is sewn on goes with the nearest threads
            Follow o;o.out=outward(l,c.parent,own);const float turn=(side?-1.f:1.f)*(own?-1.f:1.f);
            Wall w;w.p=p.p;w.sort();
            V mid,lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};for(V q:c.p){mid+=q;lo={min(lo.x,q.x),min(lo.y,q.y),min(lo.z,q.z)};hi={max(hi.x,q.x),max(hi.y,q.y),max(hi.z,q.z)};}
            mid=mid/float(c.p.size());o.stiff=max({hi.x-lo.x,hi.y-lo.y,hi.z-lo.z})<.42f;
            for(V q:o.stiff?vector<V>{mid}:c.p){
                q.x*=turn;int at=w.nearest(q);if(at<0){float best=1e30f;for(size_t i=0;i<p.p.size();i++){const float d=dot(p.p[i]-q,p.p[i]-q);if(d<best){best=d;at=int(i);}}}
                const int row=at/p.across,col=at%p.across,r2=row+1<int(p.p.size())/p.across?at+p.across:at-p.across,c2=col+1<p.across?at+1:at-1;
                const auto near=[&](int i){return 1/(dot(p.p[i]-q,p.p[i]-q)+1e-4f);};const float a=near(at),b=near(r2),d=near(c2),s=a+b+d;o.at.push_back({at,r2,c2});o.w.push_back({a/s,b/s,d/s});}
            f=&(follow[{number,side}]=std::move(o));}
        // Each point keeps its place over the cloth, in the frame that the threads make there: a pocket turns with its coat, and nothing comes through.
        const vector<V> d=shift(c.parent,own);if(d.empty())return {};
        vector<V> was=p.p,is=skinned(l,p,posed,own),mine=c.p,skin=skinned(l,c,posed,side),o(c.p.size());
        for(size_t i=0;i<is.size();i++)is[i]+=d[i];
        if(own)for(V& q:was)q.x=-q.x;
        if(side)for(V& q:mine)q.x=-q.x;
        const int wide=p.across,tall=int(was.size())/wide;
        const auto frame=[&](const vector<V>& x,int at,V& a,V& b,V& n){
            const int i=at/wide,j=at%wide,i0=max(i-1,0)*wide+j,i1=min(i+1,tall-1)*wide+j,last=wide-1,j0=j?at-1:p.round?at+last-1:at,j1=j<last?at+1:p.round?at-last+1:at;
            a=norm(x[j1]-x[j0]);n=cross(a,x[i1]-x[i0]);n=dot(n,n)>1e-14f?norm(n):V{0,1,0};b=cross(n,a);};
        for(size_t i=0;i<o.size();i++){
            const size_t k=f->stiff?0:i;V to;
            for(int q=0;q<3;q++){const int at=f->at[k][q];V a0,b0,n0,a1,b1,n1;frame(was,at,a0,b0,n0);frame(is,at,a1,b1,n1);const V r=mine[i]-was[at];const float up=dot(r,n0);const float lift=f->stiff?0:up*f->out<0?-.03f:.012f;to+=(is[at]+a1*dot(r,a0)+b1*dot(r,b0)+n1*(up+lift*f->out))*f->w[k][q];}
            o[i]=to-skin[i];}
        return o;
    }
private:
    // From every few threads to all of them, by a curve through its own points.
    vector<V> spread(const Net& g)const{
        const Piece& c=l.pieces[g.piece];const int wide=c.across,tall=int(c.p.size())/wide,m=g.closed?wide-1:wide;
        vector<V> d(g.x.size()),half(size_t(tall)*g.m),o(c.p.size());for(size_t i=0;i<d.size();i++)d[i]=g.seen[i]-g.next[i];
        const auto curve=[&](V a,V b,V c,V e,float t){return V{smooth(a.x,b.x,c.x,e.x,t),smooth(a.y,b.y,c.y,e.y,t),smooth(a.z,b.z,c.z,e.z,t)};};
        for(int i=0,k=0;i<tall;i++){while(k+2<g.n&&g.row[k+1]<=i)k++;const float t=float(i-g.row[k])/(g.row[k+1]-g.row[k]);
            const auto at=[&](int r,int j){return d[size_t(std::clamp(r,0,g.n-1))*g.m+j];};
            for(int j=0;j<g.m;j++)half[size_t(i)*g.m+j]=curve(at(k-1,j),at(k,j),at(k+1,j),at(k+2,j),t);}
        for(int j=0,k=0;j<wide;j++){
            const int q=g.closed?j%m:j;if(g.closed&&j==m)k=0;while(k+(g.closed?1:2)<g.m&&g.column[k+1]<=q)k++;
            const int end=k+1<g.m?g.column[k+1]:m;const float t=float(q-g.column[k])/(end-g.column[k]);
            const auto id=[&](int a){return g.closed?(a+g.m)%g.m:std::clamp(a,0,g.m-1);};
            for(int i=0;i<tall;i++){const V* h=&half[size_t(i)*g.m];o[size_t(i)*wide+j]=curve(h[id(k-1)],h[id(k)],h[id(k+1)],h[id(k+2)],t);}}
        return o;
    }
};
}
