#pragma once
#include "model.h"

// Five equally spaced curl poses, in decimetres relative to the wrist.
namespace Reach {
struct Kit {
    struct Vertex {V p,n;};
    using Face=std::array<uint32_t,3>;
    vector<Face> faces;
    vector<Vertex> poses;
    uint32_t count=0;
    bool load(const char* file){
        std::ifstream f(file,std::ios::binary);
        char magic[4];uint32_t size;
        if(!f.read(magic,4)||memcmp(magic,"SSH1",4)||!f.read((char*)&count,4)
          ||!f.read((char*)&size,4)||!count||count>50000||!size||size>100000)return false;
        faces.resize(size);poses.resize(5*count);
        static_assert(sizeof(Vertex)==24 && sizeof(Face)==12);
        if(!f.read((char*)faces.data(),size*12)||!f.read((char*)poses.data(),count*120)||f.peek()!=EOF)return false;
        for(auto& face:faces)for(auto index:face)if(index>=count)return false;
        for(auto& v:poses)if(!(dot(v.p,v.p)<16 && abs(dot(v.n,v.n)-1)<.01f))return false;
        return true;
    }
};
inline bool attach(Builder b,V wrist,V side,V along,V back,float curl){
    static const Kit kit=[]{
        Kit k;
        const char* file=std::getenv("SECOND_SEA_HAND");
        if(file&&*file&&!k.load(file)){
            fprintf(stderr,"Invalid hand cache, using procedural hands\n");
            return Kit{};
        }
        return k;
    }();
    if(kit.faces.empty())return false;
    float u=4*clamp(curl);
    unsigned step=min(3u,unsigned(u));
    auto rotate=[&](V v){return side*v.x+along*v.y+back*v.z;};
    vector<Kit::Vertex> verts(kit.count);
    for(unsigned i=0;i<kit.count;i++){
        auto a=kit.poses[step*kit.count+i],c=kit.poses[(step+1)*kit.count+i];
        verts[i]={wrist+rotate(mix(a.p,c.p,u-step)),norm(rotate(mix(a.n,c.n,u-step)))};
    }
    b.mat=SKIN;
    // Reflection swaps winding. Preserve outward normals for either hand.
    bool flip=dot(cross(side,along),back)>0;
    for(auto face:kit.faces){
        if(flip)std::swap(face[1],face[2]);
        auto &a=verts[face[0]],&c=verts[face[1]],&d=verts[face[2]];
        b.smoothTri(a.p,c.p,d.p,a.n,c.n,d.n);
    }
    return true;
}
}
