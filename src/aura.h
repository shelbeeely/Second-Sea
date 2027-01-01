#pragma once
#include "core.h"
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <sys/file.h>
#include <sys/mman.h>
#include <unistd.h>
// The light in the water of the city. Lamps, signs and windows light the water round them, and the houses throw shadows into it. At every
// place of a grid it is asked from all sides what light gets there, once, into build/cache/aura.bin. It stands in the world, the same for
// every camera. What is asked is the city as the lens sees it: what a wall shows is what it sends into the water.
struct Aura {
    static constexpr float CELL=28;static constexpr V LOW={-1600,-170,-1900};static constexpr int X=121,Y=31,Z=101,LOOKS=96;static constexpr uint32_t MADE=0x41550002;      // change it with anything that changes how bright the city is
    static constexpr V TAKES={1/260.f,1/1250.f,1/1100.f};              // how much the water takes on the way: red first, as the sea does, five times as fast as green
    struct Cell {float v[12];};                                       // for each colour the mean from all sides, and where it comes from
    vector<Cell> own;const Cell* cell=nullptr;
    static size_t at(int x,int y,int z){return (size_t(y)*Z+z)*X+x;}
    // A city that is built otherwise is lit otherwise.
    static uint32_t made();
    bool open(const std::string& path,uint32_t made){
        const int f=::open(path.c_str(),O_RDONLY);if(f<0)return false;const size_t want=8+size_t(X)*Y*Z*sizeof(Cell);uint32_t was=0;const off_t size=lseek(f,0,SEEK_END);
        if(size==off_t(want)&&pread(f,&was,4,0)==4&&was==made){void* p=mmap(nullptr,want,PROT_READ,MAP_SHARED,f,0);if(p!=MAP_FAILED)cell=(const Cell*)((const char*)p+8);}
        ::close(f);return cell;}
    explicit Aura(const std::string& cache){
        const std::string path=cache+"/aura.bin",part=path+"."+std::to_string(getpid());const uint32_t now=made();if(open(path,now))return;
        const int lock=::open((path+".lock").c_str(),O_CREAT|O_RDWR,0644);if(lock>=0)flock(lock,LOCK_EX);
        struct Done {int f;~Done(){if(f>=0)::close(f);}} done{lock};if(open(path,now))return;
        fprintf(stderr,"The light in the water, once: %s\n",path.c_str());gather();cell=own.data();
        {std::ofstream f(part,std::ios::binary);const uint32_t head[2]={now,0};f.write((const char*)head,8);f.write((const char*)own.data(),own.size()*sizeof(Cell));if(!f)return;}
        std::error_code failed;std::filesystem::rename(part,path,failed);
    }
    void gather();                                                    // lamplight.h
    // The light that the water at `p` throws to an eye that looks along `d`. It goes on rather than back.
    V operator()(V p,V d)const{return ask(p,d,3*.55f);}
    // What falls on a wall there that faces `n`, as a part of what a white one would give back.
    V falls(V p,V n)const{return ask(p,n,2);}
    V ask(V p,V d,float on)const{
        const V q=(p-LOW)/CELL;const float x=clamp(q.x,0,X-1.001f),y=clamp(q.y,0,Y-1.001f),z=clamp(q.z,0,Z-1.001f);const int a=int(x),b=int(y),c=int(z);const float u=x-a,v=y-b,w=z-c;
        alignas(32) float s[12]={};for(int k=0;k<8;k++){const float e=(k&1?u:1-u)*(k&2?v:1-v)*(k&4?w:1-w);const float* f=cell[at(a+(k&1),b+(k>>1&1),c+(k>>2))].v;for(int i=0;i<12;i++)s[i]+=e*f[i];}
        const auto one=[&](int i){return max(.15f*s[i],s[i]+on*(s[i+1]*d.x+s[i+2]*d.y+s[i+3]*d.z));};
        const V off=V{q.x-x,q.y-y,q.z-z}*CELL;return V{one(0),one(4),one(8)}*expf(-sqrtf(dot(off,off))/260);}
};
inline const Aura& aura(const std::string& cache){static const Aura a(cache);return a;}
