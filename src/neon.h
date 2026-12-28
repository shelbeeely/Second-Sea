#pragma once
#include "model.h"
#include <fstream>

// SSN1 is a local, little-endian cache. Keep source meshes out of the film bake.
namespace Neon {
constexpr uint32_t tag=65536, count=15;
struct Panel {
    uint32_t w=0,h=0;
    vector<std::array<float,15>> faces;
    vector<std::array<uint8_t,4>> pixels;
    V sample(P uv,float& mask)const{
        float x=fract(uv.x)*w-.5f,y=fract(uv.y)*h-.5f;
        int i=int(floorf(x)),j=int(floorf(y));
        V color{};mask=0;
        for(int v=0;v<2;++v)for(int u=0;u<2;++u){
            auto p=pixels[((j+v+h)%h)*w+(i+u+w)%w];
            float weight=(u?x-i:1-(x-i))*(v?y-j:1-(y-j));
            V rgb=V{float(p[0]),float(p[1]),float(p[2])}/255.f;
            color+=rgb*rgb*weight;mask+=p[3]*weight/255.f;
        }
        return color;
    }
};
struct Kit {
    Panel panels[count];
    bool read(const char* path){
        std::ifstream f(path,std::ios::binary);
        char magic[4];
        if(!f.read(magic,4)||memcmp(magic,"SSN1",4))return false;
        for(auto& p:panels){
            uint32_t n;
            if(!f.read((char*)&n,4)||!f.read((char*)&p.w,4)||!f.read((char*)&p.h,4)
                ||!n||n>50000||!p.w||!p.h||p.w>256||p.h>256)return false;
            p.faces.resize(n);p.pixels.resize(p.w*p.h);
            if(!f.read((char*)p.faces.data(),60*n)||!f.read((char*)p.pixels.data(),4*p.w*p.h))return false;
            for(auto& face:p.faces)for(float x:face)if(!std::isfinite(x)||abs(x)>128)return false;
        }
        return f.peek()==EOF;
    }
};
inline const Kit* kit(){
    static const Kit cache=[]{
        Kit k;
        const char* path=std::getenv("SECOND_SEA_NEON");
        if(path&&*path&&!k.read(path)){
            fprintf(stderr,"Invalid neon kit %s, using procedural signs\n",path);
            return Kit{};
        }
        return k;
    }();
    return cache.panels[0].faces.empty()?nullptr:&cache;
}
}
inline bool placeNeon(Builder b,unsigned index,float size,V origin={}){
    auto kit=Neon::kit();
    if(!kit||index>=Neon::count)return false;
    b.mat=NEON;b.id=Neon::tag+index;
    for(auto& f:kit->panels[index].faces){
        auto point=[&](int i){return origin+V{f[i],f[i+1],f[i+2]}*size;};
        V a=point(0),c=point(5),d=point(10);
        V normal=cross(c-a,d-a);
        if(dot(normal,normal)>1e-14f)b.tri(a,c,d,{f[3],f[4]},{f[8],f[9]},{f[13],f[14]});
    }
    return true;
}
