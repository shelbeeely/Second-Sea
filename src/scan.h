#pragma once
#include "core.h"
#include <cstring>
#include <fstream>
// Real cloth and leather, photographed: director/fabric_scans.py packs them, a quarter of a millimetre to the texel. A scan
// says how light a thread is among its neighbours, which way its surface leans, and, from far off, how rough that makes it.
namespace Scan {
enum Id {HERRINGBONE,FELTED,GABARDINE,JERSEY,KNITTED,TERRYCLOTH,POPLIN,CREPE,DENIMS,CHAMBRAY,CHECKS,CORDUROY,HIDE,CALF,COUNT};   // the order of SCANS there
struct Thread {float tone=.5f,light=1,x=0,y=0,spread=0;};               // 0 the darkest to 1 the lightest; as a share of the mean; the lean across and down; how much the leaning differs in there
struct Tile {
    float wide=1,tall=1,low=1,high=1,mean=.5f,steep=0,rough=.7f;int n=0;
    struct Level {int n;vector<uint8_t> t;vector<int8_t> x,y;vector<uint8_t> s;};vector<Level> level;
    Thread at(int k,float u,float v)const{
        const Level& l=level[k];const float a=u*l.n-.5f,b=v*l.n-.5f,i0=floorf(a),j0=floorf(b),f=a-i0,g=b-j0;float o[4]={};
        for(int c=0;c<4;c++){
            const int i=(int(i0)+(c&1))&(l.n-1),j=(int(j0)+(c>>1))&(l.n-1);const size_t q=size_t(j)*l.n+i;const float w=(c&1?f:1-f)*(c>>1?g:1-g);
            o[0]+=w*l.t[q];o[1]+=w*l.x[q];o[2]+=w*l.y[q];o[3]+=w*l.s[q];}
        Thread r;r.tone=o[0]/255;r.x=o[1]*steep/127;r.y=o[2]*steep/127;r.spread=o[3]/255*steep*steep;return r;
    }
    // `q` in decimetres of cloth, `px` how much of it a pixel covers.
    Thread operator()(P q,float px)const{
        float u=q.x/wide,v=q.y/tall;u-=floorf(u);v-=floorf(v);
        const float k=clamp(log2f(max(px*n/wide,1.f)),0.f,float(level.size()-1));const int i=min(int(k),int(level.size())-2);const float f=k-i;
        const Thread a=at(i,u,v),b=at(i+1,u,v);Thread r;r.tone=mix(a.tone,b.tone,f);r.x=mix(a.x,b.x,f);r.y=mix(a.y,b.y,f);r.spread=mix(a.spread,b.spread,f);r.light=low+(high-low)*r.tone;return r;
    }
};
inline vector<Tile> load(const char* path="local-assets/cloth.bin"){
    const auto stop=[]{throw std::runtime_error("Missing or invalid cloth: run python3 assets/unpack.py --wardrobe");};
    std::ifstream f(path,std::ios::binary);char id[4];uint32_t head[2]={};
    if(!f.read(id,4)||memcmp(id,"SST1",4)||!f.read((char*)head,8)||head[0]!=COUNT||head[1]!=1024)stop();
    const int N=int(head[1]),B=N/8;const size_t blocks=size_t(B)*B,total=size_t(COUNT)*3*blocks*64;
    vector<Tile> o(COUNT);vector<std::array<float,2>> coarse(COUNT);
    for(int i=0;i<COUNT;i++){char name[12];float v[9];if(!f.read(name,12)||!f.read((char*)v,sizeof v))stop();for(float x:v)if(!std::isfinite(x)||x<0)stop();
        Tile& t=o[i];t.n=N;t.wide=v[0];t.tall=v[1];t.low=v[2];t.high=v[3];t.mean=v[4];t.steep=v[5];t.rough=v[6];coarse[i]={v[7],v[8]};if(t.wide<=0||t.tall<=0)stop();}
    vector<uint8_t> low(total),high(total);if(!f.read((char*)low.data(),total)||!f.read((char*)high.data(),total)||f.peek()!=EOF)stop();
    float wave[8][8];for(int k=0;k<8;k++)for(int x=0;x<8;x++)wave[k][x]=(k?.5f:sqrtf(.125f))*cosf(3.14159265f*(2*x+1)*k/16);
    #pragma omp parallel for schedule(dynamic)
    for(int i=0;i<COUNT;i++){
        Tile& t=o[i];auto& l=t.level.emplace_back();l.n=N;l.t.resize(size_t(N)*N);l.x.resize(l.t.size());l.y.resize(l.t.size());l.s.assign(l.t.size(),0);
        for(int plane=0;plane<3;plane++)for(size_t b=0;b<blocks;b++){
            float c[8][8],h[8][8];bool any[8]={};
            for(int r=0;r<8;r++)for(int k=0;k<8;k++){const size_t at=((size_t(r)*8+k)*COUNT*3+size_t(i)*3+plane)*blocks+b;const int v=int16_t(low[at]|high[at]<<8);c[r][k]=v*coarse[i][plane>0]*(5+1.6f*(r+k));any[r]|=v!=0;}   // STEP
            for(int r=0;r<8;r++)for(int x=0;x<8;x++){float s=0;if(any[r])for(int k=0;k<8;k++)s+=c[r][k]*wave[k][x];h[r][x]=s;}
            const int by=int(b/B)*8,bx=int(b%B)*8;
            for(int y=0;y<8;y++)for(int x=0;x<8;x++){float s=0;for(int r=0;r<8;r++)s+=h[r][x]*wave[r][y];const size_t q=size_t(by+y)*N+bx+x;
                if(plane==0)l.t[q]=uint8_t(clamp(s+128.5f,0,255));else (plane==1?l.x:l.y)[q]=int8_t(std::clamp(int(lroundf(s)),-127,127));}}
        while(t.level.back().n>1){
            const auto a=t.level.back();Tile::Level b;b.n=a.n/2;const size_t m=size_t(b.n)*b.n;b.t.resize(m);b.x.resize(m);b.y.resize(m);b.s.resize(m);
            for(int y=0;y<b.n;y++)for(int x=0;x<b.n;x++){
                float s[4]={},two=0;for(int c=0;c<4;c++){const size_t q=size_t(2*y+(c>>1))*a.n+2*x+(c&1);const float ax=a.x[q]/127.f,ay=a.y[q]/127.f;s[0]+=a.t[q]/4.f;s[1]+=ax/4;s[2]+=ay/4;s[3]+=a.s[q]/1020.f;two+=(ax*ax+ay*ay)/4;}
                const size_t q=size_t(y)*b.n+x;b.t[q]=uint8_t(s[0]+.5f);b.x[q]=int8_t(lroundf(s[1]*127));b.y[q]=int8_t(lroundf(s[2]*127));b.s[q]=uint8_t(clamp((s[3]+two-s[1]*s[1]-s[2]*s[2])*255+.5f,0,255));}
            t.level.push_back(std::move(b));}
    }
    return o;
}
inline const Tile& tile(int id){static const vector<Tile> all=load();return all[id];}
}
