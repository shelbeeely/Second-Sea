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
#include <optional>

using std::vector;
using std::min;
using std::max;
using std::abs;
constexpr float PI=3.141592653589793f, TAU=2*PI;
constexpr int WIDTH=1920, HEIGHT=816, FPS=24;
// How long the bathysphere is given on its way down, in seconds. Whole bars of
// the score, so a multiple of 1.5. Everything after it keeps its own clock.
constexpr int RIDE=21, COUNT=1044+RIDE*FPS;
// The clock the story is timed by runs in the order the scenes were made in. The film takes
// them in another: `EDIT` says from which frame of the clock each piece runs, and for how long.
// It is the story at its own pace. The delivered film dwells on the way (shots/arrival.json), and
// `Cut::now` is the time that really passes there: the sea never runs slower than the sea does.
// All pieces are whole bars of the score. `Cut` and all that is built on it take frames of the
// clock; only what is asked for by the user, and what is told to them, counts frames of the film.
struct Piece {int from,count;};
constexpr int WIDE=720;                         // the storm sea and the descent are one take, from here on
// The lamp is where that take opens. Its strikes and its notes keep the clock they were written on, but the sea,
// the weather and the camera run straight on from it into the wide shot: there it is this many frames later.
constexpr int CALL=144, OPENS=WIDE-108-CALL;
constexpr Piece EDIT[]={{540,144},{252,108},{CALL,108},{WIDE,COUNT-WIDE}};     // Jack above the city, the wreck where he comes up, the wide storm, and the rest
constexpr int frames(){int n=0;for(const Piece& p:EDIT)n+=p.count;return n;}
constexpr int FRAMES=frames();
constexpr int onClock(int frame){for(const Piece& p:EDIT){if(frame<p.count)return p.from+frame;frame-=p.count;}return COUNT;}
// Resolve the edit before adding the fractional time, so cuts never blend.
inline float sampleClock(double frame){
    const int base=int(frame);
    return onClock(base)+float(frame-base);
}
constexpr float sq(float x){return x*x;}
inline float clamp(float x,float lo=0,float hi=1){return min(hi,max(lo,x));}
inline float smooth(float x){x=clamp(x);return x*x*(3-2*x);}
inline float ss(float a,float b,float x){return smooth((x-a)/(b-a));}
// The integral of a smooth step from a to b, and of one from there on.
inline float ramp(float a,float b,float t){const float x=clamp((t-a)/(b-a));return (b-a)*x*x*x*(1-.5f*x)+max(0.f,t-b);}
inline float bell(float x){return 1/(1+x*x);}
inline float fract(float x){return x-floorf(x);}
template<class T> inline T mix(T a,T b,float f){return a+(b-a)*f;}
inline uint32_t hash32(uint32_t x) {
    x^=x>>16; x*=0x7feb352dU; x^=x>>15; x*=0x846ca68bU;
    return x^(x>>16);
}
inline float rnd(uint32_t x){return float(hash32(x)>>8)*(1.0f/16777216);}
// Eight lanes at a time, in plain GCC vector types. Each lane performs the
// scalar operations in the scalar order, so results match bit for bit whether
// the compiler targets AVX2, SSE2 or NEON.
#pragma GCC diagnostic ignored "-Wpsabi"
#define LANES inline __attribute__((always_inline))
#define LANES_FN __attribute__((always_inline))
typedef float F8 __attribute__((vector_size(32)));
typedef int32_t I8 __attribute__((vector_size(32)));
typedef uint32_t U8 __attribute__((vector_size(32)));
typedef float F4 __attribute__((vector_size(16)));
typedef uint32_t U4 __attribute__((vector_size(16)));
LANES F8 all8(float x){return F8{x,x,x,x,x,x,x,x};}
#ifdef __AVX__
LANES F8 lo8(F8 a,F8 b){return __builtin_ia32_minps256(a,b);}
LANES F8 hi8(F8 a,F8 b){return __builtin_ia32_maxps256(a,b);}
LANES int bits8(I8 m){return __builtin_ia32_movmskps256((F8)m);}
#else
LANES F8 lo8(F8 a,F8 b){return a<b?a:b;}
LANES F8 hi8(F8 a,F8 b){return a>b?a:b;}
LANES int bits8(I8 m){int r=0;for(int k=0;k<8;k++)r|=(m[k]&1)<<k;return r;}
#endif
LANES I8 floor8(F8 x){I8 i=__builtin_convertvector(x,I8);return i+(I8)(__builtin_convertvector(i,F8)>x);}
LANES F8 mix8(F8 a,F8 b,F8 f){return a+(b-a)*f;}
template<class U> LANES U hashLanes(U x){
    x^=x>>16; x*=0x7feb352dU; x^=x>>15; x*=0x846ca68bU;
    return x^(x>>16);
}

