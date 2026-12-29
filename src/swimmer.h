#pragma once
#include "model.h"
#include "recovery_v4.h"

namespace JackSwim {
// SSJ1 stores little-endian triangle indices and 10 Hz hip-relative poses.
struct Clip {
    static constexpr unsigned count=7116;
    vector<std::array<uint16_t,3>> faces;
    vector<int16_t> samples;
    Clip(){
        auto path=std::getenv("SECOND_SEA_SWIMMER");
        std::ifstream f(path?path:"local-assets/swimmer.bin",std::ios::binary);
        uint32_t h[4];
        if(!f.read((char*)h,sizeof h)||memcmp(h,"SSJ1",4)||h[1]!=count||h[2]!=12576||h[3]!=61)return;
        faces.resize(h[2]);
        if(!f.read((char*)faces.data(),6*faces.size()))return;
        for(auto face:faces)for(auto i:face)if(i>=count)return;
        samples.resize(count*3*61);
        if(!f.read((char*)samples.data(),2*samples.size())||f.peek()!=EOF)samples.clear();
    }
};
inline bool draw(Builder& b,float seconds){
    static const Clip clip;
    if(clip.samples.empty())return false;
    float frame=std::clamp(seconds*10,0.f,60.f);
    unsigned k=std::min(59u,unsigned(frame));
    auto p=clip.samples.data()+3*k*Clip::count;
    auto at=[&](unsigned j){return (p[j]+(frame-k)*(p[j+3*Clip::count]-p[j]))*.0005f;};
    vector<V> pos(Clip::count),n(Clip::count,V{0,0,0});
    for(unsigned i=0;i<Clip::count;i++)pos[i]={at(3*i),at(3*i+1),at(3*i+2)};
    for(auto [i,j,l]:clip.faces){
        V v=cross(pos[j]-pos[i],pos[l]-pos[i]);
        for(auto a:{i,j,l})n[a]=n[a]+v;
    }
    for(auto& v:n)v=dot(v,v)>1e-18f?norm(v):V{0,1,0};
    for(auto [i,j,l]:clip.faces){
        b.mat=i>=4809?SKIN:STONE;
        b.smoothTri(pos[i],pos[j],pos[l],n[i],n[j],n[l]);
    }
    return true;
}
inline bool recovery(Builder& b,float seconds){
    return RecoveryV4::clip().draw(b,seconds)||draw(b,seconds);
}
inline bool recoveryArms(Builder& b,float seconds){
    return RecoveryV4::clip().draw(b,seconds,true);
}
}
