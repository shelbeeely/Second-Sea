#pragma once
#include "jack.h"
#include <functional>
#include <deque>
#include <map>
#include <unordered_map>
// Ten people of the nineteen-fifties, five men and five women, dressed and with their hair done, on the one rig the film
// has: director/wardrobe.py cuts them, director/fit.py hangs them on the bones and packs them. Any pose of Jack's rig is a
// pose of theirs. She stands on the same bones a little nearer together and is drawn smaller.
namespace Wardrobe {
using Pose=Jack::Rig::Pose;
// The order is that of KINDS in director/wardrobe.py.
enum Kind {WOOL,LEATHER,POLISH,SATIN,DENIM,KNIT,FELT,GINGHAM,DOTS,TWEED,COTTON,METAL,PEARL,BARE,NYLON,RUBBER,JEWEL,TERRY,LACE,EYE,SCALP,HAIR,DIAL,FACE,HAND,LASH,CORD,LACQUER,GILT,PLUME,GLASS,STEEL,PAPER,SACK,WOOD,KINDS};
constexpr uint32_t ID=0x57000000;                                      // the number of a triangle: this, the look, the material
constexpr float NARROW=.38f,HER_SCALE=.93f,NECK=.24f;                    // as in tailor.py and heads.py
constexpr int FINE=2000,SHARE=4000;                                    // steps of a place in a decimetre, and of a weight in one: fit.py
struct Material {int kind=0;V a,b;float scale=1;};
struct Torn {                                                           // a piece with holes in it, one side of it: splicer.h
    struct Cut {uint32_t a,b;float f;};
    vector<Cut> cuts;vector<std::array<uint32_t,3>> face,edge;vector<P> harm;       // new points between two of the piece; an edge, and a point of the cloth it is the edge of; how bloody and dirty each point is
};
struct Piece {
    vector<Torn> torn;                                                  // for each side, if it is
    bool twin=false,skin=false,fine=false,crossed=false;int stuff=0,round=0,across=0,layer=0,parent=-1;vector<int> bones;     // `round`: how many columns, where the last lies on the first
    vector<V> p;vector<P> uv;vector<std::array<uint32_t,3>> face;
    vector<float> w;                                                    // [point][bone of this piece]
    vector<float> loose;                                                // cloth in motion (cloth.h): its `layer` from within, 9 for a shoe that all of it lies on, 8 for a shirt or a belt that only a jacket does, how far it may go from its bones; or it is sewn on `parent`, `crossed` on its other side
};
struct Thing;
struct Look {
    const Thing* thing=nullptr;                                         // or it is no person but a thing, in one of its colours
    int id=-1;bool plain=false;                                         // its place in the closet, which a copy keeps; and whether it has the hands of the film's own rig
    std::string name;bool her=false,spliced=false;int face=0;float heel=0;Pose stance[2];       // `face`: which of the faces is theirs
    vector<Material> stuff;vector<Piece> pieces;
    int locks=0,steps=0,tress=2;vector<V> hair;vector<float> wide;         // `tress`: which of the stuffs hair is
    float scale()const{return her?HER_SCALE:1;}
    // How high the pelvis is over the floor when the soles of the rig stand on it.
    float tall()const{return 9.36f*scale();}
};
inline float far(V a,V b){return sqrtf(dot(a-b,a-b));}
inline int swap(int j){return j>=3&&j<7?j+4:j>=7&&j<11?j-4:j>=15&&j<41?j+26:j>=41&&j<67?j-26:j;}

// A left hand for him and one for her, the right is its mirror image: "Rigged hand" by Elena FF, CC BY-SA 4.0, put on the
// bones of the rig by director/hands.py. Its light and dark, where the blood shows, and which of it is nail, in three maps.
struct Hands {
    int texels=0;V turns[2][20];Piece skin[2];vector<uint8_t> map;      // `turns`: where the bones from the root of the thumb to the end of the little finger do
    Hands(const char* path="local-assets/hand.bin"){
        const auto stop=[]{throw std::runtime_error("Missing or invalid hands: run python3 assets/unpack.py");};
        std::ifstream f(path,std::ios::binary);char id[4];uint32_t head[3];
        if(!f.read(id,4)||memcmp(id,"SSH1",4)||!f.read((char*)head,12)||head[0]<100||head[0]>65535||head[1]<100||head[1]>200000||head[2]<64||head[2]>4096)stop();
        const auto take=[&](auto kind,size_t n){vector<decltype(kind)> v(n);if(!f.read((char*)v.data(),std::streamsize(n*sizeof(kind))))stop();return v;};
        const size_t N=head[0],F=head[1];texels=int(head[2]);
        const auto uv=take(uint16_t(),2*N),t=take(uint16_t(),3*F);map=take(uint8_t(),size_t(3)*texels*texels);
        for(uint16_t i:t)if(i>=N)stop();
        for(int her=0;her<2;her++){
            const auto at=take(float(),60);const auto p=take(int16_t(),3*N);const auto bone=take(uint8_t(),4*N);const auto w=take(uint16_t(),4*N);Piece& c=skin[her];
            for(int i=0;i<20;i++){turns[her][i]={at[3*i],at[3*i+1],at[3*i+2]};if(!(dot(turns[her][i],turns[her][i])<100))stop();}
            int seen[Jack::Rig::joints];std::fill(std::begin(seen),std::end(seen),-1);
            for(uint8_t j:bone){if(j>=Jack::Rig::joints)stop();if(seen[j]<0){seen[j]=int(c.bones.size());c.bones.push_back(j);}}
            const size_t B=c.bones.size();c.skin=c.twin=c.fine=true;c.stuff=1;c.p.resize(N);c.uv.resize(N);c.w.assign(N*B,0);c.face.resize(F);
            for(size_t i=0;i<N;i++){
                c.p[i]=V{float(p[i]),float(p[N+i]),float(p[2*N+i])}/5000.f;c.uv[i]={uv[i]/65535.f,uv[N+i]/65535.f};float all=0;
                for(int k=0;k<4;k++){c.w[i*B+seen[bone[k*N+i]]]+=w[k*N+i];all+=w[k*N+i];}
                if(all<=0)stop();
                for(size_t b=0;b<B;b++)c.w[i*B+b]/=all;}
            for(size_t i=0;i<F;i++)for(int k=0;k<3;k++)c.face[i][k]=t[k*F+i];}
        if(f.peek()!=EOF)stop();
    }
    V sample(P t)const{                                                 // light and dark, blood, nail
        const float x=t.x*texels-.5f,y=t.y*texels-.5f;const int i=int(floorf(x)),j=int(floorf(y));const float u=x-i,v=y-j;V o;
        for(int a=0;a<2;a++)for(int b=0;b<2;b++){const size_t k=size_t(std::clamp(j+b,0,texels-1))*texels+std::clamp(i+a,0,texels-1),n=size_t(texels)*texels;o+=V{map[k]/128.f,map[n+k]/255.f,map[2*n+k]/255.f}*((a?u:1-u)*(b?v:1-v));}
        return o;}
};
inline const Hands& hands(){static const Hands h;return h;}

// Whole numbers of 16 bits, their low and high bytes apart: Packet in director/fit.py.
struct Unpack {
    std::string wrong;vector<uint8_t> low,high;size_t at=0;
    Unpack(const char* path,const char* name,const char* wrong):wrong(wrong){
        std::ifstream f(path,std::ios::binary);char id[4];uint32_t n=0;
        if(!f.read(id,4)||memcmp(id,name,4)||!f.read((char*)&n,4)||n<1000||n>60000000)stop();
        low.resize(n);high.resize(n);if(!f.read((char*)low.data(),n)||!f.read((char*)high.data(),n)||f.peek()!=EOF)stop();}
    [[noreturn]] void stop()const{throw std::runtime_error(wrong);}
    bool done()const{return at==low.size();}
    uint16_t word(){if(at>=low.size())stop();const uint16_t v=uint16_t(low[at]|high[at]<<8);at++;return v;}
    int whole(int lo,int hi){const int v=word();if(v<lo||v>hi)stop();return v;}
    float real(){uint32_t v=word();v|=uint32_t(word())<<16;float r;memcpy(&r,&v,4);if(!std::isfinite(r))stop();return r;}
    vector<int> line(int count,int across){                             // [row][column], packed a column at a time, each from the one before
        vector<int> v(size_t(count)*across);
        for(int c=0;c<across;c++){uint16_t s=0;for(int i=0;i<count;i++){s=uint16_t(s+word());v[size_t(i)*across+c]=int16_t(s);}}
        return v;}
};
inline void locks(Unpack& in,Look& l){                                    // hair: put_hair in director/fit.py
    l.locks=in.whole(0,20000);l.steps=in.whole(0,64);if(!l.locks)return;
    const int N=l.locks,S=l.steps;if(S<3)in.stop();
    const auto root=in.line(N,3),width=in.line(N,1);l.hair.resize(size_t(N)*S);l.wide.resize(N);
    for(int i=0;i<N;i++)l.wide[i]=float(width[i])/10000;
    vector<int> d(size_t(N)*S*3);
    for(int a=0;a<3;a++)for(int i=0;i<N;i++)d[(size_t(i)*S+1)*3+a]=int16_t(in.word());
    for(int a=0;a<3;a++)for(int s=2;s<S;s++)for(int i=0;i<N;i++)d[(size_t(i)*S+s)*3+a]=int16_t(in.word());
    for(int i=0;i<N;i++)for(int a=0;a<3;a++){
        int g=root[3*i+a],step=0;for(int s=0;s<S;s++){if(s){step+=d[(size_t(i)*S+s)*3+a];g+=step;}V& o=l.hair[size_t(i)*S+s];(a==0?o.x:a==1?o.y:o.z)=g/500.f;}}
}
struct Closet;
Look spliced(const Look& clean,int number,const Piece& body);             // splicer.h
struct Closet {
    static constexpr int LOOKS=10,JOINTS=Jack::Rig::joints;
    std::deque<Look> looks;Piece body[2];                                    // and what cloth in motion lies on, his and hers
    Closet(const char* path="local-assets/wardrobe.bin"){
        Unpack in(path,"SSW2","Missing or invalid wardrobe: run python3 assets/unpack.py");
        const auto stop=[&]{in.stop();};const auto word=[&]{return in.word();};const auto whole=[&](int lo,int hi){return in.whole(lo,hi);};const auto real=[&]{return in.real();};const auto line=[&](int count,int across){return in.line(count,across);};
        const auto grid=[&](int rows,int columns){
            vector<int> v(size_t(rows)*columns);
            for(int i=0;i<rows;i++)for(int j=0;j<columns;j++){
                const auto o=[&](int a,int b){return a<0||b<0?0:v[size_t(a)*columns+b];};
                v[size_t(i)*columns+j]=int16_t(word()+o(i-1,j)+o(i,j-1)-o(i-1,j-1));}
            return v;};
        const auto& rig=Jack::rig();
        const int heads=whole(1000,20000);
        const auto head=line(heads,1);
        const vector<int> places[2]={line(rig.count,3),line(rig.count,3)};
        const auto solid=[&](Piece& p){
            const int points=word(),low_=word(),faces=low_|word()<<16;if(points<3||faces<1||faces>400000)stop();
            p.p.resize(points);p.face.resize(faces);p.uv.resize(points);
            const auto v=line(points,3),t=line(faces,3);
            for(int i=0;i<points;i++){p.p[i]=V{float(v[3*i]),float(v[3*i+1]),float(v[3*i+2])}/FINE;p.uv[i]={p.p[i].x+.7f*p.p[i].z,p.p[i].y};}
            for(int i=0;i<faces;i++)for(int k=0;k<3;k++){p.face[i][k]=uint16_t(t[3*i+k]);if(int(p.face[i][k])>=points)stop();}
            const int own=whole(1,points);if(own!=1&&own!=points)stop();
            p.bones.resize(whole(1,JOINTS));for(int& j:p.bones)j=whole(0,JOINTS-1);const size_t B=p.bones.size();p.w.resize(size_t(points)*B);
            for(size_t b=0;b<B;b++){const auto g=line(own,1);for(int i=0;i<points;i++)p.w[size_t(i)*B+b]=float(g[own>1?i:0])/SHARE;}};
        for(Piece& p:body)solid(p);
        if(whole(LOOKS,LOOKS)!=LOOKS)stop();
        looks.resize(LOOKS);
        int next=0;
        for(Look& l:looks){
            for(int i=0;i<12;i++)if(const char c=char(word()))l.name+=c;
            l.her=whole(0,1);l.heel=real();
            l.face=next++;
            {
                Jack::Rig::Key key[2*JOINTS];
                for(auto& k:key)for(auto& q:k.q)q=int16_t(word());
                for(auto& k:key)for(auto& t:k.t)t=int16_t(word());
                for(int i=0;i<2*JOINTS;i++){const Quat q=Jack::Rig::quat(key[i]);if(fabsf(q.inner(q)-1)>.01f)stop();l.stance[i/JOINTS][i%JOINTS]={q.unit(),Jack::Rig::trans(key[i])};}}
            l.stuff.resize(whole(4,255));
            for(auto& s:l.stuff){s.kind=whole(0,KINDS-1);for(V* c:{&s.a,&s.b}){c->x=real();c->y=real();c->z=real();}s.scale=real();}
            // The head, with the weights it has in the rig, and the hands.
            {
                Piece p;p.skin=true;std::map<int,uint32_t> named;
                for(int t:head){
                    if(t<0||t>=int(rig.triangles))stop();
                    std::array<uint32_t,3> c;
                    for(int i=0;i<3;i++){
                        const int v=rig.faces[t][i];auto it=named.find(v);
                        if(it==named.end()){it=named.emplace(v,uint32_t(p.p.size())).first;const int* o=&places[l.her][3*v];p.p.push_back(V{float(o[0]),float(o[1]),float(o[2])}/FINE);p.uv.push_back(Jack::Rig::diffuse().vertex(v,Jack::Rig::FLESH));}
                        c[i]=it->second;}
                    p.face.push_back(c);}
                p.bones.resize(JOINTS);for(int j=0;j<JOINTS;j++)p.bones[j]=j;
                p.w.assign(p.p.size()*JOINTS,0);
                for(auto [v,i]:named)for(int a=0;a<5;a++)p.w[size_t(i)*JOINTS+rig.vertices[v].joint[a]]+=rig.vertices[v].w[a]/65535.f;
                l.pieces.push_back(std::move(p));l.pieces.push_back(hands().skin[l.her]);
                if(l.stuff[1].kind!=HAND)for(P& q:l.pieces[1].uv)q=q*4;    // the cloth of a glove by its true size
            }
            for(int c=whole(1,4000);c--;){
                Piece p;const bool sheet=whole(0,1);p.stuff=whole(0,int(l.stuff.size())-1);const int flags=whole(0,31);p.twin=flags&4;p.crossed=flags&16;p.parent=whole(0,4000);p.parent+=p.parent?1:-1;                 // his head and hands come first
                p.layer=whole(0,9);
                if(sheet){
                    p.bones.resize(whole(1,JOINTS));for(int& j:p.bones)j=whole(0,JOINTS-1);const size_t B=p.bones.size();
                    // Cloth that goes round has its seam twice, for the pattern does not meet there.
                    const bool closed=flags&1;const int rows=whole(2,4000),columns=whole(2,4000),wide=columns+closed;p.p.resize(size_t(rows)*wide);p.round=closed?wide:0;p.across=wide;
                    for(float V::*a:{&V::x,&V::y,&V::z}){const auto g=grid(rows,columns);for(int i=0;i<rows;i++)for(int j=0;j<wide;j++)p.p[size_t(i)*wide+j].*a=float(g[size_t(i)*columns+j%columns])/FINE;}
                    mesh(p,rows,wide,flags&2);lengths(p,rows,wide,flags&8);
                    const int kr=whole(1,rows),kc=whole(1,columns);p.w.resize(p.p.size()*B);
                    if(kr*kc>1&&(kr!=knots(rows)||kc!=knots(columns)))stop();
                    const auto each=[&](auto&& put){                    // from the knots to every point
                        const auto g=grid(kr,kc);
                        for(int i=0;i<rows;i++)for(int k=0;k<wide;k++){
                            const int j=k%columns;float v=float(g[0]);
                            if(kr*kc>1){
                                const auto [i0,i1,fi]=between(i,rows,false);const auto [j0,j1,fj]=between(j,columns,closed);
                                const auto o=[&](int a,int q){return float(g[size_t(a)*kc+q]);};
                                v=mix(mix(o(i0,j0),o(i0,j1),fj),mix(o(i1,j0),o(i1,j1),fj),fi);}
                            put(size_t(i)*wide+k,v);}};
                    for(size_t b=0;b<B;b++)each([&](size_t i,float v){p.w[i*B+b]=v/SHARE;});
                    if(p.layer&&p.layer<8){p.loose.resize(p.p.size());each([&](size_t i,float v){p.loose[i]=v<1?0:v/100;});}
                }else{
                    solid(p);
                    if(l.stuff[p.stuff].kind==EYE)for(size_t i=0;i<p.p.size();i++)p.uv[i]={p.p[i].x-copysignf(.352f,p.p[i].x),p.p[i].y-(l.her?7.319f-NECK:7.315f)};
                }
                l.pieces.push_back(std::move(p));
            }
            locks(in,l);
        }
        if(!in.done())stop();
        for(auto& look:looks){                                          // the last two, for draw() with an outfit; before the splicers, who copy them
            if(look.stuff.size()>254)stop();
            look.stuff.push_back({BARE,{1,1,1},{1,1,1},1});
            look.stuff.push_back({HAND,{1,1,1},{1,1,1},1});
        }
        looks.resize(2*LOOKS);
        #pragma omp parallel for schedule(dynamic)
        for(int i=0;i<LOOKS;i++)looks[LOOKS+i]=spliced(looks[i],i,body[looks[i].her]);
        for(int i=0;i<2*LOOKS;i++)looks[i].id=i;
    }
    const Look& find(const std::string& name)const{for(const auto& l:looks)if(l.name==name)return l;throw std::runtime_error("No "+name+" in the wardrobe");}
    int number(const Look& l)const{if(!l.thing&&l.id>=0)return l.id;throw std::runtime_error(l.name+" is not of this wardrobe");}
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
int number(const Look& l);const Look& look(int number);                 // of all of them, and of the things in things.h
// A bow or a scarf in the hair, which a hat has no room for.
inline bool headdress(const Look& l,const Piece& c){
    const int kind=l.stuff[c.stuff].kind;if(c.bones.size()!=1||c.bones[0]!=int(Jack::rig().head)||kind==SCALP||kind==EYE||kind==LASH)return false;
    float top=-9;for(V p:c.p)top=max(top,p.y);return top>7.75f;}

// ---- Posed ---------------------------------------------------------------------------------------------------------

// A pose of the rig as one of them stands in it: fingers bend where their own joints are. Her shoulders are nearer to her spine too, and her neck is shorter.
// `turns`: where those joints are, if they are not those of the rig.
inline Pose own(bool her,const Pose& p,const V* turns=nullptr){
    Pose o=p;
    for(int side=0;side<2;side++){
        const int collar=side?41:15,palm=collar+5;const float s=side?-1.f:1.f;const V in{her?-s*NARROW:0,0,0};
        const V moved=p[collar].q.rotate(in);
        for(int j=collar+1;j<=(turns?palm:palm+20);j++)o[j].t=p[j].t+moved-p[j].q.rotate(in);
        if(turns)for(int i=0;i<20;i++){V at=turns[i];at.x*=s;const auto& on=o[i%4?palm+i:palm];o[palm+1+i].t=on.q.rotate(at)+on.t-p[palm+1+i].q.rotate(at);}
    }
    if(her){const V low{0,-NECK,0};o[68].t=p[68].t+p[67].q.rotate(low)-p[68].q.rotate(low);}
    return o;
}
inline Pose own(const Look& l,const Pose& p){return own(l.her,p,l.plain?nullptr:hands().turns[l.her]);}
// ---- Eyes that see ----

constexpr V EYE_AT{.352f,7.315f,.285f};constexpr float EYE_R=.208f;       // his left one, before her neck is made shorter
// An eyeball by how far a place is from where it looks: a ball with a steeper dome, the cornea, before it. In life it is
// smaller; the head was made with this one, and all that is seen of it is its true size.
struct Eye {
    static constexpr float BALL=.205f,IRIS=.060f,CORNEA=.078f;
    static float high(float r){return sqrtf(max(0.f,sq(BALL)-r*r))+.012f*expf(-sq(r/.05f));}
    static float lean(float r){return mix(min(.95f,r/CORNEA),r/BALL,ss(.054f,.070f,r));}        // the sine of how far its surface leans there
};
// How wide a pupil is, half of it in dm, for the light that comes to the eye, in cd/m2 (Moon and Spencer 1944); and how it
// gets there: a fifth of a second late, quick to close, slow to open, and both eyes as one. A lamp that flares up makes one squint.
struct Pupil {
    static constexpr float LEAST=.008f,MOST=.040f;
    float half=.016f,seen=-1,used=-1,glare=0;
    static float rest(float light){return .005f*(4.9f-3*tanhf(.4f*log10f(max(light,1e-5f))));}
    void to(float light,float seconds){
        light=max(light,1e-5f);if(seen<0){seen=used=log2f(light);half=rest(light);return;}
        seen+=(log2f(light)-seen)*(1-expf(-seconds/.13f));used+=(seen-used)*(1-expf(-seconds/2.5f));
        const float goal=rest(exp2f(seen));half+=(goal-half)*(1-expf(-seconds/(goal<half?.21f:1.1f)));glare=clamp((seen-used)*.10f,0,.38f);}
};
// The face about the eyes. `inner` and `outer`: how far the ends of the brows are up, dm; `knit`: how far they are drawn
// together; `lids`: how heavy the upper ones are; `squint`: how far the lower ones are pushed up, as in a smile that is meant;
// `uneven`: the one brow over the other.
struct Mood {float inner=0,outer=0,knit=0,lids=.15f,squint=.2f,smile=.5f,uneven=0;};
inline Mood mood(int look){                                             // by Look::face
    static constexpr Mood ALL[]={                                       // as LOOKS in director/wardrobe.py
        {.000f,.008f,.010f,.12f,.35f,.45f,.25f},                        // suit: sure of himself
        {.002f,.026f,.004f,.21f,.40f,.70f,.9f},                         // dinner: one brow up
        {-.012f,-.002f,.014f,.20f,.40f,.35f,.4f},                       // rocker: from under his brows
        {.014f,.016f,0,.10f,.50f,1.05f,0},                              // sport: glad to see you
        {.004f,.010f,0,.13f,.65f,1.05f,.2f},                            // worker: the sun in his eyes
        {.014f,.020f,0,.15f,.50f,1.15f,.1f},                            // shirtwaist: warm
        {.002f,.032f,0,.26f,.30f,.75f,.3f},                             // gown: looks down on you a little
        {.010f,.024f,0,.19f,.35f,.80f,-.5f},                            // costume: all attention
        {.034f,.032f,0,.05f,.45f,1.25f,0},                              // bobbysoxer: wide awake
        {.004f,.036f,0,.20f,.55f,1.15f,.9f}};                           // capri: up to something
    return ALL[look];
}
// Where somebody looks, as how far the iris goes on the eyeball (to their left, up), how far the lids are down, 1 is shut,
// one over how far off that is, and the face that goes with it.
struct Glance {P look;float shut=.15f,near=0;Mood face;};
// The eye never rests: it goes from place to place in jumps, some three in two seconds, and blinks every few. Now and then
// the face answers: the brows go up, the smile deepens. `t` in seconds, `at` is where the one they look at is.
inline Glance glance(int look,float t,P at={},float near=0,float glare=0){
    const auto one=[&](int k,int what){return rnd(hash32(uint32_t(k*7919+what*131+look*104729+17)));};
    Glance g;g.near=near;const float s=t/.68f+one(0,9);const int k=int(floorf(s));const float into=(s-k)*.68f,go=ss(0,.045f,into);
    const auto spot=[&](int k){const float wide=one(k,1)<.25f?1.f:.35f;return P{(one(k,2)-.5f)*.036f*wide,(one(k,3)-.5f)*.014f*wide};};
    const P a=spot(k-1),b=spot(k);g.look={clamp(at.x+mix(a.x,b.x,go),-.058f,.058f),clamp(at.y+mix(a.y,b.y,go),-.026f,.026f)};
    const float c=t/3.3f+one(0,5);const int n=int(floorf(c));const float since=(c-n-.2f-.5f*one(n,6))*3.3f;
    const float blink=since>0&&since<.30f&&t>0?(since<.09f?ss(0,.09f,since):ss(.30f,.12f,since)):0;
    const float answer=t>0?ss(-.10f,.18f,since-.15f)*ss(1.5f,.7f,since-.15f):0;                 // after the blink
    Mood& m=g.face;m=mood(look);m.inner+=.012f*answer;m.outer+=.016f*answer;m.squint+=.18f*answer+glare;m.smile+=.22f*answer-.5f*glare;m.knit+=.030f*glare;m.inner-=.05f*glare;m.outer-=.05f*glare;
    g.shut=mix(clamp(m.lids-(g.look.y>0?7.f:2.f)*g.look.y-.05f*answer+.8f*glare,-.16f,.8f),1.f,blink);return g;     // the lid goes along when the eye looks up or down
}
// What the way from somebody's head to `d`, as that head has it, is for their eyes.
inline P toward(V d){d=norm(d);return d.z>.2f?P{d.x*EYE_R,d.y*EYE_R}:P{};}
// The edge of the upper lid and of the lower one, over the middle of the eyeball, `e` out from it.
inline P lids(float e,bool her){                                         // measured on the two heads, from the nose outwards
    static constexpr float UP[2][10]={{-.001f,.027f,.039f,.047f,.047f,.043f,.035f,.027f,.011f,-.009f},{.015f,.039f,.047f,.055f,.055f,.051f,.047f,.035f,.019f,-.005f}},
        LOW[2][10]={{-.065f,-.081f,-.085f,-.089f,-.089f,-.089f,-.085f,-.077f,-.069f,-.057f},{-.081f,-.093f,-.097f,-.101f,-.101f,-.097f,-.089f,-.081f,-.073f,-.057f}};
    const float k=clamp((e+.132f)/.03f,0.f,8.999f);const int i=int(k);return {mix(UP[her][i],UP[her][i+1],k-i),mix(LOW[her][i],LOW[her][i+1],k-i)};
}
// A place of a face at rest when its lids are so: they slide over the ball. With them goes a little life about the mouth.
inline V living(V p,bool her,const Glance& eyes){
    const float shut=eyes.shut;
    const float low=her?NECK:0,s=p.x<0?-1.f:1.f,a=fabsf(p.x),y=p.y+low;if(p.z<.02f||y<6.2f||y>7.8f)return p;
    const float e=a-EYE_AT.x,h=y-EYE_AT.y;const P lid=lids(e,her);const float across=ss(.185f,.135f,fabsf(e));
    if(across>0){
        const float up=ss(-.03f,.0f,h-(lid.x+lid.y)*.5f)*ss(lid.x+.105f,lid.x+.012f,h)*across,down=ss(.03f,.0f,h-(lid.x+lid.y)*.5f)*ss(lid.y-.10f,lid.y-.01f,h)*across;
        const float move=-up*shut*(lid.x-lid.y)*.96f+down*(lid.x-lid.y)*(.02f+.05f*shut+.24f*min(1.f,eyes.face.squint)*(1-.5f*sq(e/.13f)));
        if(up+down>0){const float g=h+move,ball=sq(EYE_R+.006f)-e*e-g*g;p.y+=move;
            const float dome=.012f*expf(-(sq(s*e-eyes.look.x)+sq(g-eyes.look.y))/sq(.05f));                       // and over the cornea
            if(ball>0&&up>0&&h<lid.x+.07f)p.z=mix(p.z,max(p.z,EYE_AT.z+sqrtf(ball)+dome),up*ss(0,.12f,shut)*ss(lid.x-.022f,lid.x-.006f,h));}
    }
    // The brows, and the skin that goes with them; the cheeks, that push the lower lids up; the corners of the mouth.
    const Mood& m=eyes.face;const auto hill=[](float x,float at,float wide){return expf(-sq((x-at)/wide));};const float front=ss(.0f,.2f,p.z),odd=1+.8f*m.uneven*s;
    const float brow=(y<7.52f?hill(y,7.52f,.105f):hill(y,7.52f,.26f))*front,in=hill(a,.17f,.15f)*brow,out=hill(a,.52f,.20f)*brow;
    p.y+=m.inner*in*(1+.35f*m.uneven*s)+m.outer*out*odd;p.x-=s*m.knit*in;p.z+=.5f*m.knit*in;
    const float smile=m.smile*(1+.12f*m.uneven*s),corner=hill(a,.27f,.105f)*hill(y,6.57f,.12f)*ss(.1f,.25f,p.z),cheek=hill(a,.50f,.17f)*hill(y,6.93f,.19f)*front,bag=hill(a,.36f,.15f)*hill(y,7.165f,.035f)*front;
    p.y+=smile*(.036f*corner+.018f*cheek);p.x+=s*smile*.012f*corner;p.z+=smile*(.018f*cheek-.006f*corner)+.016f*min(1.f,m.squint)*bag;
    return p;
}
// The cloth of a piece on somebody who stands so: points and normals.
struct Laid {vector<V> p,n;};
// Torn edges end in threads: they come out of the cloth, bend down and are never two alike.
inline void frayed(Builder& b,const Torn& t,const Laid& o,const vector<P>& uv,float coarse){
    for(size_t i=0;i<t.edge.size();i++){
        const auto [x,y,z]=t.edge[i];uint32_t s=hash32(uint32_t(i)*2713+x);const auto any=[&]{return rnd(s=hash32(s));};
        const V along=o.p[y]-o.p[x],away=norm((o.p[x]+o.p[y])*.5f-o.p[z]+V{1e-6f,0,0});const int many=int(sqrtf(dot(along,along))*55*coarse+any());
        for(int k=0;k<many;k++){
            const float f=any(),long_=.04f+.26f*sq(any())+(any()>.98f?.35f:0),thick=.0035f+.0025f*any();const V from=o.p[x]+along*f,n=norm(o.n[x]+o.n[y]),side=norm(cross(away,n)+V{1e-6f,0,0})*thick;
            V way=norm(away+norm(along+V{0,1e-6f,0})*(.9f*(any()-.5f))+n*(.8f*(any()-.4f))),was=from-away*.01f;const P q=uv[x];
            for(int j=0;j<3;j++){const V now=was+way*(long_/3);way=norm(way+V{.5f*(any()-.5f),-.45f,.5f*(any()-.5f)});const float w0=1-j/4.f,w1=1-(j+1)/4.f;
                b.smoothTri(was-side*w0,was+side*w0,now+side*w1,n,n,n,q,q,q);b.smoothTri(was-side*w0,now+side*w1,now-side*w1,n,n,n,q,q,q);was=now;}}}
}
// `shift`: how far each point has gone from there as cloth, before they are drawn smaller.
inline Laid lay(const Look& l,const Piece& c,const Pose& pose,bool mirror,const vector<V>* shift=nullptr,bool normals=true){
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
        p=real.rotate(p)+(dual*real.conj()).v*2;if(shift&&!shift->empty())p+=(*shift)[i];
        o.p[i]=p*l.scale();
    }
    if(!normals)return o;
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
// A triangle of skin as the round surface that its normals tell of (Vlachos et al. 2001), so that a cheek has no corners.
template<class F> void rounded(Builder& b,const std::array<V,3>& p,const std::array<V,3>& n,const std::array<P,3>& uv,int fine,F each){
    V edge[3][2],middle;
    for(int a=0;a<3;a++){const int c=(a+1)%3;const V e=p[c]-p[a];edge[a][0]=(p[a]*2+p[c]-n[a]*dot(e,n[a]))/3.f;edge[a][1]=(p[c]*2+p[a]+n[c]*dot(e,n[c]))/3.f;middle+=edge[a][0]+edge[a][1];}
    middle=middle*(1/4.f)-(p[0]+p[1]+p[2])*(1/6.f);
    const auto at=[&](int i,int j,V& q,V& m,P& t){
        const float v=float(i)/fine,w=float(j)/fine,u=1-v-w;
        q=p[0]*(u*u*u)+p[1]*(v*v*v)+p[2]*(w*w*w)+(edge[0][0]*(u*u*v)+edge[0][1]*(u*v*v)+edge[1][0]*(v*v*w)+edge[1][1]*(v*w*w)+edge[2][0]*(w*w*u)+edge[2][1]*(w*u*u))*3.f+middle*(6*u*v*w);
        m=norm(n[0]*u+n[1]*v+n[2]*w);t=uv[0]*u+uv[1]*v+uv[2]*w;};
    for(int i=0;i<fine;i++)for(int j=0;i+j<fine;j++){
        const auto part=[&](float s){const float v=(i+s)/fine,w=(j+s)/fine;each(1-v-w,v,w);};part(1/3.f);
        V q[4],m[4];P t[4];at(i,j,q[0],m[0],t[0]);at(i+1,j,q[1],m[1],t[1]);at(i,j+1,q[2],m[2],t[2]);b.smoothTri(q[0],q[1],q[2],m[0],m[1],m[2],t[0],t[1],t[2]);
        if(i+j+2<=fine){part(2/3.f);at(i+1,j+1,q[3],m[3],t[3]);b.smoothTri(q[1],q[3],q[2],m[1],m[3],m[2],t[1],t[3],t[2]);}}
}
// `b` is his pelvis: X his left, Y up, Z ahead. `strands` is into how many hairs each lock is drawn: 1 far off, 5 in a portrait.
// `moved`: the clothes as cloth, for a piece and a side (Cloth::shift), or as they were cut.
using Moved=std::function<vector<V>(int piece,int side)>;
// How wide the pupils of somebody who is drawn already are: it goes in bits 16 to 23 of the number of each triangle of the eyes.
inline void pupils(Mesh& m,const Look& l,float half){
    const uint32_t id=ID|uint32_t(closet().number(l))<<8|4,w=uint32_t(1+254*clamp((half-Pupil::LEAST)/(Pupil::MOST-Pupil::LEAST)));
    for(auto& k:m.skin)if((k.id&0xff00ffff)==id)k.id=id|w<<16;}
inline float pupil(uint32_t id){const int w=id>>16&255;return w?mix(Pupil::LEAST,Pupil::MOST,(w-1)/254.f):.016f;}
struct Hidden {bool bald=false,neat=false;vector<std::pair<V,V>> press;};      // what of theirs goes for it
struct Sea {V up;float t;};                                             // they are under water: which way is up there, from the pelvis, and the time in seconds
inline void tresses(Builder& b,const Look& l,const Pose::value_type& h,int strands,const Hidden& gone={},const Sea* sea=nullptr);
inline void draw(Builder& b,const Look& l,const Pose& given,int strands=3,const Moved& moved={},Glance eyes={},const Hidden& gone={},const std::string& outfit={},const Sea* sea=nullptr){
    const Pose pose=own(l,given);const uint32_t id=ID|uint32_t(closet().number(l))<<8;
    const auto was=b.id;const Mat mat=b.mat;b.mat=STONE;
    const bool changed=!outfit.empty();
    if(changed){
        // Draw exposed surfaces of this same character beneath the garment.
        const Piece& form=closet().body[l.her];
        // Tuck cut edges into the neckline, cuffs and hems in rest space.
        Piece exposed=form;
        for(V& a:exposed.p){
            if(a.y>4.2f&&fabsf(a.x)<1.8f){
                float k=outfit=="jane"?clamp((4.96f-a.y)*2.3f):clamp((5.94f-a.y)*1.8f);
                a.x*=1-.39f*k;
                a.z=mix(a.z,-.59f,.64f*k);
            }
            if(a.y<0&&a.y> -4&&fabsf(a.x)<2&&outfit=="jane"){
                const float k=clamp((a.y+3.6f)*.74f);
                a.x*=1-.13f*k;
                a.z=mix(a.z,-.38f,.26f*k);
            }
        }
        auto mesh=lay(l,exposed,pose,false);
        for(size_t i=0;i<form.p.size();i++){
            const V a=form.p[i];
            if(a.y< -7.4f&&(outfit=="lady"||outfit=="jane")){
                const float k=clamp((-a.y-7.4f)/.94f);
                mesh.p[i]+=pose[a.x>0?5:9].q.rotate({0,-.47f*k,.31f*k})*l.scale();
            }
        }
        b.id=id|uint32_t(l.stuff.size()-2);
        const bool dress=outfit=="jane"||outfit=="lady";
        for(auto [i,j,k]:form.face){
            V p=(form.p[i]+form.p[j]+form.p[k])/3;
            const bool jane=outfit=="jane";
            const bool neck=p.y>(jane?4.22f:5.06f)&&fabsf(p.x)<(jane?1.65f:.76f);
            const bool arm=p.y<(outfit=="toasty"?.86f:.53f)&&p.y>-.95f&&fabsf(p.x)>(l.her?2.f:2.38f);
            const bool leg=dress&&p.y<(jane?-.78f:-3.75f);
            if(arm||neck||leg)b.smoothTri(mesh.p[i],mesh.p[j],mesh.p[k],mesh.n[i],mesh.n[j],mesh.n[k],form.uv[i],form.uv[j],form.uv[k]);
        }
    }
    for(const Piece& part:l.pieces)for(int side=0;side<=int(part.twin);side++){
        if(changed && &part!=&l.pieces[0] && &part!=&l.pieces[1]&&l.stuff[part.stuff].kind!=LASH&&l.stuff[part.stuff].kind!=EYE)continue;
        const bool nativeHand=changed && &part==&l.pieces[1];
        const Piece& c=nativeHand?hands().skin[l.her]:part;
        if(gone.neat&&headdress(l,c))continue;
        vector<V> shift=moved&&!c.skin?moved(int(&c-l.pieces.data()),side):vector<V>{};
        if(&c==&l.pieces[0]){const Quat q=pose[Jack::rig().head].q;shift.resize(c.p.size());for(size_t i=0;i<shift.size();i++)shift[i]=q.rotate(living(c.p[i],l.her,eyes)-c.p[i]);}
        Laid o=lay(l,c,pose,side,&shift);b.id=id|uint32_t(nativeHand?l.stuff.size()-1:c.stuff);
        if(!c.torn.empty()){
            const Torn& t=c.torn[side];vector<P> uv=c.uv;for(auto [i,j,f]:t.cuts){o.p.push_back(mix(o.p[i],o.p[j],f));o.n.push_back(norm(mix(o.n[i],o.n[j],f)));uv.push_back(c.uv[i]*(1-f)+c.uv[j]*f);}
            const int fine=(c.skin||l.stuff[c.stuff].kind==BARE)&&strands>3?(c.fine?1:2)*(strands>5?2:1):1;
            for(auto [i,j,k]:t.face){if(side)std::swap(j,k);
                const auto soil=[&](float u,float v,float w){const P h=t.harm[i]*u+t.harm[j]*v+t.harm[k]*w;b.id=id|uint32_t(c.stuff)|uint32_t(15*h.x+.5f)<<20|uint32_t(15*h.y+.5f)<<16;};
                if(fine>1){rounded(b,{o.p[i],o.p[j],o.p[k]},{o.n[i],o.n[j],o.n[k]},{uv[i],uv[j],uv[k]},fine,soil);continue;}
                // The edge of a stain is finer than the cloth is woven of triangles.
                const float x[3]={t.harm[i].x,t.harm[j].x,t.harm[k].x};if(strands>5&&max({x[0],x[1],x[2]})-min({x[0],x[1],x[2]})>.05f){
                    constexpr int F=4;const auto at=[&](int v,int w,V& p,V& n,P& q){const float y=float(v)/F,z=float(w)/F,u=1-y-z;p=o.p[i]*u+o.p[j]*y+o.p[k]*z;n=norm(o.n[i]*u+o.n[j]*y+o.n[k]*z);q=uv[i]*u+uv[j]*y+uv[k]*z;};
                    const auto part=[&](int v0,int w0,int v1,int w1,int v2,int w2){V p[3],n[3];P q[3];at(v0,w0,p[0],n[0],q[0]);at(v1,w1,p[1],n[1],q[1]);at(v2,w2,p[2],n[2],q[2]);const float y=(v0+v1+v2)/(3.f*F),z=(w0+w1+w2)/(3.f*F);soil(1-y-z,y,z);b.smoothTri(p[0],p[1],p[2],n[0],n[1],n[2],q[0],q[1],q[2]);};
                    for(int v=0;v<F;v++)for(int w=0;v+w<F;w++){part(v,w,v+1,w,v,w+1);if(v+w+2<=F)part(v+1,w,v+1,w+1,v,w+1);}
                    continue;}
                soil(1/3.f,1/3.f,1/3.f);b.smoothTri(o.p[i],o.p[j],o.p[k],o.n[i],o.n[j],o.n[k],uv[i],uv[j],uv[k]);}
            b.id=id|uint32_t(c.stuff)|0x480000;frayed(b,t,o,uv,strands>8?1.f:strands>3?.6f:.25f);continue;}
        if(c.skin&&!c.fine&&strands>3){const int fine=strands>5?4:2;for(auto [i,j,k]:c.face){if(side)std::swap(j,k);rounded(b,{o.p[i],o.p[j],o.p[k]},{o.n[i],o.n[j],o.n[k]},{c.uv[i],c.uv[j],c.uv[k]},fine,[](float,float,float){});}}
        else for(auto [i,j,k]:c.face){if(side)std::swap(j,k);b.smoothTri(o.p[i],o.p[j],o.p[k],o.n[i],o.n[j],o.n[k],c.uv[i],c.uv[j],c.uv[k]);}
    }
    const auto& h=pose[Jack::rig().head];const float s=l.scale();const auto to=[&](V p){return (h.q.rotate(p)+h.t)*s;};
    // The eyes turn in the head, and a line of tears lies along the lower lids.
    const float low=l.her?NECK:0;
    for(int side=-1;side<2;side+=2){
        b.id=id|4;const V C{side*EYE_AT.x,EYE_AT.y-low,EYE_AT.z};const P a{clamp(eyes.look.x-side*EYE_AT.x*eyes.near*Eye::BALL,-.062f,.062f),eyes.look.y};   // each to its own side of what is near
        const V Z=norm(V{a.x,a.y,sqrtf(sq(Eye::BALL)-dot(a,a))}),X=norm(cross(V{0,1,0},Z)),Y=cross(Z,X);
        static constexpr float RING[]={0,.008f,.016f,.024f,.032f,.040f,.047f,.053f,.058f,.063f,.069f,.080f,.095f,.112f,.130f,.148f,.165f,.180f,.192f,.200f};constexpr int M=48;
        const auto on=[&](int i,int j,V& p,V& n,P& q){const float r=RING[i],w=TAU*j/M;q=P{cosf(w),sinf(w)}*r;const float s=Eye::lean(r);p=to(C+X*q.x+Y*q.y+Z*Eye::high(r));n=h.q.rotate((X*cosf(w)+Y*sinf(w))*s+Z*sqrtf(1-s*s));};
        const auto patch=[&](auto on,int i,int j){V p[4],n[4];P q[4];on(i,j,p[0],n[0],q[0]);on(i+1,j,p[1],n[1],q[1]);on(i+1,j+1,p[2],n[2],q[2]);on(i,j+1,p[3],n[3],q[3]);
            b.smoothTri(p[0],p[1],p[2],n[0],n[1],n[2],q[0],q[1],q[2]);if(dot(p[0]-p[3],p[0]-p[3])>1e-12f)b.smoothTri(p[0],p[2],p[3],n[0],n[2],n[3],q[0],q[2],q[3]);};
        for(int i=0;i+1<int(std::size(RING));i++)for(int j=0;j<M;j++)patch(on,i,j);
        const auto tear=[&](int i,int j,V& p,V& n,P& q){
            const auto at=[&](float e){const P lid=lids(e,l.her);V r{side*(EYE_AT.x+e),EYE_AT.y-low+lid.y,0};const auto ball=[&]{return EYE_AT.z+sqrtf(max(.001f,sq(Eye::BALL)-e*e-sq(r.y+low-EYE_AT.y)));};r.z=ball();r=living(r,l.her,eyes);r.z=ball();return r;};
            const float e=-.128f+.262f*i/40;const V r=at(e),o=norm(r-C),along=norm(at(e+.004f)-at(e-.004f)),up=cross(along,o)*float(side);const float w=TAU*j/8;
            n=h.q.rotate(o*cosf(w)+up*sinf(w));p=to(r+(o*cosf(w)*.0045f+up*sinf(w)*.0065f)*ss(0,.12f,i/40.f)*ss(1,.88f,i/40.f));q={.4f+e,.02f*j};};
        for(int i=0;i<40;i++)for(int j=0;j<8;j++)patch(tear,i,j);
    }
    // Lashes: fine curved hairs on the edges of the lids, that go with them. Those that lie together lean together.
    b.id=id|3;
    for(int side=-1;side<2;side+=2)for(int row=0;row<2;row++){
        const int N=row?(l.her?52:40):(l.her?150:104);const float full=(row?.036f:.082f)*(l.her?1.f:.74f),thick=(l.her?.0030f:.0020f)*(row?.7f:1.f);
        for(int i=0;i<N;i++){
            const auto any=[&](int k,int of){return rnd(hash32(uint32_t(of*31+row*977+k*7+(side>0)*5003+l.her*77)))-.5f;};
            const int tuft=(i+int(3*any(5,i/3)))/4;
            const float e=-.122f+.258f*(i+.5f+.9f*any(1,i))/N;const P lid=lids(e,l.her);V r{side*(EYE_AT.x+e),EYE_AT.y-low+(row?lid.y-.003f:lid.x+.001f+.005f*(any(6,i)+.5f)),0};
            const auto ball=[&](float out){const float dy=r.y+low-EYE_AT.y,ex=side*r.x-EYE_AT.x;return EYE_AT.z+sqrtf(max(.001f,sq(EYE_R+out)-ex*ex-dy*dy));};
            r.z=ball(.004f);r=living(r,l.her,eyes);r.z=ball(row?.006f:.011f);
            const float fan=e*4.2f+.10f+.55f*any(2,tuft)+.16f*any(2,i);
            const V out=norm(V{side*fan,row?-.55f:-.05f+(r.y+low-EYE_AT.y)*2.f+.25f*any(4,tuft),1.f}),up{0,row?-1.f:1.f,0},x=norm(cross(out,up));
            const float len_=full*(.62f+.5f*(any(3,i)+.5f)+.3f*(any(3,tuft)+.5f))*(1+(row?0:1.2f)*max(0.f,e))*ss(-.17f,-.07f,e);
            V was=r;for(int k=0;k<5;k++){const float f=(k+1)/5.f,g=k/5.f;const V now=r+out*(len_*f*(1-.30f*f))+up*(len_*(row?.35f:.72f)*f*f);
                const V n=h.q.rotate(norm(out+up*.4f)),x0=x*(thick*.5f*(1-.8f*g)),x1=x*(thick*.5f*(1-.8f*f));
                b.smoothTri(to(was-x0),to(was+x0),to(now+x1),n,n,n,{float(i),g},{float(i)+.9f,g},{float(i)+.9f,f});b.smoothTri(to(was-x0),to(now+x1),to(now-x1),n,n,n,{float(i),g},{float(i)+.9f,f},{float(i),f});was=now;}
        }
    }
    tresses(b,l,h,strands,gone,sea);
    b.id=was;b.mat=mat;
}
inline void tresses(Builder& b,const Look& l,const Pose::value_type& h,int strands,const Hidden& gone,const Sea* sea){
    if(gone.bald)return;
    const float s_=l.scale(),low=l.her?NECK:0;const auto to=[&](V p){return (h.q.rotate(p)+h.t)*s_;};
    // Hair: each lock is some hairs side by side, flat to the head.
    b.id=ID|uint32_t(number(l))<<8|uint32_t(l.tress);constexpr V SKULL{0,7.5f,-.46f};
    const int S=l.steps;vector<V> at(S),along(S),side(S),pressed(S);
    vector<std::pair<V,float>> skin;                                    // the scalp from within: which way, and how far
    if(!gone.press.empty())for(const Piece& c:l.pieces)if(l.stuff[c.stuff].kind==SCALP)for(V p:c.p){p=p+V{0,low,0}-SKULL;const float d=sqrtf(dot(p,p));skin.push_back({p/d,d});}
    const auto dry=[&](V p){const V o=V{p.x,p.y+low,p.z}-SKULL;const float round=1/sqrtf(sq(o.x/.93f)+sq(o.y/1.19f)+sq(o.z/1.12f));if(round>.98f&&p.y+low>6.3f){p=SKULL+o*(round*1.02f);p.y-=low;}return p;};   // never into the head
    const auto afloat=[&](const V* g){                                  // the farther from its root, the more a lock goes where the water does
        const V up=h.q.conj().rotate(sea->up),out=norm(V{g[0].x,g[0].y+low,g[0].z}-SKULL);const float t=.5f*sea->t;V p=g[0];float all=0;vector<V> o(S);o[0]=p;
        for(int k=1;k<S;k++){
            const V d=g[k]-g[k-1];const float step=sqrtf(dot(d,d));all+=step;const float go=.92f*ss(.15f,1.3f,all),w=2.6f*all-2.2f*t+3*g[0].x+2*g[0].y;
            const V flow{field.n(p.y*.5f+t,p.z*.5f+.2f*p.x),field.n(p.x*.5f+31,p.z*.5f-t),field.n(p.x*.5f-t,p.y*.5f+63)},wave=cross(out,V{.3f,.5f,.8f})*(.55f*sinf(w))+cross(out,V{.8f,-.3f,.2f})*(.4f*cosf(.8f*w));
            const V way=out*(1.1f-.5f*min(1.f,all*.5f))+up*.3f+flow*1.9f+wave;
            o[k]=p=dry(p+norm(d*(1/max(step,1e-5f))*(1-go)+norm(way)*go+V{0,1e-5f,0})*step);}
        return o;};
    vector<int> tuft;vector<V> drift;                                   // which strand each lock is in, and how those lie
    if(sea){const int many=min(l.locks,56);vector<V> root(many);
        for(int i=0;i<many;i++){const V* g=&l.hair[size_t(int64_t(i)*l.locks/many)*S];root[i]=g[0];const auto o=afloat(g);drift.insert(drift.end(),o.begin(),o.end());}
        for(int i=0;i<l.locks;i++){const V g=l.hair[size_t(i)*S];int best=0;for(int j=1;j<many;j++)if(dot(root[j]-g,root[j]-g)<dot(root[best]-g,root[best]-g))best=j;tuft.push_back(best);}}
    for(int i=0;i<l.locks;i++){
        const V* g=&l.hair[size_t(i)*S];uint32_t r=hash32(uint32_t(i)*977+13);
        // Under a hat or a mask it lies flat on the skull.
        if(!gone.press.empty()){for(int k=0;k<S;k++){
            V p=g[k];const V q{p.x,p.y+low,p.z};float in=0;for(auto [o,n]:gone.press)in=max(in,ss(-.42f,.06f,dot(q-o,n)));
            if(in>0){const V o=q-SKULL;const float d=sqrtf(dot(o,o)),round=1/sqrtf(sq(o.x/.93f)+sq(o.y/1.19f)+sq(o.z/1.12f));float sum=0,all=0;
                for(auto [way,r]:skin)if(const float c=dot(o,way)/d;c>.93f){const float w=expf(160*(c-1));sum+=w*r;all+=w;}
                const float bone=all>.01f?max(round*d,sum/all+.012f):round*d;if(d>bone){p=SKULL+o*mix(1.f,(bone+.02f*min(1.f,d-bone))/d,in);p.y-=low;}}
            pressed[k]=p;}
            g=pressed.data();}
        // In water hair has no weight: it spreads from the head, and what grows together goes together, narrower to its end.
        if(sea){const V* lead=&drift[size_t(tuft[i])*S];float all=0;pressed=afloat(g);
            for(int k=1;k<S;k++){const V d=g[k]-g[k-1];all+=sqrtf(dot(d,d));const float f=float(k)/(S-1);pressed[k]=dry(mix(pressed[k],lead[k]+(g[0]-lead[0])*(1-.8f*f),.9f*f*ss(.2f,1.f,all)));}
            g=pressed.data();}
        const auto any=[&]{return rnd(r=hash32(r))-.5f;};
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
            if(strands>3)at[0]=mix(at[0],at[1],.9f*(any()+.5f));             // no two begin in one line, and each is thin where it leaves the skin
            for(int k=0;k+1<S;k++){
                const float f=float(k)/(S-1),e=float(k+1)/(S-1);const V x0=side[k]*(wide*(k||strands<4?.5f:.15f)*(1-.7f*f*f)),x1=side[k+1]*(wide*.5f*(1-.7f*e*e));
                const V n0=cross(side[k],along[k]),n1=cross(side[k+1],along[k+1]);const float w0=dot(n0,g[k]-SKULL)<0?-1.f:1.f,w1=dot(n1,g[k+1]-SKULL)<0?-1.f:1.f;
                const auto turn=[&](V n){return h.q.rotate(norm(n));};
                const V a=turn(n0*w0-side[k]*.6f),c=turn(n0*w0+side[k]*.6f),d=turn(n1*w1-side[k+1]*.6f),m=turn(n1*w1+side[k+1]*.6f);
                b.smoothTri(to(at[k]-x0),to(at[k]+x0),to(at[k+1]+x1),a,c,m,{shade,f},{shade+.9f,f},{shade+.9f,e});
                b.smoothTri(to(at[k]-x0),to(at[k+1]+x1),to(at[k+1]-x1),a,m,d,{shade,f},{shade+.9f,e},{shade,e});}
        }
    }
}
}
#include "splicer.h"
#include "things.h"