// expf on eight lanes: the table, polynomial and rounding of the C library's own
// routine, so that swapping one for the other does not move a pixel.
struct Exp {
    typedef double D4 __attribute__((vector_size(32)));
    typedef int64_t L4 __attribute__((vector_size(32)));
    int64_t bits[32];
    Exp(){
        for(int i=0;i<32;i++){double v=double(exp2l(i/32.L));memcpy(&bits[i],&v,8);bits[i]-=int64_t(i)<<47;}
    }
    LANES F4 half(F4 x)const{
        const D4 z=0x1.71547652b82fep+0*32*__builtin_convertvector(x,D4);
        D4 k=z+0x1.8p+52;const L4 n=(L4)k;k-=0x1.8p+52;
        const D4 r=z-k,s=(D4)(L4{bits[n[0]&31],bits[n[1]&31],bits[n[2]&31],bits[n[3]&31]}+(n<<47));
        const D4 a=0x1.c6af84b912394p-5/32/32/32*r+0x1.ebfce50fac4f3p-3/32/32,b=0x1.62e42ff0c52d6p-1/32*r+1;
        return __builtin_convertvector((a*(r*r)+b)*s,F4);
    }
    template<int M=8> LANES F8 of(F8 x)const{                         // the first M lanes
        // Below -103 the result underflows to zero either way.
        const F8 q=hi8(x,all8(-104.f));
        const F4 a=half(F4{q[0],q[1],q[2],q[3]}),b=M>4?half(F4{q[4],q[5],q[6],q[7]}):F4{};
        const F8 e={a[0],a[1],a[2],a[3],b[0],b[1],b[2],b[3]};
        return (F8)((I8)e&(I8)(x>=-0x1.9fe368p6f));
    }
    LANES F8 operator()(F8 x)const{return of(x);}
};
inline const Exp exp8;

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
inline float apart(V a,V b){return sqrtf(dot(a-b,a-b));}
inline V norm(V v){return v/sqrtf(dot(v,v)+1e-16f);}
// A turn.
struct Quat {
    float w=0;V v={};
    Quat operator+(Quat b)const{return {w+b.w,v+b.v};}
    Quat operator*(float k)const{return {w*k,v*k};}
    Quat operator*(Quat b)const{return {w*b.w-dot(v,b.v),v*b.w+b.v*w+cross(v,b.v)};}
    Quat conj()const{return {w,v*-1};}
    float inner(Quat b)const{return w*b.w+dot(v,b.v);}
    Quat unit()const{return *this*(1/sqrtf(inner(*this)));}
    V rotate(V p)const{const V t=cross(v,p)*2;return p+t*w+cross(v,t);}
};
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
    float cloud[N*N];
    static int id(int x,int y){return (x&1023)+((y&1023)<<10);}
    static float at(const float *a,float x,float y,bool ease=false,int period=N){
        int i=int(floorf(x)),j=int(floorf(y));
        x-=i;y-=j;
        if(ease){x=x*x*(3-2*x);y=y*y*(3-2*y);}
        int m=period-1,i0=i&m,i1=(i+1)&m,j0=(j&m)*N,j1=((j+1)&m)*N;
        return mix(mix(a[i0+j0],a[i1+j0],x),mix(a[i0+j1],a[i1+j1],x),y);
    }
    // The fine lattice is a hash of its own index. Computing a corner is much
    // cheaper than fetching it from four megabytes in random order.
    static constexpr uint32_t SEED=7391;
    static float n(float x,float y){
        int i=int(floorf(x)),j=int(floorf(y));
        x-=i;y-=j;x=x*x*(3-2*x);y=y*y*(3-2*y);
        uint32_t i0=i&1023,i1=(i+1)&1023,j0=(j&1023)*N+SEED,j1=((j+1)&1023)*N+SEED;
        U4 h=hashLanes(U4{i0+j0,i1+j0,i0+j1,i1+j1})>>8;
        F4 a=__builtin_convertvector(h,F4)*(1.0f/16777216)*2-1;
        return mix(mix(a[0],a[1],x),mix(a[2],a[3],x),y);
    }
    static LANES F8 n8(F8 x,F8 y){
        I8 i=floor8(x),j=floor8(y);
        x-=__builtin_convertvector(i,F8);y-=__builtin_convertvector(j,F8);
        x=x*x*(3-2*x);y=y*y*(3-2*y);
        U8 i0=(U8)(i&1023),i1=(U8)((i+1)&1023),j0=(U8)((j&1023)*N)+SEED,j1=(U8)(((j+1)&1023)*N)+SEED;
        auto corner=[](U8 id)LANES_FN{return __builtin_convertvector((I8)(hashLanes(id)>>8),F8)*(1.0f/16777216)*2-1;};
        return mix8(mix8(corner(i0+j0),corner(i1+j0),x),mix8(corner(i0+j1),corner(i1+j1),x),y);
    }
    float f(float x,float y)const{return at(cloud,x,y);}
    template<int M=8> LANES F8 f8(F8 x,F8 y)const{
        I8 i=floor8(x),j=floor8(y);
        x-=__builtin_convertvector(i,F8);y-=__builtin_convertvector(j,F8);
        F8 a={},b={},c={},d={};
        for(int k=0;k<M;k++){
            int i0=i[k]&1023,i1=(i[k]+1)&1023,j0=(j[k]&1023)*N,j1=((j[k]+1)&1023)*N;
            a[k]=cloud[i0+j0];b[k]=cloud[i1+j0];c[k]=cloud[i0+j1];d[k]=cloud[i1+j1];
        }
        return mix8(mix8(a,b,x),mix8(c,d,x),y);
    }
    Noise(){
        vector<float> tab(N*N);
        for(int i=0;i<N*N;i++)tab[i]=rnd(SEED+i)*2-1;
        for(int j=0;j<N;j++)for(int i=0;i<N;i++){
            float a=0,b=.55f;
            for(int k=8;k<=1024;k*=2,b*=.587f)
                a+=b*at(tab.data(),i*(float(k)/N)+k*.375f,j*(float(k)/N)+k*.625f,true,k);
            cloud[id(i,j)]=a;
        }
    }
};
inline const Noise field;

