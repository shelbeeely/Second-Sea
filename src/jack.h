#pragma once
#include "model.h"

namespace Jack {
// SSJ3 is one hip-relative rig with three 120 Hz motion clips. The shot owns the
// character's path, not the cache. Both exterior lenses draw this same pose.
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
enum class Motion { Recovery, Travel, Surface };
enum class View { Body, Arms, LeftArm };
struct Rig {
    static constexpr unsigned count=7116, triangles=12576, joints=69, recoverySamples=769, travelSamples=841, surfaceSamples=721, rate=120;
    struct Vertex {int16_t p[3];uint16_t w[5];uint8_t joint[5],pad;};
    struct Key {int16_t q[4],t[3];};
    using Face=std::array<uint16_t,3>;
    unsigned head=0,wrist=0;
    V wristRest;
    vector<Face> faces;
    vector<uint8_t> flags;
    vector<Vertex> vertices;
    vector<Key> keys;
    bool valid=false;
    static_assert(sizeof(Vertex)==22&&sizeof(Key)==14&&sizeof(Face)==6);
    bool load(const char* path){
        valid=false;
        if(!path||!*path)return false;
        std::ifstream f(path,std::ios::binary);
        uint32_t h[8];
        if(!f.read((char*)h,sizeof h)||memcmp(h,"SSJ3",4)||h[1]!=count||
           h[2]!=triangles||h[3]!=recoverySamples||h[4]!=rate||h[5]!=joints||h[6]>=joints||h[7]>=joints)return false;
        head=h[6];wrist=h[7];faces.resize(triangles);flags.resize(triangles);vertices.resize(count);keys.resize(joints*(recoverySamples+travelSamples+surfaceSamples));
        int16_t wp[3];
        if(!f.read((char*)faces.data(),6*triangles)||!f.read((char*)flags.data(),triangles)||
           !f.read((char*)vertices.data(),22*count)||!f.read((char*)wp,sizeof wp)||!f.read((char*)keys.data(),14*keys.size())||f.peek()!=EOF)return false;
        wristRest={wp[0]*.001f,wp[1]*.001f,wp[2]*.001f};
        for(unsigned i=0;i<triangles;i++){
            if(flags[i]>7||(flags[i]&4&&!(flags[i]&1)))return false;
            for(auto j:faces[i])if(j>=count)return false;
        }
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
    // Fit the original 6.4 s action into the existing six-second opening. No
    // clock or trajectory changes, and native 24/60/120 Hz all use this sampler.
    std::array<Transform,joints> transforms(Motion motion,float seconds)const{
        if(!valid||!std::isfinite(seconds))throw std::runtime_error("Invalid Jack rig or pose time");
        const unsigned samples=motion==Motion::Recovery?recoverySamples:motion==Motion::Travel?travelSamples:surfaceSamples;
        const unsigned offset=motion==Motion::Recovery?0:recoverySamples+(motion==Motion::Surface?travelSamples:0);
        const float f=clamp(seconds/(motion==Motion::Travel?7.f:6.f))*float(samples-1);
        const unsigned k=min(samples-2,unsigned(f));const float u=f-k;
        std::array<Transform,joints> result;
        for(unsigned j=0;j<joints;j++){
            const auto& a=keys[(offset+k)*joints+j];const auto& b=keys[(offset+k+1)*joints+j];
            Q qa=quat(a),qb=quat(b);if(qa.inner(qb)<0)qb=qb*-1;
            result[j]={(qa*(1-u)+qb*u).unit(),mix(trans(a),trans(b),u)};
        }
        return result;
    }
    vector<V> positions(const std::array<Transform,joints>& tr)const{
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
            const V p={v.p[0]*.001f,v.p[1]*.001f,v.p[2]*.001f};
            pos[i]=real.rotate(p)+(dual*real.conj()).v*2;
        }
        return pos;
    }
    void draw(Builder& b,Motion motion,float seconds,View view=View::Body)const{
        if(!valid||!std::isfinite(seconds))throw std::runtime_error("Invalid Jack rig or pose time");
        const auto tr=transforms(motion,seconds);const auto pos=positions(tr);vector<V> n(count);
        for(auto [i,j,k]:faces){V d=cross(pos[j]-pos[i],pos[k]-pos[i]);for(auto a:{i,j,k})n[a]+=d;}
        for(auto& v:n)v=dot(v,v)>1e-18f?norm(v):V{0,1,0};
        for(unsigned f=0;f<triangles;f++){
            if(view==View::Arms&&!(flags[f]&1))continue;
            if(view==View::LeftArm&&!(flags[f]&4))continue;
            auto [i,j,k]=faces[f];b.mat=flags[f]&2?SKIN:STONE;
            b.smoothTri(pos[i],pos[j],pos[k],n[i],n[j],n[k]);
        }
    }
    V wristAt(Motion motion,float seconds)const{
        const auto t=transforms(motion,seconds)[wrist];return t.q.rotate(wristRest)+t.t;
    }
    void eye(Builder& b,Motion motion,float seconds)const{
        // From the head in the same pose, and he watches his own hands: they work low and wide of him, where a level gaze never
        // meets them. His head tilts with them when one is high and the other low, and the eye sits back by `BACK`, or they
        // would fall off both sides of the picture.
        constexpr float BACK=3.4f,LIFT=.21f,TILT=.75f;
        const auto tr=transforms(motion,seconds);const auto pos=positions(tr);const auto& h=tr[head];V hand[2];int skin[2]={};
        for(unsigned f=0;f<triangles;f++)if((flags[f]&3)==3){const int i=faces[f][0],k=(flags[f]&4)?0:1;hand[k]+=pos[i];skin[k]++;}
        for(int k=0;k<2;k++)hand[k]=hand[k]*(1.f/max(1,skin[k]));
        const V brow=h.q.rotate({0,7.55f,1.1f})+h.t,side=h.q.rotate({-1,0,0}),span=hand[0]-hand[1];
        const V tilt=norm(mix(side,norm(dot(span,side)<0?span*-1:span),TILT));
        // Halfway between the two as the eye has them, for one is often much nearer.
        const V back=brow-norm((hand[0]+hand[1])*.5f-brow)*BACK,reach=norm(norm(hand[0]-back)+norm(hand[1]-back));
        const V forward=norm(reach+norm(cross(tilt,reach))*LIFT),eye=brow-forward*BACK,right=norm(tilt-forward*dot(tilt,forward));
        const V up=norm(cross(right,forward));
        auto view=[&](V p){return V{dot(p,right),dot(p,up),-dot(p,forward)};};
        b.X=view({1,0,0});b.Y=view({0,1,0});b.Z=view({0,0,1});b.O=view(eye)*-1;
    }
};
inline const Rig& rig(){
    static const Rig r=[]{
        Rig v;
        if(!v.load("local-assets/jack.bin"))
            throw std::runtime_error("Missing or invalid Jack rig: run python3 assets/unpack.py");
        return v;
    }();return r;
}
}
