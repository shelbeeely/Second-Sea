#pragma once
#include "scan.h"
// Colour only. Lighting, specular and micro-normal response stay in the shader.
namespace Wardrobe {
struct Dye {
    static constexpr int size=1024;
    using Pixel=std::array<uint8_t,3>;
    vector<vector<Pixel>> level;
    static V decode(Pixel c){
        V d=V{float(c[0]),float(c[1]),float(c[2])}/255.f;
        return d*d;
    }
    static Pixel encode(V c){
        auto channel=[](float a){return uint8_t(255*sqrtf(clamp(a))+.5f);};
        return {channel(c.x),channel(c.y),channel(c.z)};
    }
    void build(const std::array<uint8_t,64*64*3>& small,Scan::Id scan,const std::string& file){
        level.clear();level.emplace_back(size*size);
        std::ifstream in(file,std::ios::binary);
        if(in){
            if(!in.read((char*)level[0].data(),size*size*3)||in.peek()!=EOF)
                throw std::runtime_error("Expected 1024 square RGB8 artwork in "+file);
        }else{
            const auto& cloth=Scan::tile(scan);
            auto at=[&](int i,int j){
                const auto* p=small.data()+3*((i&63)+64*(j&63));
                return V{float(p[0]),float(p[1]),float(p[2])}/255.f;
            };
            // Monotone cubic reconstruction keeps dark and bright seams bounded.
            auto cubic=[](V a,V b,V c,V d,float t){
                V v=b+((c-a)+((a*2-b*5+c*4-d)+(b*3-a-c*3+d)*t)*t)*(.5f*t);
                auto bound=[](float x,float y,float z){return clamp(x,min(y,z),max(y,z));};
                return V{bound(v.x,b.x,c.x),bound(v.y,b.y,c.y),bound(v.z,b.z,c.z)};
            };
            #pragma omp parallel for schedule(static)
            for(int y=0;y<size;y++)for(int x=0;x<size;x++){
                float u=(x+.5f)/size,v=(y+.5f)/size;
                float a=u*64-.5f,b=v*64-.5f;
                int i=int(floorf(a)),j=int(floorf(b));
                auto row=[&](int k){return cubic(at(i-1,k),at(i,k),at(i+1,k),at(i+2,k),a-i);};
                V dye=cubic(row(j-1),row(j),row(j+1),row(j+2),b-j);
                // Preserve the garment palette. Resolve the grain at two scales
                // using the full photographed bolt and a finer filtered repeat.
                float yarn=cloth.at(0,u,v).tone-cloth.mean;
                float nap=cloth.at(2,u*4,v*4).tone-cloth.mean;
                float mottling=Noise::n(u*112,v*112);
                float finish=clamp(1+.52f*yarn+.35f*nap+.09f*mottling,.65f,1.4f);
                level[0][y*size+x]=encode(dye*dye*finish);
            }
        }
        for(int n=size/2;n;n/=2){
            level.emplace_back(n*n);
            const auto& src=level[level.size()-2];
            for(int j=0;j<n;j++)for(int i=0;i<n;i++){
                int a=4*j*n+2*i;
                level.back()[j*n+i]=encode((decode(src[a])+decode(src[a+1])+
                    decode(src[a+2*n])+decode(src[a+2*n+1]))*.25f);
            }
        }
    }
    V sample(P uv,float span)const{
        float lod=clamp(log2f(max(1.f,span*size)),0.f,float(level.size()-1));
        auto read=[&](int k){
            int n=size>>k;
            float x=uv.x*n-.5f,y=uv.y*n-.5f;
            int i=int(floorf(x)),j=int(floorf(y));
            auto get=[&](int a,int b){return decode(level[k][(a&(n-1))+n*(b&(n-1))]);};
            return mix(mix(get(i,j),get(i+1,j),x-i),mix(get(i,j+1),get(i+1,j+1),x-i),y-j);
        };
        int k=min(int(lod),int(level.size())-2);
        return mix(read(k),read(k+1),lod-k);
    }
};
}
