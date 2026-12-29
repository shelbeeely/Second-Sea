#pragma once
#include "model.h"

namespace Jack {
// SSJ4 is one hip-relative rig with four 120 Hz motion clips and the give of his clothes. The shot owns the
// character's path, not the cache. Every lens draws this same pose: director/act_jack.py and dress_jack.py.
struct Q {
    float w=0;V v={};
    Q operator+(Q b)const{return {w+b.w,v+b.v};}
    Q operator*(float k)const{return {w*k,v*k};}
    Q operator*(Q b)const{return {w*b.w-dot(v,b.v),v*b.w+b.v*w+cross(v,b.v)};}
    Q conj()const{return {w,v*-1};}
    float inner(Q b)const{return w*b.w+dot(v,b.v);}
    Q unit()const{return *this*(1/sqrtf(inner(*this)));}
    V rotate(V p)const{const V t=cross(v,p)*2;return p+t*w+cross(v,t);}
};
struct Transform {Q q;V t;};
struct Dual {Q q,d;};
enum class Motion { Recovery, Surface, Travel, Stand };
// Own: what he sees of himself, all of it but his head and neck.
enum class View { Body, Own };
// Where he looks, from his pelvis, and how much of his head's own unrest that takes out.
struct Look {V to;float hold=0;};
struct Rig {
    static constexpr unsigned count=7116, triangles=12576, joints=69, rate=120, clothRate=30, clips=4, header=14;
    enum Flag {ARM=1,SKINNED=2,LEFT=4,HEAD=8};
    struct Vertex {int16_t p[3];uint16_t w[5];uint8_t joint[5],pad;};
    struct Key {int16_t q[4],t[3];};
    using Face=std::array<uint16_t,3>;
    unsigned head=0,wrist=0,samples[clips]={},worn=0,shapes=0;
    V wristRest;
    vector<Face> faces;
    vector<uint8_t> flags;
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
        if(!f.read((char*)h,sizeof h)||memcmp(h,"SSJ4",4)||h[1]!=count||h[2]!=triangles||h[7]!=rate||h[8]!=joints||h[9]>=joints||h[10]>=joints||
           h[11]<1000||h[11]>count||h[12]<1||h[12]>256||h[13]!=clothRate)return false;
        size_t all=0,fold=0;
        for(unsigned k=0;k<clips;k++){samples[k]=h[3+k];if(samples[k]<2||samples[k]>4000)return false;all+=samples[k];fold+=folds(samples[k]);}
        head=h[9];wrist=h[10];worn=h[11];shapes=h[12];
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
        for(auto& v:vertices){
            unsigned sum=0;for(int i=0;i<5;i++){if(v.joint[i]>=joints)return false;sum+=v.w[i];}
            if(sum!=65535)return false;
        }
        for(auto& k:keys){
            Q q=quat(k);float n=q.inner(q);if(!(n>.999f&&n<1.001f))return false;
        }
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
        const auto pos=positions(motion,seconds,look);vector<V> n(count);
        for(auto [i,j,k]:faces){V d=cross(pos[j]-pos[i],pos[k]-pos[i]);for(auto a:{i,j,k})n[a]+=d;}
        for(auto& v:n)v=dot(v,v)>1e-18f?norm(v):V{0,1,0};
        for(unsigned f=0;f<triangles;f++){
            if(view==View::Own&&flags[f]&HEAD)continue;
            auto [i,j,k]=faces[f];b.mat=flags[f]&SKINNED?SKIN:STONE;
            b.smoothTri(pos[i],pos[j],pos[k],n[i],n[j],n[k]);
        }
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
