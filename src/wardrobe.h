#pragma once
#include "jack.h"
#include <map>
// Ten people of the nineteen-fifties, five men and five women, dressed and with their hair done, on the one rig the film
// has: director/wardrobe.py cuts them, director/fit.py hangs them on the bones and packs them. Any pose of Jack's rig is a
// pose of theirs. She stands on the same bones a little nearer together and is drawn smaller.
namespace Wardrobe {
using Pose=Jack::Rig::Pose;
// The order is that of KINDS in director/wardrobe.py.
enum Kind {WOOL,LEATHER,POLISH,SATIN,DENIM,KNIT,FELT,GINGHAM,DOTS,TWEED,COTTON,METAL,PEARL,BARE,NYLON,RUBBER,JEWEL,TERRY,LACE,EYE,SCALP,HAIR,DIAL,FACE,HAND,LASH,KINDS};
constexpr uint32_t ID=0x57000000;                                      // the number of a triangle: this, the look, the material
constexpr float NARROW=.38f,HAND_SCALE=.88f,HER_SCALE=.93f,NECK=.24f;    // as in tailor.py and heads.py
constexpr V WRIST{3.81f,-.53f,.35f};
constexpr int FINE=2000,SHARE=4000;                                    // steps of a place in a decimetre, and of a weight in one: fit.py
struct Material {int kind=0;V a,b;float scale=1;};
struct Piece {
    bool twin=false,skin=false;int stuff=0,round=0;vector<int> bones;     // `round`: how many columns, where the last lies on the first
    vector<V> p;vector<P> uv;vector<std::array<uint32_t,3>> face;
    vector<float> w;                                                    // [point][bone of this piece]
};
struct Look {
    std::string name;bool her=false;float heel=0;Pose stance[2];
    vector<Material> stuff;vector<Piece> pieces;
    int locks=0,steps=0;vector<V> hair;vector<float> wide;
    float scale()const{return her?HER_SCALE:1;}
    // How high the pelvis is over the floor when the soles of the rig stand on it.
    float tall()const{return 9.36f*scale();}
};
inline float far(V a,V b){return sqrtf(dot(a-b,a-b));}
inline int swap(int j){return j>=3&&j<7?j+4:j>=7&&j<11?j-4:j>=15&&j<41?j+26:j>=41&&j<67?j-26:j;}

struct Closet {
    static constexpr int LOOKS=10,JOINTS=Jack::Rig::joints;
    vector<Look> looks;
    Closet(const char* path="local-assets/wardrobe.bin"){
        const auto stop=[]{throw std::runtime_error("Missing or invalid wardrobe: run python3 assets/unpack.py");};
        std::ifstream f(path,std::ios::binary);char id[4];uint32_t n=0;
        if(!f.read(id,4)||memcmp(id,"SSW1",4)||!f.read((char*)&n,4)||n<1000||n>40000000)stop();
        vector<uint8_t> low(n),high(n);
        if(!f.read((char*)low.data(),n)||!f.read((char*)high.data(),n)||f.peek()!=EOF)stop();
        size_t at=0;
        const auto word=[&]{if(at>=n)stop();const uint16_t v=uint16_t(low[at]|high[at]<<8);at++;return v;};
        const auto whole=[&](int lo,int hi){const int v=word();if(v<lo||v>hi)stop();return v;};
        const auto real=[&]{uint32_t v=word();v|=uint32_t(word())<<16;float r;memcpy(&r,&v,4);if(!std::isfinite(r))stop();return r;};
        const auto line=[&](int count,int across){                       // [row][column], packed a column at a time, each from the one before
            vector<int> v(size_t(count)*across);
            for(int c=0;c<across;c++){uint16_t s=0;for(int i=0;i<count;i++){s=uint16_t(s+word());v[size_t(i)*across+c]=int16_t(s);}}
            return v;};
        const auto grid=[&](int rows,int columns){
            vector<int> v(size_t(rows)*columns);
            for(int i=0;i<rows;i++)for(int j=0;j<columns;j++){
                const auto o=[&](int a,int b){return a<0||b<0?0:v[size_t(a)*columns+b];};
                v[size_t(i)*columns+j]=int16_t(word()+o(i-1,j)+o(i,j-1)-o(i-1,j-1));}
            return v;};
        const auto& rig=Jack::rig();
        const int heads=whole(1000,20000),hands=whole(1000,20000);
        const auto head=line(heads,1),hand=line(hands,1);
        vector<int> body[2]={line(rig.count,3),line(rig.count,3)};
        if(whole(LOOKS,LOOKS)!=LOOKS)stop();
        looks.resize(LOOKS);
        for(Look& l:looks){
            for(int i=0;i<12;i++)if(const char c=char(word()))l.name+=c;
            l.her=whole(0,1);l.heel=real();
            Jack::Rig::Key key[2*JOINTS];
            for(auto& k:key)for(auto& q:k.q)q=int16_t(word());
            for(auto& k:key)for(auto& t:k.t)t=int16_t(word());
            for(int i=0;i<2*JOINTS;i++){const Quat q=Jack::Rig::quat(key[i]);if(fabsf(q.inner(q)-1)>.01f)stop();l.stance[i/JOINTS][i%JOINTS]={q.unit(),Jack::Rig::trans(key[i])};}
            l.stuff.resize(whole(4,255));
            for(auto& s:l.stuff){s.kind=whole(0,KINDS-1);for(V* c:{&s.a,&s.b}){c->x=real();c->y=real();c->z=real();}s.scale=real();}
            // His head and hands, with the weights they have in the rig.
            for(int k=0;k<2;k++){
                Piece p;p.skin=true;p.stuff=k;std::map<int,uint32_t> named;
                for(int t:k?hand:head){
                    if(t<0||t>=int(rig.triangles))stop();
                    std::array<uint32_t,3> c;
                    for(int i=0;i<3;i++){
                        const int v=rig.faces[t][i];auto it=named.find(v);
                        if(it==named.end()){it=named.emplace(v,uint32_t(p.p.size())).first;const int* o=&body[l.her][3*v];p.p.push_back(V{float(o[0]),float(o[1]),float(o[2])}/FINE);p.uv.push_back(Jack::Rig::diffuse().vertex(v,Jack::Rig::FLESH));}
                        c[i]=it->second;}
                    p.face.push_back(c);}
                p.bones.resize(JOINTS);for(int j=0;j<JOINTS;j++)p.bones[j]=j;
                p.w.assign(p.p.size()*JOINTS,0);
                for(auto [v,i]:named)for(int a=0;a<5;a++)p.w[size_t(i)*JOINTS+rig.vertices[v].joint[a]]+=rig.vertices[v].w[a]/65535.f;
                l.pieces.push_back(std::move(p));
            }
            for(int c=whole(1,4000);c--;){
                Piece p;const bool sheet=whole(0,1);p.stuff=whole(0,int(l.stuff.size())-1);const int flags=whole(0,15);p.twin=flags&4;
                p.bones.resize(whole(1,JOINTS));for(int& j:p.bones)j=whole(0,JOINTS-1);const size_t B=p.bones.size();
                if(sheet){
                    // Cloth that goes round has its seam twice, for the pattern does not meet there.
                    const bool closed=flags&1;const int rows=whole(2,4000),columns=whole(2,4000),wide=columns+closed;p.p.resize(size_t(rows)*wide);p.round=closed?wide:0;
                    for(float V::*a:{&V::x,&V::y,&V::z}){const auto g=grid(rows,columns);for(int i=0;i<rows;i++)for(int j=0;j<wide;j++)p.p[size_t(i)*wide+j].*a=float(g[size_t(i)*columns+j%columns])/FINE;}
                    mesh(p,rows,wide,flags&2);lengths(p,rows,wide,flags&8);
                    const int kr=whole(1,rows),kc=whole(1,columns);p.w.resize(p.p.size()*B);
                    if(kr*kc>1&&(kr!=knots(rows)||kc!=knots(columns)))stop();
                    for(size_t b=0;b<B;b++){
                        const auto g=grid(kr,kc);
                        for(int i=0;i<rows;i++)for(int k=0;k<wide;k++){
                            const int j=k%columns;float v=float(g[0]);
                            if(kr*kc>1){
                                const auto [i0,i1,fi]=between(i,rows,false);const auto [j0,j1,fj]=between(j,columns,closed);
                                const auto o=[&](int a,int q){return float(g[size_t(a)*kc+q]);};
                                v=mix(mix(o(i0,j0),o(i0,j1),fj),mix(o(i1,j0),o(i1,j1),fj),fi);}
                            p.w[(size_t(i)*wide+k)*B+b]=v/SHARE;}}
                }else{
                    const int points=word(),low_=word(),faces=low_|word()<<16;if(points<3||faces<1||faces>400000)stop();
                    p.p.resize(points);p.face.resize(faces);p.uv.resize(points);
                    const auto v=line(points,3),t=line(faces,3);
                    for(int i=0;i<points;i++){p.p[i]=V{float(v[3*i]),float(v[3*i+1]),float(v[3*i+2])}/FINE;p.uv[i]={p.p[i].x+.7f*p.p[i].z,p.p[i].y};}
                    for(int i=0;i<faces;i++)for(int k=0;k<3;k++){p.face[i][k]=uint16_t(t[3*i+k]);if(int(p.face[i][k])>=points)stop();}
                    const int own=whole(1,points);if(own!=1&&own!=points)stop();p.w.resize(size_t(points)*B);
                    for(size_t b=0;b<B;b++){const auto g=line(own,1);for(int i=0;i<points;i++)p.w[size_t(i)*B+b]=float(g[own>1?i:0])/SHARE;}
                    if(l.stuff[p.stuff].kind==EYE)for(int i=0;i<points;i++)p.uv[i]={p.p[i].x-copysignf(.352f,p.p[i].x),p.p[i].y-(l.her?7.319f-NECK:7.315f)};
                }
                l.pieces.push_back(std::move(p));
            }
            l.locks=whole(0,20000);l.steps=whole(0,64);
            if(l.locks){
                const int N=l.locks,S=l.steps;if(S<3)stop();
                const auto root=line(N,3),width=line(N,1);l.hair.resize(size_t(N)*S);l.wide.resize(N);
                for(int i=0;i<N;i++)l.wide[i]=float(width[i])/10000;
                vector<int> d(size_t(N)*S*3);
                for(int a=0;a<3;a++)for(int i=0;i<N;i++)d[(size_t(i)*S+1)*3+a]=int16_t(word());
                for(int a=0;a<3;a++)for(int s=2;s<S;s++)for(int i=0;i<N;i++)d[(size_t(i)*S+s)*3+a]=int16_t(word());
                for(int i=0;i<N;i++)for(int a=0;a<3;a++){
                    int g=root[3*i+a],step=0;for(int s=0;s<S;s++){if(s){step+=d[(size_t(i)*S+s)*3+a];g+=step;}V& o=l.hair[size_t(i)*S+s];(a==0?o.x:a==1?o.y:o.z)=g/500.f;}}
            }
        }
        if(at!=n)stop();
    }
    const Look& find(const std::string& name)const{for(const auto& l:looks)if(l.name==name)return l;throw std::runtime_error("No "+name+" in the wardrobe");}
    int number(const Look& l)const{return int(&l-looks.data());}
    // Which rows of a sheet have weights of their own, as knots() in fit.py: how many, and which one is `k`.
    static int knots(int n){return n<9?n:(n-1)/3+1;}
    static int knot(int k,int n){return n<9?k:int(std::nearbyint(double(k)*(n-1)/(knots(n)-1)));}
    struct Between {int a,b;float f;};
    static Between between(int i,int n,bool closed){
        const int c=knots(n);int k=min(c-1,n<9?i:int(int64_t(i)*(c-1)/(n-1))+1);while(k>0&&knot(k,n)>i)k--;
        if(k==c-1){if(!closed)return {k,k,0};return {k,0,float(i-knot(k,n))/float(n-knot(k,n))};}
        return {k,k+1,float(i-knot(k,n))/float(knot(k+1,n)-knot(k,n))};
    }
    // As Sheet.faces and lengths in tailor.py. A circle of skirt has the places of the cloth it was cut from, so that its dots stay round.
    static void mesh(Piece& p,int n,int m,bool flip){
        for(int i=0;i+1<n;i++)for(int j=0;j+1<m;j++){
            const uint32_t a=i*m+j,b=a+1,d=a+m,c=b+m;
            const auto add=[&](uint32_t x,uint32_t y,uint32_t z){p.face.push_back(flip?std::array<uint32_t,3>{z,y,x}:std::array<uint32_t,3>{x,y,z});};
            if((i+j)&1){add(a,b,c);add(a,c,d);}else{add(a,b,d);add(b,c,d);}
        }
    }
    static void lengths(Piece& p,int n,int m,bool round){
        p.uv.resize(size_t(n)*m);const auto at=[&](int i,int j){return p.p[size_t(i)*m+j];};
        vector<float> all(n);float v=0;
        for(int i=0;i<n;i++){
            float u=0,mean=0;
            if(i){float s=0;for(int j=0;j<m;j++)s+=far(at(i,j),at(i-1,j));v+=s/m;}
            for(int j=0;j<m;j++){p.uv[size_t(i)*m+j]={u,v};mean+=u;if(j+1<m)u+=far(at(i,j+1),at(i,j));}
            all[i]=u;mean/=m;if(!round)for(int j=0;j<m;j++)p.uv[size_t(i)*m+j].x-=mean;
        }
        if(!round)return;
        const float turn=(all[0]-all[n-1])/v;                            // the hem is its first row
        for(int i=0;i<n;i++)for(int j=0;j<m;j++){P& q=p.uv[size_t(i)*m+j];const float a=q.x/all[i]*turn,r=all[i]/turn;q={r*sinf(a),r*cosf(a)};}
    }
};
inline const Closet& closet(){static const Closet c;return c;}

// ---- Posed ---------------------------------------------------------------------------------------------------------

// Hers: her shoulders are nearer to her spine, her hands are smaller and her neck is shorter, so those bones turn about other places.
inline Pose hers(const Pose& p){
    Pose o=p;
    for(int side=0;side<2;side++){
        const int collar=side?41:15,palm=collar+5;const float s=side?-1.f:1.f;const V in{-s*NARROW,0,0},w{s*WRIST.x,WRIST.y,WRIST.z};
        const V moved=p[collar].q.rotate(in);
        for(int j=collar+1;j<=palm;j++)o[j].t=p[j].t+moved-p[j].q.rotate(in);
        const V own=w+in;const Quat back=p[palm].q.conj();
        for(int j=palm+1;j<=palm+20;j++){
            const Quat r=(back*p[j].q).unit();const V t=back.rotate(p[j].t-p[palm].t);
            // In the palm: x -> r(x-own)+own+s(r w+t-w).
            const V shift=own-r.rotate(own)+(r.rotate(w)+t-w)*HAND_SCALE;
            o[j]={(o[palm].q*r).unit(),o[palm].q.rotate(shift)+o[palm].t};
        }
    }
    const V low{0,-NECK,0};o[68].t=p[68].t+p[67].q.rotate(low)-p[68].q.rotate(low);
    return o;
}
// The cloth of a piece on somebody who stands so: points and normals.
struct Laid {vector<V> p,n;};
inline Laid lay(const Look& l,const Piece& c,const Pose& pose,bool mirror){
    const size_t B=c.bones.size(),N=c.p.size();vector<Jack::Dual> d(B);
    for(size_t b=0;b<B;b++){const auto& t=pose[mirror?swap(c.bones[b]):c.bones[b]];d[b]={t.q,(Quat{0,t.t}*t.q)*.5f};}
    Laid o;o.p.resize(N);o.n.assign(N,{});
    for(size_t i=0;i<N;i++){
        const float* w=&c.w[i*B];Quat real{0,{}},dual{0,{}};int first=-1;
        for(size_t b=0;b<B;b++)if(w[b]>0){
            if(first<0||w[b]>w[first])first=int(b);}
        for(size_t b=0;b<B;b++)if(w[b]>0){const float s=d[first].q.inner(d[b].q)<0?-w[b]:w[b];real=real+d[b].q*s;dual=dual+d[b].d*s;}
        const float k=1/sqrtf(real.inner(real));real=real*k;dual=dual*k;
        V p=c.p[i];if(mirror)p.x=-p.x;
        o.p[i]=(real.rotate(p)+(dual*real.conj()).v*2)*l.scale();
    }
    for(auto [i,j,k]:c.face){const V e=cross(o.p[j]-o.p[i],o.p[k]-o.p[i])*(mirror?-1.f:1.f);for(auto a:{i,j,k})o.n[a]+=e;}
    if(c.round)for(size_t i=0;i<N;i+=c.round){V &a=o.n[i],&b=o.n[i+c.round-1];a=b=a+b;}
    for(V& v:o.n)v=dot(v,v)>1e-18f?norm(v):V{0,1,0};
    if(c.skin){                                                         // the mesh of the rig has the same place several times, where its maps meet
        std::map<std::array<int,3>,V> all;const auto key=[&](V p){return std::array<int,3>{int(lroundf(p.x*FINE)),int(lroundf(p.y*FINE)),int(lroundf(p.z*FINE))};};
        for(size_t i=0;i<N;i++)all[key(c.p[i])]+=o.n[i];
        for(size_t i=0;i<N;i++){const V v=all[key(c.p[i])];if(dot(v,v)>1e-6f)o.n[i]=norm(v);}
    }
    return o;
}
// `b` is his pelvis: X his left, Y up, Z ahead. `strands` is into how many hairs each lock is drawn: 1 far off, 5 in a portrait.
inline void draw(Builder& b,const Look& l,const Pose& given,int strands=3){
    const Pose pose=l.her?hers(given):given;const uint32_t id=ID|uint32_t(closet().number(l))<<8;
    const auto was=b.id;const Mat mat=b.mat;b.mat=STONE;
    for(const Piece& c:l.pieces)for(int side=0;side<=int(c.twin);side++){
        const Laid o=lay(l,c,pose,side);b.id=id|uint32_t(c.stuff);
        for(auto [i,j,k]:c.face){if(side)std::swap(j,k);b.smoothTri(o.p[i],o.p[j],o.p[k],o.n[i],o.n[j],o.n[k],c.uv[i],c.uv[j],c.uv[k]);}
    }
    // Hair: each lock is some hairs side by side, flat to the head.
    const auto& h=pose[Jack::rig().head];const float s=l.scale();const auto to=[&](V p){return (h.q.rotate(p)+h.t)*s;};
    b.id=id|2;constexpr V SKULL{0,7.5f,-.46f};
    const int S=l.steps;vector<V> at(S),along(S),side(S);
    for(int i=0;i<l.locks;i++){
        const V* g=&l.hair[size_t(i)*S];uint32_t r=hash32(uint32_t(i)*977+13);const auto any=[&]{return rnd(r=hash32(r))-.5f;};
        for(int k=0;k<S;k++){const V d=g[min(k+1,S-1)]-g[max(k-1,0)];along[k]=dot(d,d)>1e-12f?norm(d):k?along[k-1]:V{0,1,0};}
        V x=cross(along[0],norm(g[0]-SKULL));if(dot(x,x)<.03f)x=cross(along[0],V{.3f,.2f,1});
        for(int k=0;k<S;k++){
            x=x-along[k]*dot(x,along[k]);const V o=cross(along[k],norm(g[k]-SKULL));      // the frame goes along, and lies down where the head says how
            if(dot(o,o)>.09f){const V n=norm(o);x=norm(x)*.7f+n*(dot(n,x)<0?-.3f:.3f);}
            x=norm(x);side[k]=x;}
        for(int q=0;q<strands;q++){
            const float off=strands>1?(q+.5f)/strands-.5f:0,wander=any()*1.1f,rise=any()*1.7f,shade=float(int(4096*(any()+.5f)))+.02f,wide=l.wide[i]*(strands>1?1.5f/strands:1.f)*(.8f+.4f*(any()+.5f));
            for(int k=0;k<S;k++){
                const float f=float(k)/(S-1);const V up=cross(side[k],along[k]);
                at[k]=g[k]+side[k]*(l.wide[i]*(off*(1-.55f*f)*1.3f+wander*.5f*f))+up*(l.wide[i]*(strands>1?.55f:0)*rise);}
            for(int k=0;k+1<S;k++){
                const float f=float(k)/(S-1),e=float(k+1)/(S-1);const V x0=side[k]*(wide*.5f*(1-.7f*f*f)),x1=side[k+1]*(wide*.5f*(1-.7f*e*e));
                const V n0=cross(side[k],along[k]),n1=cross(side[k+1],along[k+1]);const float w0=dot(n0,g[k]-SKULL)<0?-1.f:1.f,w1=dot(n1,g[k+1]-SKULL)<0?-1.f:1.f;
                const auto turn=[&](V n){return h.q.rotate(norm(n));};
                const V a=turn(n0*w0-side[k]*.6f),c=turn(n0*w0+side[k]*.6f),d=turn(n1*w1-side[k+1]*.6f),m=turn(n1*w1+side[k+1]*.6f);
                b.smoothTri(to(at[k]-x0),to(at[k]+x0),to(at[k+1]+x1),a,c,m,{shade,f},{shade+.9f,f},{shade+.9f,e});
                b.smoothTri(to(at[k]-x0),to(at[k+1]+x1),to(at[k+1]-x1),a,m,d,{shade,f},{shade+.9f,e},{shade,e});}
        }
    }
    b.id=was;b.mat=mat;
}
}
