#pragma once
#include "model.h"

namespace Jack {
// SSJ5 is one hip-relative rig with five 120 Hz motion clips and the give of his clothes. The shot owns the
// character's path, not the cache; only Board is in the room of the cabin itself. Every lens draws this same pose: director/act_jack.py and dress_jack.py.
using Q=Quat;
struct Transform {Q q;V t;};
struct Dual {Q q,d;};
enum class Motion { Recovery, Surface, Travel, Stand, Board };
// Own: what he sees of himself, all of it but his head and neck.
enum class View { Body, Own };
// Where he looks, from his pelvis, and how much of his head's own unrest that takes out.
struct Look {V to;float hold=0;};
struct Rig {
    static constexpr unsigned count=7116, triangles=12576, joints=69, rate=120, clothRate=30, clips=5, header=15;
    enum Flag {ARM=1,SKINNED=2,LEFT=4,HEAD=8};
    struct Vertex {int16_t p[3];uint16_t w[5];uint8_t joint[5],pad;};
    struct Key {int16_t q[4],t[3];};
    using Face=std::array<uint16_t,3>;
    unsigned head=0,wrist=0,samples[clips]={},worn=0,shapes=0;
    V wristRest;
    vector<Face> faces;
    vector<uint8_t> flags;
    // What each triangle of him is made of, and the hair: what grows out of the skull, some millimetres thick.
    enum Part {NONE,FLESH,HAIR,WOOL,TROUSERS,BOOTS};vector<uint8_t> part;vector<V> grown;
    static bool scalp(V p){return (p.y>7.72f&&p.z<.60f)||(p.y>6.55f&&p.z<-.42f&&fabsf(p.x)<1.05f);}
    vector<Vertex> vertices;
    vector<Key> keys;
    // The give of the clothes: `shapes` ways in which `worn` vertices leave the skin, and how much of each thirty times a second.
    vector<uint16_t> cloth;
    vector<int16_t> give,weights;
    float most=0;
    bool valid=false;
    static_assert(sizeof(Vertex)==22&&sizeof(Key)==14&&sizeof(Face)==6);
    static unsigned folds(unsigned n){return (n-1)/(rate/clothRate)+2;}
    bool load(const char* path){
        valid=false;
        if(!path||!*path)return false;
        std::ifstream f(path,std::ios::binary);
        uint32_t h[header];
        if(!f.read((char*)h,sizeof h)||memcmp(h,"SSJ5",4)||h[1]!=count||h[2]!=triangles||h[8]!=rate||h[9]!=joints||h[10]>=joints||h[11]>=joints||
           h[12]<1000||h[12]>count||h[13]<1||h[13]>256||h[14]!=clothRate)return false;
        size_t all=0,fold=0;
        for(unsigned k=0;k<clips;k++){samples[k]=h[3+k];if(samples[k]<2||samples[k]>4000)return false;all+=samples[k];fold+=folds(samples[k]);}
        head=h[10];wrist=h[11];worn=h[12];shapes=h[13];
        faces.resize(triangles);flags.resize(triangles);vertices.resize(count);keys.resize(joints*all);
        cloth.resize(worn);give.resize(size_t(3)*worn*shapes);weights.resize(shapes*fold);
        int16_t wp[3];
        auto read=[&](auto& v){return bool(f.read((char*)v.data(),v.size()*sizeof v[0]));};
        if(!read(faces)||!read(flags)||!read(vertices)||!f.read((char*)wp,sizeof wp)||!read(keys)||
           !read(cloth)||!f.read((char*)&most,4)||!read(give)||!read(weights)||f.peek()!=EOF)return false;
        if(!(most>0&&most<4*shapes))return false;
        wristRest={wp[0]*.001f,wp[1]*.001f,wp[2]*.001f};
        for(unsigned i=0;i<triangles;i++){
            if(flags[i]>15||(flags[i]&LEFT&&!(flags[i]&ARM))||(flags[i]&HEAD&&!(flags[i]&SKINNED)))return false;
            for(auto j:faces[i])if(j>=count)return false;
        }
        for(auto i:cloth)if(i>=count)return false;
        grown.assign(count,{});part.resize(triangles);const auto at=[&](int i){const auto& p=vertices[i].p;return V{p[0]*.001f,p[1]*.001f,p[2]*.001f};};
        for(unsigned f=0;f<triangles;f++){
            const auto [i,j,k]=faces[f];const float y=at(i).y;
            part[f]=flags[f]&HEAD&&scalp(at(i))&&scalp(at(j))&&scalp(at(k))?HAIR:flags[f]&SKINNED?FLESH:flags[f]&ARM||y>-.4f?WOOL:y>-8.3f?TROUSERS:BOOTS;
            if(part[f]==HAIR)for(auto a:{i,j,k}){const V p=at(a);grown[a]=norm(p-V{0,7.2f,-.45f})*(.09f+.05f*field.n(5*p.x+p.z,4*p.y));}
        }
        for(auto& v:vertices){
            unsigned sum=0;for(int i=0;i<5;i++){if(v.joint[i]>=joints)return false;sum+=v.w[i];}
            if(sum!=65535)return false;
        }
        for(auto& k:keys){
            Q q=quat(k);float n=q.inner(q);if(!(n>.999f&&n<1.001f))return false;
        }
        details();
        return valid=true;
    }
    static Q quat(const Key& k){return {k.q[0]/32767.f,{k.q[1]/32767.f,k.q[2]/32767.f,k.q[3]/32767.f}};}
    static V trans(const Key& k){return {k.t[0]*.001f,k.t[1]*.001f,k.t[2]*.001f};}
    // The sample a time falls on, and the fraction. The original 6.4 s recovery fits the existing six-second opening.
    float sample(Motion motion,float seconds)const{
        if(!valid||!std::isfinite(seconds))throw std::runtime_error("Invalid Jack rig or pose time");
        const float n=float(samples[int(motion)]-1);
        return clamp(motion==Motion::Recovery?seconds/6*n:seconds*rate,0.f,n);
    }
    using Pose=std::array<Transform,joints>;
    Pose transforms(Motion motion,float seconds,Look look={})const{
        const float f=sample(motion,seconds);
        const unsigned k=min(samples[int(motion)]-2,unsigned(f));const float u=f-k;
        size_t offset=0;for(int i=0;i<int(motion);i++)offset+=samples[i];
        Pose result;
        for(unsigned j=0;j<joints;j++){
            const auto& a=keys[(offset+k)*joints+j];const auto& b=keys[(offset+k+1)*joints+j];
            Q qa=quat(a),qb=quat(b);if(qa.inner(qb)<0)qb=qb*-1;
            result[j]={(qa*(1-u)+qb*u).unit(),mix(trans(a),trans(b),u)};
        }
        if(look.hold>0)turn(result,look);
        return result;
    }
    // His neck. The head turns from where the clip has it towards what he looks at, as far as a neck goes from his chest,
    // and his eyes do the rest. It is half in the neck and half where the skull sits on it, for every camera alike.
    static constexpr V NECK{0,5.59f,-.56f},SKULL{0,6.29f,-.60f},BROW{0,7.31f,.50f};
    void turn(Pose& pose,Look look)const{
        const Transform chest=pose[13],was=pose[head];
        const V want=chest.q.conj().rotate(norm(look.to));
        const float yaw=clamp(atan2f(want.x,max(.05f,want.z)),-1.15f,1.15f),pitch=clamp(asinf(clamp(want.y,-1.f,1.f)),-.95f,1.0f);
        const Q to=chest.q*Q{cosf(yaw/2),{0,sinf(yaw/2),0}}*Q{cosf(pitch/2),{-sinf(pitch/2),0,0}};
        Q full=was.q;if(full.inner(to)<0)full=full*-1;full=(full*(1-look.hold)+to*look.hold).unit();
        const Transform low=pose[14];Q half=low.q;if(half.inner(full)<0)half=half*-1;half=(half+full).unit();
        const V neck=low.q.rotate(NECK)+low.t,skull=half.rotate(SKULL-NECK)+neck;
        pose[head-1]={half,neck-half.rotate(NECK)};pose[head]={full,skull-full.rotate(SKULL)};
    }
    // How far the clothes have left the skin, before it is posed.
    vector<V> rest(Motion motion,float seconds)const{
        vector<V> p(count);for(unsigned i=0;i<count;i++)p[i]={vertices[i].p[0]*.001f,vertices[i].p[1]*.001f,vertices[i].p[2]*.001f};
        const float f=sample(motion,seconds)*clothRate/rate;const unsigned k=unsigned(f);const float u=f-k;
        size_t offset=0;for(int i=0;i<int(motion);i++)offset+=folds(samples[i]);
        for(unsigned s=0;s<shapes;s++){
            const int16_t* w=&weights[(offset+k)*shapes+s];const float a=mix(float(w[0]),float(w[shapes]),u)/32767*most/32767;
            const int16_t* g=&give[size_t(3)*worn*s];
            if(a!=0)for(unsigned i=0;i<worn;i++)p[cloth[i]]+=V{float(g[3*i]),float(g[3*i+1]),float(g[3*i+2])}*a;
        }
        return p;
    }
    vector<V> positions(const Pose& tr,const vector<V>& rest)const{
        std::array<Dual,joints> pose;
        for(unsigned j=0;j<joints;j++){const auto& t=tr[j];pose[j]={t.q,(Q{0,t.t}*t.q)*.5f};}
        vector<V> pos(count);
        for(unsigned i=0;i<count;i++){
            const auto& v=vertices[i];Q real{},dual{};const Q ref=pose[v.joint[0]].q;
            for(int a=0;a<5;a++){
                if(!v.w[a])continue;
                const auto& d=pose[v.joint[a]];
                const float w=v.w[a]/65535.f*(ref.inner(d.q)<0?-1.f:1.f);
                real=real+d.q*w;dual=dual+d.d*w;
            }
            const float n=1/sqrtf(real.inner(real));real=real*n;dual=dual*n;
            pos[i]=real.rotate(rest[i])+(dual*real.conj()).v*2;
        }
        return pos;
    }
    vector<V> positions(Motion motion,float seconds,Look look={})const{return positions(transforms(motion,seconds,look),rest(motion,seconds));}
    void draw(Builder& b,Motion motion,float seconds,View view=View::Body,Look look={})const{
        auto shape=rest(motion,seconds);for(unsigned i=0;i<count;i++)shape[i]+=grown[i];
        const auto pos=positions(transforms(motion,seconds,look),shape);vector<V> n(count);
        for(auto [i,j,k]:faces){V d=cross(pos[j]-pos[i],pos[k]-pos[i]);for(auto a:{i,j,k})n[a]+=d;}
        for(auto& v:n)v=dot(v,v)>1e-18f?norm(v):V{0,1,0};
        for(unsigned f=0;f<triangles;f++){
            if(view==View::Own&&flags[f]&HEAD)continue;
            auto [i,j,k]=faces[f];b.mat=flags[f]&SKINNED?SKIN:STONE;
            b.smoothTri(pos[i],pos[j],pos[k],n[i],n[j],n[k],{float(part[f]),0},{float(f+1),0});
        }
    }
    // Its colour, in every shot that has him. The wool is wet.
    static constexpr uint32_t WORN=0x4a00;                             // and the number of what he wears, plus the part, where a shader goes by numbers
    static V paint(int part){static constexpr V INK[]={{.20f,.20f,.20f},{.42f,.26f,.18f},{.030f,.020f,.014f},{.100f,.104f,.104f},{.048f,.044f,.044f},{.038f,.024f,.016f}};return INK[std::clamp(part,0,5)];}
    static V paint(const Mesh::Skin& k){return paint(int(k.uv[0].x));}
    // The same close by. Where a ray met him on his resting body decides it, so his nails, the knit, the seams and the laces
    // go with him in every shot. `px` is the size of a pixel there, in units; what is finer than that is left out.
    struct Worn{V ink;float shine;};
    struct Nail{V tip,along,up,side;};
    vector<Nail> nails;vector<float> fold;                             // and how far a vertex lies in the bend of two joints
    V at(unsigned i)const{const auto& p=vertices[i].p;return {p[0]*.001f,p[1]*.001f,p[2]*.001f};}
    void details(){
        vector<V> sum(joints);vector<float> all(joints);vector<uint8_t> own(count);fold.assign(count,0);
        for(unsigned i=0;i<count;i++){
            const auto& v=vertices[i];int a=0,b=1;if(v.w[1]>v.w[0])std::swap(a,b);for(int k=2;k<5;k++)if(v.w[k]>v.w[a]){b=a;a=k;}else if(v.w[k]>v.w[b])b=k;
            own[i]=v.joint[a];sum[own[i]]+=at(i);all[own[i]]++;fold[i]=min(1.f,4.f*v.w[a]*v.w[b]/(65535.f*65535.f));
        }
        for(unsigned j=wrist+1;j<67;j++){                              // the last joints of the fingers, four in a chain, the thumb first
            const unsigned k=(j-(j<41?21:47));if(j>40&&j<47)continue;if(k%4!=3)continue;
            if(!all[j]||!all[j-1])continue;
            const V mid=sum[j]/all[j],go=norm(mid-sum[j-1]/all[j-1]);const float s=mid.x>0?1.f:-1.f;V out=k==3?norm(V{s*.35f,.25f,.9f}):V{s,0,0};out=norm(out-go*dot(out,go));
            float far=-9;for(unsigned i=0;i<count;i++)if(own[i]==j)far=max(far,dot(at(i)-mid,go));
            nails.push_back({mid+go*far,go,out,cross(go,out)});
        }
    }
    Worn dress(const Mesh::Skin& k,float u,float v,float px)const{return k.uv[1].x>0?dress(unsigned(k.uv[1].x)-1,u,v,px):Worn{paint(k),.10f};}
    Worn dress(unsigned f,float u,float v,float px)const{
        const int is=part[f];V c=paint(is);float shine=is==WOOL?.02f:.10f;const auto& t=faces[f];const V a=at(t[0]),b=at(t[1]),e=at(t[2]);
        const V p=a*(1-u-v)+b*u+e*v;const float bend=fold[t[0]]*(1-u-v)+fold[t[1]]*u+fold[t[2]]*v;
        const auto fine=[&](float size){return ss(.8f*size,.25f*size,px);};
        if(is==FLESH){
            c=c*(1+.34f*fbm3(p*1.9f,3)+.30f*fine(.05f)*fbm3(p*16,3));shine=.16f;
            if(flags[f]&ARM){
                c=mix(c,V{.50f,.21f,.155f},.42f*bend);
                const float finger=fabsf(p.x)<3.35f?ss(-.75f,-.95f,p.y):ss(-1.42f,-1.52f,p.y);                    // not over the back of the hand
                const float crease=ss(.30f,.95f,sinf(p.y*TAU/.052f+4.5f*fbm3(p*6,2)))*ss(.55f,1.f,bend)*finger*fine(.035f),lines=ss(.05f,.0f,fabsf(fbm3(p*5.5f,3)))*fine(.03f);
                c=c*(1-.34f*crease)*(1-.13f*lines);
                const V n=norm(cross(b-a,e-a));
                for(const Nail& k:nails){
                    const V w=p-k.tip;if(dot(w,w)>.05f)continue;const float s=-dot(w,k.along),x=dot(w,k.side);
                    c=mix(c,V{.52f,.235f,.18f},.35f*ss(.16f,.02f,s));
                    if(fabsf(dot(n,k.up))<.25f||dot(w+k.along*s,k.up)<-.06f)continue;
                    const float r=sqrtf(sq(x/.060f)+sq(max(0.f,s-.055f)/.080f)),on=ss(1+px/.05f,1-px/.05f,r);
                    c=c*(1-.38f*ss(.30f,.05f,fabsf(r-1.05f))*(s>0?1.f:0.f));c=mix(c,s<.020f?V{.60f,.52f,.43f}:s>.105f?V{.60f,.40f,.33f}:V{.55f,.32f,.25f},.85f*on);shine=mix(shine,.55f,on);
                }
            }
        }else if(is==WOOL){                                            // knit in ribs, wet
            float x,y;
            if(flags[f]&ARM){const float s=p.x>0?1.f:-1.f;const V o={s*2.19f,3.37f,-.97f},go={s*.389f,-.886f,.248f},w=p-o,r=w-go*dot(w,go),e1=norm(cross(go,V{0,0,1})),e2=cross(go,e1);x=atan2f(dot(r,e1),dot(r,e2))*.46f;y=dot(w,go);}
            else{x=atan2f(p.x,p.z+.55f)*1.65f;y=p.y;}
            const float n=fbm3(p*2.4f,3),fu=fract(x/.062f+.25f*n)-.5f,st=fract(y/.050f+1.15f*fabsf(fu)+.2f*n)-.5f,loop=(1-4*fu*fu)*(1-2.4f*st*st);
            c=c*(1+.40f*fbm3(p*.9f,3)+.25f*n)*mix(1.f,.42f+.95f*loop,fine(.06f))*(1+.26f*fine(.30f)*cosf(TAU*x/.248f));shine=.03f;
        }else if(is==TROUSERS){
            const float n=fbm3(V{p.x*2.4f,p.y*.55f,p.z*2.4f},3),twill=fract((p.y+.8f*(p.x+p.z))/.026f);
            c=c*(1+.45f*n+.22f*fbm3(p*6,3))*(1+.22f*fine(.026f)*(twill<.5f?1.f:-1.f))*(1+.30f*ss(-3.9f,-4.5f,p.y)*ss(-5.1f,-4.5f,p.y)*ss(-.9f,-.2f,p.z));shine=.05f;
        }else if(is==BOOTS){                                           // laced boots: `x` along the foot, `z` across it
            const float dx=fabsf(p.x)-1.46f,dz=p.z+.78f,x=.226f*dx+.974f*dz,z=.974f*dx-.226f*dz,y=p.y,n=fbm3(p*1.6f,3),g=fbm3(p*9,3);
            c=V{.058f,.034f,.020f}*(1+.55f*n+.40f*fine(.10f)*g);shine=.34f;
            const float vamp=ss(.80f,.95f,x)*ss(1.50f,1.35f,x);c=c*(1-.45f*vamp*ss(.45f,1.f,sinf(x*TAU/.095f+4*fbm3(p*3,2)))*fine(.09f));                // where it bends as he walks
            const float cap=fabsf(x-1.52f+.35f*z*z);c=c*(1-.6f*ss(.022f+px,.008f,cap));if(fabsf(cap-.045f)<.009f+.3f*px&&fract(z/.045f)<.6f)c=mix(c,V{.17f,.13f,.08f},.7f*fine(.06f));
            if(x>.25f&&x<1.02f&&fabsf(z)<.26f){                        // the tongue, two rows of eyelets, and laces crossed over it
                const float gap=ss(.17f,.15f,fabsf(z)),d1=fabsf(fract((x+.55f*z)/.16f)-.5f)*.16f,d2=fabsf(fract((x-.55f*z)/.16f)-.5f)*.16f,eye=len(P{(fract(x/.16f+.5f)-.5f)*.16f,fabsf(z)-.195f});
                c=c*(1-.55f*gap);c=mix(c,V{.115f,.090f,.060f}*(1+.5f*g),gap*max(ss(.026f+.5f*px,.014f,d1),ss(.026f+.5f*px,.014f,d2)));c=mix(c,V{.26f,.18f,.08f},ss(.026f+.5f*px,.016f,eye)*fine(.09f));
            }
            if(y<-9.10f){c=y<-9.15f?V{.030f,.027f,.024f}*(1+.5f*g):mix(c,V{.16f,.12f,.07f},.6f*(fract(x/.05f)<.62f)*fine(.05f));if(y<-9.15f)shine=.06f;}   // the welt and the sole
            c=c*(1-.30f*ss(-8.95f,-9.2f,y));
        }
        return {c,shine};
    }
    V wristAt(Motion motion,float seconds)const{
        const auto t=transforms(motion,seconds)[wrist];return t.q.rotate(wristRest)+t.t;
    }
    // Between his eyes, and which way his face is: right, up and ahead, from his pelvis.
    struct Eyes {V at,right,up,ahead;};
    Eyes eyes(Motion motion,float seconds,Look look={})const{
        const auto h=transforms(motion,seconds,look)[head];
        return {h.q.rotate(BROW)+h.t,h.q.rotate({-1,0,0}),h.q.rotate({0,1,0}),h.q.rotate({0,0,1})};
    }
};
// The lens on the bone of his head, from his pelvis: the unrest of the bone, taken over a fifth of a second, and his
// eyes, which make up `keen` of the way from where his face is to what he looks at.
inline Rig::Eyes gaze(const Rig& rig,Motion motion,float seconds,Look look,float keen){
    Rig::Eyes l{};float all=0;const V to=norm(look.to);
    for(int k=-3;k<=3;k++){
        const float w=expf(-.5f*sq(k/1.6f));const auto e=rig.eyes(motion,max(0.f,seconds+.034f*k),look);
        l.at+=e.at*w;l.ahead+=norm(e.ahead*(1-keen)+to*keen)*w;l.right+=e.right*w;all+=w;
    }
    l.at=l.at/all;l.ahead=norm(l.ahead);l.up=norm(cross(l.right,l.ahead));l.right=cross(l.ahead,l.up);return l;
}
// A builder whose origin is that lens, looking along -Z, as the first shots have it.
inline void behind(Builder& b,const Rig::Eyes& l){
    auto view=[&](V p){return V{dot(p,l.right),dot(p,l.up),-dot(p,l.ahead)};};
    b.X=view({1,0,0});b.Y=view({0,1,0});b.Z=view({0,0,1});b.O=view(l.at)*-1;
}
inline const Rig& rig(){
    static const Rig r=[]{
        Rig v;
        if(!v.load("local-assets/jack.bin"))
            throw std::runtime_error("Missing or invalid Jack rig: run python3 assets/unpack.py");
        return v;
    }();return r;
}
}
