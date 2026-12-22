#pragma once
// Coordinates in the plate are measured in 1920 x 816 design units.
// All buffers carry linear RGB. Nothing clamps highlights before the print pass.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <utility>

using std::vector;
using std::min;
using std::max;
using std::abs;
constexpr float PI=3.141592653589793f, TAU=2*PI;
constexpr int WIDTH=1920, HEIGHT=816, FPS=24, COUNT=45*FPS;
constexpr float sq(float x){return x*x;}
inline float clamp(float x,float lo=0,float hi=1){return min(hi,max(lo,x));}
inline float smooth(float x){x=clamp(x);return x*x*(3-2*x);}
inline float ss(float a,float b,float x){return smooth((x-a)/(b-a));}
inline float bell(float x){return 1/(1+x*x);}
inline float fract(float x){return x-floorf(x);}
template<class T> inline T mix(T a,T b,float f){return a+(b-a)*f;}
inline uint32_t hash32(uint32_t x) {
    x^=x>>16; x*=0x7feb352dU; x^=x>>15; x*=0x846ca68bU;
    return x^(x>>16);
}
inline float rnd(uint32_t x){return float(hash32(x)>>8)*(1.0f/16777216);}
struct RNG {
    uint32_t seed;
    float operator()(float a=0,float b=1){return mix(a,b,rnd(++seed));}
};
struct P {
    float x=0,y=0;
    P operator+(P b)const{return{x+b.x,y+b.y};}
    P operator-(P b)const{return{x-b.x,y-b.y};}
    P operator*(float f)const{return{x*f,y*f};}
    P operator/(float f)const{return{x/f,y/f};}
};
inline float dot(P a,P b){return a.x*b.x+a.y*b.y;}
inline float len(P a){return sqrtf(dot(a,a));}
inline P rot(P p,float a){return {p.x*cosf(a)-p.y*sinf(a),p.y*cosf(a)+p.x*sinf(a)};}
struct V {
    float x=0,y=0,z=0;
    V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}
    V operator*(float f)const{return{x*f,y*f,z*f};}
    V operator*(V b)const{return{x*b.x,y*b.y,z*b.z};}
    V operator/(float f)const{return *this*(1/f);}
    V& operator+=(V b){return *this=*this+b;}
    V& operator*=(float f){return *this=*this*f;}
    P xy()const{return{x,y};}
};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V norm(V v){return v/sqrtf(dot(v,v)+1e-16f);}
inline float luma(V c){return dot(c,{.22f,.69f,.09f});}
inline V rgb(int c){return {sq(((c>>16)&255)/255.f),sq(((c>>8)&255)/255.f),sq((c&255)/255.f)};}
constexpr V white={1,1,1}, fire={1,.42f,.10f}, ice={.13f,.81f,1};
template<class T> T cubic(T a,T b,T c,T d,float t){
    float u=1-t; return a*(u*u*u)+b*(3*t*u*u)+c*(3*t*t*u)+d*(t*t*t);
}

// Smooth, periodic, immutable fields. One field for large weather systems,
// another for subpixel variation and detail. Shared read-only across workers.
struct Noise {
    static constexpr int N=1024;
    float tab[N*N], cloud[N*N];
    static int id(int x,int y){return (x&1023)+((y&1023)<<10);}
    static float at(const float *a,float x,float y,bool ease=false,int period=N){
        int i=int(floorf(x)),j=int(floorf(y));
        x-=i;y-=j;
        if(ease){x=x*x*(3-2*x);y=y*y*(3-2*y);}
        int m=period-1,i0=i&m,i1=(i+1)&m,j0=(j&m)*N,j1=((j+1)&m)*N;
        return mix(mix(a[i0+j0],a[i1+j0],x),mix(a[i0+j1],a[i1+j1],x),y);
    }
    float n(float x,float y)const{return at(tab,x,y,true);}
    float f(float x,float y)const{return at(cloud,x,y);}
    Noise(){
        for(int i=0;i<N*N;i++)tab[i]=rnd(7391+i)*2-1;
        for(int j=0;j<N;j++)for(int i=0;i<N;i++){
            float a=0,b=.55f;
            for(int k=8;k<=1024;k*=2,b*=.587f)
                a+=b*at(tab,i*(float(k)/N)+k*.375f,j*(float(k)/N)+k*.625f,true,k);
            cloud[id(i,j)]=a;
        }
    }
};
inline const Noise field;