// Which part of the picture is drawn. `shape` is the height for a width of one, or 0 for that of the film. With `near` over one it is
// only what lies round (x,y), that much closer, and as finely as if the whole were that large.
struct Tape;
struct Look {
    float shape=0,x=960,y=HEIGHT*.5f,near=1;Tape* tape=nullptr;
    Look(float shape=0):shape(shape){}
};
struct Canvas {
    int w,h;
    float s,px,over,ox=0,oy=0;     // a place in the picture is a pixel times px, less ox and oy. `over`: how much more there is above the film's own
    Look look;
    vector<V> img;
    // A taller picture shows more above and below, in the same place.
    static int tall(int width,float shape){return shape>0?int(roundf(width*shape)):width*HEIGHT/WIDTH;}
    explicit Canvas(int width,Look look=0.f):w(width),h(tall(width,look.shape)),
        s(width/float(WIDTH)*look.near),px(1/s),over((h*px*look.near-HEIGHT)*.5f),oy(over),look(look),img(size_t(w)*h){
        // The part stays within the picture: past its edge nothing is drawn.
        if(close()){const float a=.5f*w*px,b=.5f*h*px;ox=a-std::clamp(look.x,a,WIDTH-a);oy=b-std::clamp(look.y,b-over,HEIGHT+over-b);}
    }
    bool close()const{return look.near!=1;}
    float bottom()const{return close()?h*px-oy:HEIGHT+oy;}
    int column(float x)const{return int((x+ox)*s);}
    V& pix(int x,int y){return img[y*w+x];}
    Look shape()const{Look l=look;l.shape=over!=0?h/float(w):0;return l;}
    int row(float y)const{return std::clamp(int((y+oy)*s),0,h-1);}                       // the row of pixels at a height in units
    size_t spot(float x,float y)const{return size_t(row(y))*w+std::clamp(column(x),0,w-1);}
    V sample(float x,float y)const{
        x=clamp((x+ox)*s-.5f,0,w-1.01f); y=clamp((y+oy)*s-.5f,0,h-1.01f);
        int i=int(x),j=int(y); float u=x-i,v=y-j;
        const V* a=&img[j*w+i];
        return mix(mix(a[0],a[1],u),mix(a[w],a[w+1],u),v);
    }
    template<class Func> void box(float x0,float y0,float x1,float y1,Func fn){
        // Extend edge-touching scenery into the taller Pixel viewport. Objects
        // beyond the old 816-unit frame are now visible instead of black bars.
        if(y0==0)y0=-oy;
        if(y1==HEIGHT)y1=bottom();
        int a=max(0,column(x0)),b=min(w,int((x1+ox)*s+1)),c=max(0,int((y0+oy)*s)),d=min(h,int((y1+oy)*s+1));
        for(int j=c;j<d;j++) for(int i=a;i<b;i++)fn(pix(i,j),(i+.5f)*px-ox,(j+.5f)*px-oy);
    }
    void line(P a,P b,float stroke,V ink,float alpha=1,bool add=false,float taper=1){
        a=a*s; b=b*s; a.x+=ox*s; b.x+=ox*s; a.y+=oy*s; b.y+=oy*s; P d=b-a; float inv=1/(dot(d,d)+1e-9f);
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
    // What falls or flies by while the shutter is open. The shutter of a film camera turns, so a trail begins and ends softly, and a drop
    // quivers as it falls, so its light swells and sinks along the way (Garg and Nayar, 2006).
    void streak(P a,P b,float stroke,V ink,float turn){
        a=(a+P{ox,oy})*s;b=(b+P{ox,oy})*s;const P d=b-a;const float long_=len(d)+1e-6f,r=max(.5f,stroke*s*.5f),thin=min(1.f,stroke*s),inv=1/(long_*long_),far=2.2f*r+1;
        const int c=max(0,int(min(a.y,b.y)-far)),e=min(h,int(max(a.y,b.y)+far)+1);
        for(int j=c;j<e;j++){
            float lo=min(a.x,b.x),hi=max(a.x,b.x);
            if(abs(d.y)>1){const float k=d.x/d.y,u=a.x+k*(j+.5f-a.y),m=(abs(k)+1)*far;lo=max(lo,u-m);hi=min(hi,u+m);}
            for(int i=max(0,int(lo-far)),end=min(w,int(hi+far)+1);i<end;i++){
                const P v=P{i+.5f,j+.5f}-a;const float t=dot(d,v)*inv,off=(v.x*d.y-v.y*d.x)/long_;if(t<0||t>1)continue;
                pix(i,j)+=ink*(thin*1.25f*min({1.f,t*5,(1-t)*5})*(1+.30f*sinf(19*t+turn))*expf(-.785f*sq(off/r)));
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
        for(P p:pts){top=min(top,(p.y+oy)*s);bot=max(bot,(p.y+oy)*s);}
        vector<float> xs;xs.reserve(16);
        for(int j=max(0,int(top)); j<min(h,int(bot+1));j++){
            xs.clear();float y=(j+.5f)*px-oy;P a=pts.back();
            for(P b:pts){
                if((a.y>y)!=(b.y>y))xs.push_back((a.x+(b.x-a.x)*(y-a.y)/(b.y-a.y)+ox)*s);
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