struct Canvas {
    int w,h;
    float s,px;
    vector<V> img;
    explicit Canvas(int width):w(width),h(width*HEIGHT/WIDTH),s(width/float(WIDTH)),px(1/s),img(w*h){}
    V& pix(int x,int y){return img[y*w+x];}
    V sample(float x,float y)const{
        x=clamp(x*s-.5f,0,w-1.01f); y=clamp(y*s-.5f,0,h-1.01f);
        int i=int(x),j=int(y); float u=x-i,v=y-j;
        const V* a=&img[j*w+i];
        return mix(mix(a[0],a[1],u),mix(a[w],a[w+1],u),v);
    }
    template<class Func> void box(float x0,float y0,float x1,float y1,Func fn){
        int a=max(0,int(x0*s)),b=min(w,int(x1*s+1)),c=max(0,int(y0*s)),d=min(h,int(y1*s+1));
        for(int j=c;j<d;j++) for(int i=a;i<b;i++)fn(pix(i,j),(i+.5f)*px,(j+.5f)*px);
    }
    void line(P a,P b,float stroke,V ink,float alpha=1,bool add=false,float taper=1){
        a=a*s; b=b*s; P d=b-a; float inv=1/(dot(d,d)+1e-9f);
        float r=stroke*s*.5f, x0=min(a.x,b.x),x1=max(a.x,b.x);
        int c=max(0,int(min(a.y,b.y)-r-1)),e=min(h,int(max(a.y,b.y)+r+2));
        for(int j=c;j<e;j++){
            float lo=x0,hi=x1;
            if(abs(d.y)>1){
                float k=d.x/d.y,u=a.x+k*(j+.5f-a.y),m=(abs(k)+1)*(r+1);
                lo=max(lo,u-m); hi=min(hi,u+m);
            }
            for(int i=max(0,int(lo-r-1)),end=min(w,int(hi+r+2));i<end;i++){
                P v=P{i+.5f,j+.5f}-a;
                float t=clamp(dot(d,v)*inv),dist=len(v-d*t);
                float m=r*mix(1.f,taper,t);
                float q=alpha*min(clamp(m+.55f-dist),min(1.f,2*m));
                V& p=pix(i,j);
                if(add)p+=ink*q;else p=mix(p,ink,q);
            }
        }
    }
    void path(const vector<P>& pts,float stroke,V ink,float alpha=1,bool add=false){
        for(size_t i=1;i<pts.size();i++)line(pts[i-1],pts[i],stroke,ink,alpha,add);
    }
    void bez(P a,P b,P c,P d,float stroke,V ink,float alpha=1,bool add=false,float end=1,int seg=32){
        P prev=a;
        for(int k=1;k<=seg;k++){
            float t=float(k)/seg;
            P p=cubic(a,b,c,d,t);line(prev,p,stroke*mix(1.f,end,t),ink,alpha,add);prev=p;
        }
    }
    void disc(P o,float a,float b,V col,float alpha=1,bool add=false){
        if(a<.01f||b<.01f)return;
        float r=min(a,b)*s;
        box(o.x-a-px,o.y-b-px,o.x+a+px,o.y+b+px,[&](V& p,float x,float y){
            float d=sqrtf(sq((x-o.x)/a)+sq((y-o.y)/b));
            float q=alpha*clamp((1-d)*r+.5f)*min(1.f,2*r);
            if(add)p+=col*q;else p=mix(p,col,q);
        });
    }
    void glow(P o,float a,float b,V col){
        if(a<=0||b<=0)return;
        box(o.x-a,o.y-b,o.x+a,o.y+b,[&](V& p,float x,float y){
            float d=sq((x-o.x)/a)+sq((y-o.y)/b);
            if(d<1)p+=col*sq((1-d)/(1+5*d));
        });
    }
    // Convex and nonconvex fills, with fractional coverage on the x axis.
    void poly(const vector<P>& pts,V ink,float alpha=1){
        if(pts.size()<3)return;
        float top=h,bot=0;
        for(P p:pts){top=min(top,p.y*s);bot=max(bot,p.y*s);}
        vector<float> xs;xs.reserve(16);
        for(int j=max(0,int(top)); j<min(h,int(bot+1));j++){
            xs.clear();float y=(j+.5f)*px;P a=pts.back();
            for(P b:pts){
                if((a.y>y)!=(b.y>y))xs.push_back((a.x+(b.x-a.x)*(y-a.y)/(b.y-a.y))*s);
                a=b;
            }
            std::sort(xs.begin(),xs.end());
            for(size_t k=1;k<xs.size();k+=2){
                float l=max(0.f,xs[k-1]),r=min(float(w),xs[k]);
                for(int i=int(l);i<r;i++){
                    V& p=pix(i,j);p=mix(p,ink,alpha*(min(r,float(i+1))-max(l,float(i))));
                }
            }
        }
    }
};
