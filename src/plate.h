#pragma once
#include <functional>
#include "cut.h"
#include "eye.h"
#include "volume.h"
#include "solid.h"
#include "sights.h"
#include "slick.h"
#include "life.h"
#include "storm.h"
#include "chop.h"
#include "patter.h"
#include "scatter.h"

// The Blender ocean tile, prefiltered. Each level keeps mean slope, height and
// the slope variance that was averaged away, so distant water turns into
// roughness instead of aliasing.
struct Ocean {
    struct Cell {float x=0,z=0,h=0,s=0;};
    struct Wave {float x=0,z=0,h=0,s=0;};
    static constexpr float LIFT=6.2f;             // world units per solver metre
    vector<vector<Cell>> mip,fresh[2];             // the baked sea, and the two tiles of the wind sea over it
    vector<vector<float>> foam;                   // where that breaks, or did a moment ago
    float seconds=0,crest=0;                      // crest: no wave stands higher
    // The rollers of a storm. The baked sea has no wave longer than 69 m. These are 19 to 130 m from crest to crest, each at
    // the pace deep water gives its length, with sharp crests and long troughs. `roll` is how much of them there is, 1 a storm with
    // waves of some 6 m. `calm` is what is left of them close to the lens, which must not go under. By the island they are low as it is.
    struct Roller {float length,way,tall,start;};
    static constexpr Roller rollers[]={{1300,.50f,13,.0f},{870,.12f,8.5f,2.1f},{560,.96f,8.f,4.4f},{330,.28f,5.2f,1.2f},{190,1.25f,2.8f,3.3f}};
    static constexpr float HIGH=13+8.5f+8+5.2f+2.8f;
    float roll=0,calm=1;P lens;
    // What does not change of each roller, worked out once: the march over the crests asks for them millions of times.
    struct Run {
        float k[5],c[5],s[5],pace[5];
        Run(){for(int i=0;i<5;i++){const Roller& w=rollers[i];k[i]=TAU/w.length;c[i]=cosf(w.way);s[i]=sinf(w.way);pace[i]=sqrtf(98*k[i]);}}
    };
    static inline const Run run;
    // Round the island the bottom comes up. The rollers lose their height there and the water stands higher, so that the
    // lowest steps are under it and no trough bares the rock they stand on (owner, 2026-12-31). x, y its slope, z how much, 0 to 1.
    static constexpr float SHORE=110,OUTER=330,FLAT=.85f;
    V shoal(P p)const{
        const float d2=dot(p,p);if(roll<=0||d2>=OUTER*OUTER)return {};
        const float d=sqrtf(d2),u=clamp((OUTER-d)/(OUTER-SHORE)),k=min(1.f,2.5f*roll),g=d>1?-6*u*(1-u)/(OUTER-SHORE)/d*k:0;return {p.x*g,p.y*g,u*u*(3-2*u)*k};
    }
    float share(P p)const{return roll*mix(calm,1.f,ss(150,1100,len(p-lens)));}
    float phase(P p,int i)const{return run.k[i]*(p.x*run.c[i]+p.y*run.s[i])-run.pace[i]*seconds+rollers[i].start;}
    // One swell more, that somebody floats on: see Storm in crash.h. Its crest lies across `way`, steep on this side and long on the other.
    struct Heave {P at,way;float high=0;static constexpr float NEAR=23,FAR=58,WIDE=42;} heave;
    // What he stirs up himself: small waves that run out from him and lap against him.
    struct Lap {P at;float high=0,now=0;static constexpr float REACH=17;} lap;
    float laps(P p)const{
        const P q=p-lap.at;const float d2=dot(q,q);if(lap.high==0||d2>sq(Lap::REACH))return 0;
        const float d=sqrtf(d2),a=field.f(p.x*.23f+lap.now*1.1f,p.y*.23f)*2.4f,fade=sq(1-d/Lap::REACH);
        return lap.high*fade*(.62f*sinf(1.05f*d-5.2f*lap.now+a)+.5f*field.f(p.x*.42f-lap.now*2.3f,p.y*.42f+lap.now*1.9f)+.3f*sinf(1.9f*p.x+.8f*p.y+7.1f*lap.now+a));
    }
    V lapping(P p)const{
        const P q=p-lap.at;if(lap.high==0||dot(q,q)>sq(Lap::REACH))return {};
        const float h=laps(p);constexpr float e=.12f;return {(laps({p.x+e,p.y})-h)/e,(laps({p.x,p.y+e})-h)/e,h};
    }
    V heaves(P p)const{                           // its slope in x and z, and height
        if(heave.high==0)return {};
        const P q=p-heave.at,u=heave.way,v={-u.y,u.x};const float along=dot(q,u),deep=along<0?Heave::NEAR:Heave::FAR,a=along/deep,b=dot(q,v)/Heave::WIDE,h=heave.high*expf(-a*a-b*b),x=-2*a/deep*h,y=-2*b/Heave::WIDE*h;
        return {u.x*x+v.x*y,u.y*x+v.y*y,h};
    }
    float swell(P p)const{                        // the height alone
        if(roll<=0)return 0;
        float h=0;
        for(int i=0;i<5;i++){const float s=.5f+.5f*sinf(phase(p,i));h+=rollers[i].tall*(1.9f*s*sqrtf(s)-.78f);}       // its mean is 0
        const float near=shoal(p).z;return h*share(p)*(1-FLAT*near)+PILE*near+heaves(p).z;
    }
    V rolling(P p)const{                          // slope in x and z, and height
        V r;if(roll<=0)return r;
        for(int i=0;i<5;i++){
            const float a=phase(p,i),tall=rollers[i].tall,s=.5f+.5f*sinf(a),q=sqrtf(s);
            r.z+=tall*(1.9f*s*q-.78f);
            const float g=tall*1.9f*1.5f*q*.5f*cosf(a)*run.k[i];r.x+=g*run.c[i];r.y+=g*run.s[i];
        }
        r=r*share(p);const V near=shoal(p);const float h=r.z;r=r*(1-FLAT*near.z);r.x+=(PILE-FLAT*h)*near.x;r.y+=(PILE-FLAT*h)*near.y;r.z+=PILE*near.z;
        return r+heaves(p)+lapping(p);
    }
    bool ready()const{return !mip.empty();}
    void load(const vector<V>& raw,float t){
        seconds=t;mip.assign(1,vector<Cell>(65536));float top=0;
        for(int i=0;i<65536;i++){
            float nz=sqrtf(max(.05f,1-raw[i].x*raw[i].x-raw[i].y*raw[i].y));
            float x=-raw[i].x/nz,z=-raw[i].y/nz;
            mip[0][i]={x,z,raw[i].z,x*x+z*z};top=max(top,raw[i].z);
        }
        const auto chop=Chop::at(t,{along(Chop::WIND,1),along(Chop::WIND,2)});float over=0;
        for(int k=0;k<2;k++){
            auto& m=fresh[k];m.assign(1,vector<Cell>(size_t(Chop::N)*Chop::N));
            for(size_t i=0;i<m[0].size();i++){const auto& q=chop->sheet[k].cell[i];m[0][i]={q.x,q.z,q.h*(10/LIFT),q.s};if(!k)over=max(over,q.h*10);}
            half(m,Chop::N);
        }
        foam.assign(1,chop->sheet[0].foam);
        for(int n=Chop::N/2;n>=1;n/=2){
            const auto& a=foam.back();vector<float> b(size_t(n)*n);
            for(int j=0;j<n;j++)for(int i=0;i<n;i++){const size_t p=size_t(j)*4*n+i*2;b[size_t(j)*n+i]=.25f*(a[p]+a[p+1]+a[p+2*n]+a[p+2*n+1]);}
            foam.push_back(std::move(b));
        }
        half(mip,256);
        crest=max(0.f,top)*LIFT+over+.01f;        // more than rounding can add
    }
    static void half(vector<vector<Cell>>& mip,int size){
        for(int n=size/2;n>=1;n/=2){
            const auto& a=mip.back();int m=n*2;vector<Cell> b(n*n);
            for(int j=0;j<n;j++)for(int i=0;i<n;i++){
                Cell c;
                for(int k=0;k<4;k++){
                    const Cell& q=a[(j*2+(k>>1))*m+i*2+(k&1)];
                    c.x+=q.x*.25f;c.z+=q.z*.25f;c.h+=q.h*.25f;c.s+=q.s*.25f;
                }
                b[j*n+i]=c;
            }
            mip.push_back(std::move(b));
        }
    }
    static Cell tap(const vector<vector<Cell>>& mip,int l,float u,float v){
        int n=1<<(int(mip.size())-1-l);u=u*n-.5f;v=v*n-.5f;
        int i=int(floorf(u)),j=int(floorf(v));u-=i;v-=j;
        const Cell* m=mip[l].data();
        const int j0=(j&(n-1))*n,j1=((j+1)&(n-1))*n,i0=i&(n-1),i1=(i+1)&(n-1);
        F4 a,b,c,d;memcpy(&a,m+j0+i0,16);memcpy(&b,m+j0+i1,16);memcpy(&c,m+j1+i0,16);memcpy(&d,m+j1+i1,16);
        const F4 p=a+(b-a)*u,q=c+(d-c)*u,r=p+(q-p)*v;
        return {r[0],r[1],r[2],r[3]};
    }
    struct Layer {float tile,angle,slope,du,dv;int cells;};
    static constexpr Layer layers[3]={{690,.35f,.92f,.11f,.07f,256},{Chop::TILES[0].side*10,1.37f,1,.31f,.72f,Chop::N},{Chop::TILES[1].side*10,2.51f,1,.77f,.19f,Chop::N}};
    const vector<vector<Cell>>& tile(int k)const{return k?fresh[k-1]:mip;}
    // Each layer's heading, worked out once.
    struct Turn {
        float c[3],s[3];
        Turn(){for(int k=0;k<3;k++){c[k]=cosf(layers[k].angle);s[k]=sinf(layers[k].angle);}}
    };
    static inline const Turn turn;
    static P along(P p,int k){return {p.x*turn.c[k]-p.y*turn.s[k],p.y*turn.c[k]+p.x*turn.s[k]};}
    static P back(P p,int k){return {p.x*turn.c[k]+p.y*turn.s[k],p.y*turn.c[k]-p.x*turn.s[k]};}
    // The mip levels for a footprint, for callers that reuse one along a ray.
    struct Foot {
        int level[2];
        explicit Foot(float foot){for(int k=0;k<2;k++)level[k]=std::clamp(int(log2f(max(1.f,foot*layers[k].cells/layers[k].tile))),0,8);}
    };
    float height(P p,const Foot& foot)const{
        float h=0;
        for(int k=0;k<2;k++){
            const Layer& L=layers[k];P q=along(p,k)/L.tile;
            h+=tap(tile(k),foot.level[k],q.x+L.du,q.y+L.dv).h;
        }
        return h*LIFT+swell(p)+(foot.level[1]<3?laps(p):0);
    }
    float height(P p,float foot)const{return height(p,Foot(foot));}
    // Two neighbouring mip levels, blended, for each layer.
    struct Blend {
        int level[3];float part[3];
        explicit Blend(float foot){
            for(int k=0;k<3;k++){float l=clamp(log2f(max(1.f,foot*layers[k].cells/layers[k].tile)),0,7.99f);level[k]=int(l);part[k]=l-level[k];}
        }
    };
    Wave at(P p,float foot)const{return at(p,Blend(foot));}
    float broken(P p,const Blend& foot)const{             // how much of the wind sea breaks here
        const Layer& L=layers[1];const P q=along(p,1)/L.tile;
        auto tap=[&](int l){const int n=Chop::N>>l;return Chop::tap(foam[l],n,(q.x+L.du)*n-.5f,(q.y+L.dv)*n-.5f);};
        return mix(tap(foot.level[1]),tap(foot.level[1]+1),foot.part[1]);
    }
    Wave at(P p,const Blend& foot)const{Wave w=small(p,foot);const V r=rolling(p);w.x+=r.x;w.z+=r.y;w.h+=r.z;return w;}
    Wave small(P p,const Blend& foot)const{               // without the great swell
        Wave w;
        for(int k=0;k<3;k++){
            const Layer& L=layers[k];P q=along(p,k)/L.tile;
            const int i=foot.level[k];const float f=foot.part[k];
            Cell a=tap(tile(k),i,q.x+L.du,q.y+L.dv),b=tap(tile(k),i+1,q.x+L.du,q.y+L.dv);
            P s=back({mix(a.x,b.x,f),mix(a.z,b.z,f)},k)*L.slope;
            w.x+=s.x;w.z+=s.y;w.h+=mix(a.h,b.h,f)*LIFT;
            w.s+=max(0.f,mix(a.s-a.x*a.x-a.z*a.z,b.s-b.x*b.x-b.z*b.z,f))*L.slope*L.slope;
        }
        return w;
    }
};

// Box-filtered copies of an image, for glossy reflection and water blur.
struct Pyramid {
    struct Level {int w,h;vector<V> p;};
    vector<Level> level;float s=1,ox=0,oy=0;       // as in Canvas
    const Pyramid* whole=nullptr;                  // the same for the whole picture, if this is only a part of it
    void build(const vector<V>& img,int w,int h,float scale,int count=8,float above=0,float left=0){
        s=scale;oy=above;ox=left;whole=nullptr;level.assign(1,{w,h,{}});
        level[0].p.reserve(img.size()+1);level[0].p=img;level[0].p.push_back({});   // room for a four-lane read
        while(int(level.size())<count&&level.back().w>4&&level.back().h>4){
            const Level& a=level.back();Level b{(a.w+1)/2,(a.h+1)/2,{}};b.p.resize(b.w*b.h+1);
            for(int j=0;j<b.h;j++)for(int i=0;i<b.w;i++){
                int x=min(a.w-1,i*2+1),y=min(a.h-1,j*2+1);
                b.p[j*b.w+i]=(a.p[j*2*a.w+i*2]+a.p[j*2*a.w+x]+a.p[y*a.w+i*2]+a.p[y*a.w+x])*.25f;
            }
            level.push_back(std::move(b));
        }
    }
    // Whether it knows a place itself, and the blur there. What it does not, the whole does.
    bool knows(float l,float x,float y)const{
        if(l>level.size()-2.f)return false;
        const float rim=exp2f(l+1),i=(x+ox)*s,j=(y+oy)*s;return i>rim&&j>rim&&i<level[0].w-rim&&j<level[0].h-rim;}
    V tap(int l,float x,float y)const{
        if(whole&&!knows(l,x,y))return whole->blend(x,y,clamp(l+log2f(whole->s/s),0,whole->level.size()-1.01f));
        // Small previews have fewer levels than a master, so stop at the last.
        l=min(l,int(level.size())-1);
        const Level& a=level[l];float k=s/(1<<l);
        x=clamp((x+ox)*k-.5f,0,a.w-1.01f);y=clamp((y+oy)*k-.5f,0,a.h-1.01f);
        int i=int(x),j=int(y);float u=x-i,v=y-j;const V* p=&a.p[j*a.w+i];
        F4 q,r,t,o;memcpy(&q,p,16);memcpy(&r,p+1,16);memcpy(&t,p+a.w,16);memcpy(&o,p+a.w+1,16);
        const F4 m=q+(r-q)*u,n=t+(o-t)*u,c=m+(n-m)*v;
        return {c[0],c[1],c[2]};
    }
    float depth(float blur)const{return clamp(log2f(max(1.f,blur*s)),0,whole?20.f:level.size()-1.01f);}
    V at(float x,float y,float blur)const{return blend(x,y,depth(blur));}
    V blend(float x,float y,float l)const{
        if(whole&&!knows(l,x,y))return whole->blend(x,y,clamp(l+log2f(whole->s/s),0,whole->level.size()-1.01f));
        int i=int(l);return mix(tap(i,x,y),tap(i+1,x,y),l-i);}
};

// What the whole picture leaves for a part of it, in the order in which it was made: blurred copies, and light that is the mean of some of it.
struct Tape {bool made=false;vector<Pyramid> copies;vector<V> lights;size_t copy=0,light=0;vector<V> img;int w=0,h=0;float s=1,oy=0;
    void keep(Canvas& all){img.swap(all.img);w=all.w;h=all.h;s=all.s;oy=all.oy;made=true;}};

// Light focused by a rippled surface. Each point is traced back through the
// refraction map p' = p + f grad h; brightness is the reciprocal of its
// Jacobian, so the bright folds and dark cells are those of a real lens.
struct Caustics {
    static constexpr int N=512;static constexpr float PERIOD=24;
    vector<float> tile;
    void build(float t,float focus=.50f){
        struct Wave {float kx,ky,a,w,p;};vector<Wave> waves;
        RNG r{5123};const float q=TAU/PERIOD;
        for(int i=0;i<9;i++){
            float k=.8f*powf(3.25f,i/8.f),a=r(0,TAU);
            float kx=roundf(k*cosf(a)/q)*q,ky=roundf(k*sinf(a)/q)*q;k=sqrtf(kx*kx+ky*ky)+1e-3f;
            waves.push_back({kx,ky,.42f/powf(k,1.55f),1.7f*sqrtf(k),r(0,TAU)});
        }
        tile.resize(N*N);
        for(int j=0;j<N;j++)for(int i=0;i<N;i++){
            P o={i*PERIOD/N,j*PERIOD/N},p=o;float xx=0,yy=0,xy=0;
            for(int step=0;step<3;step++){
                P g;xx=yy=xy=0;
                for(const Wave& w:waves){
                    float th=w.kx*p.x+w.ky*p.y+w.w*t+w.p,s=sinf(th)*w.a,c=cosf(th)*w.a;
                    g.x-=w.kx*s;g.y-=w.ky*s;xx-=c*w.kx*w.kx;yy-=c*w.ky*w.ky;xy-=c*w.kx*w.ky;
                }
                if(step<2)p=p*.4f+(o-g*focus)*.6f;
            }
            float D=(1+focus*xx)*(1+focus*yy)-sq(focus*xy);
            tile[j*N+i]=clamp((1/(abs(D)+.10f)-.72f)/6.f);
        }
    }
    // One cell of the network is about one unit across.
    float operator()(P p)const{
        p=p*(3.4f*N/PERIOD);int i=int(floorf(p.x)),j=int(floorf(p.y));p.x-=i;p.y-=j;
        auto at=[&](int a,int b){return tile[(b&(N-1))*N+(a&(N-1))];};
        return mix(mix(at(i,j),at(i+1,j),p.x),mix(at(i,j+1),at(i+1,j+1),p.x),p.y);
    }
};

// Where something stands out of the water: its outline there. Foam hangs on it, and ripples go out from it.
struct Skirt {
    struct Edge {P a,b;};
    vector<Edge> edge;P lo={1e9f,1e9f},hi={-1e9f,-1e9f};
    static constexpr float REACH=16;
    struct Wake {P at;float age;};                                       // where he was, and how many seconds ago
    vector<Wake> wake;
    float churned(P p)const{float c=0;for(const Wake& w:wake){const P q=p-w.at;c=max(c,(1-w.age/LASTS)*expf(-dot(q,q)/sq(2.4f+1.7f*w.age)));}return c;}
    static constexpr float LASTS=2.6f;
    // `out` takes a point of the mesh to the world.
    template<class Out> void add(const Mesh& m,const Ocean& sea,Out out){
        for(const auto& f:m.face){
            const V p[3]={out(f.a),out(f.a+f.e),out(f.a+f.f)};float g[3];for(int k=0;k<3;k++)g[k]=p[k].y-SEA-sea.height({p[k].x,p[k].z},3);
            P q[2];int n=0;for(int k=0;k<3&&n<2;k++){const int l=(k+1)%3;if((g[k]<0)!=(g[l]<0)){const V e=mix(p[k],p[l],g[k]/(g[k]-g[l]));q[n++]={e.x,e.z};}}
            if(n<2)continue;
            edge.push_back({q[0],q[1]});for(P e:q){lo={min(lo.x,e.x),min(lo.y,e.y)};hi={max(hi.x,e.x),max(hi.y,e.y)};}
        }
    }
    // The way from the nearest of it to here, and how far that is.
    float off(P p,P& way)const{
        if(p.x<lo.x-REACH||p.x>hi.x+REACH||p.y<lo.y-REACH||p.y>hi.y+REACH)return 1e9f;
        float best=1e9f;for(const Edge& e:edge){const P u=e.b-e.a,q=p-e.a-u*clamp(dot(p-e.a,u)/(dot(u,u)+1e-9f));const float d=dot(q,q);if(d<best){best=d;way=q;}}
        best=sqrtf(best);way=way*(1/(best+1e-4f));return best;
    }
};

struct Plate : Canvas {
    Cut c;
    float shutterScale=1;
    enum Pov {WIDE,JACK,FOLLOW} pov=WIDE;                 // whose picture it is: from outside, with his own eyes, or from behind him
    void swimmer();void him(const View& view);              // swim.h
    float out=1;                 // how far the picture has gone out at the very end of the film
    std::string cache;
    struct Drop {V pos,vel;float radius;};
    vector<Drop> drops;
    Ocean ocean;
    Caustics net;
    Pyramid air;                  // sky without foreground, for reflections
    Pyramid behind;               // the sea and the city with nothing in front, for the rock to fade into
    View cam;
    View moon;                    // the wide lens of this moment. The storm's light is set by it, and lies the same for every camera
    // Directed animals participate in the same nearest-hit test as the streets.
    int citySamples=5;
    vector<char> hidden;          // what the cabin round a passenger's window covers. It is left black
    std::function<void(Scene&)> dressCity;
    std::function<void(Plate&)> bindSplit;
    std::function<bool(const Mesh*,const Hit&,V,V&)> animalHit;

    mutable Mesh fry,gels;        // the fish and the jellyfish of this moment: life.h
    Mesh beast;                   // the squid that comes up to the bathysphere, built for its frame
    Mesh jack;                    // the man himself on the swim and the steps, for his shadow
    const Mesh* entranceOverride=nullptr;
    const Mesh* posterOverride=nullptr;
    Scene set;                    // lighthouse, optic, reef, buoy
    Rig rig,pale;                  // pale: the light on what floats round the tower, which does not stand black against the sky as that does
    Dive dive;                    // the bathysphere, on its way
    float day=1;                  // light under the farewell: next to none until the city shows
    vector<float> fore,hid;       // what stands nearer than a whale swims, for passing behind
    V dark=rgb(0x06111d),haze;
    V calm;P struck;float struckBy=0;  // see tempest: the sky low over the horizon but for the bolt, where that comes down, and how brightly it burns
    float squall;                 // how much light the storm throws on everything just now
    Pyramid arc,halo;             // the channel of the strike that burns now, alone, and its glow in the cloud
    Plate(float sample,int width,const std::string& dir,Crop look=0.f,int as=-1,bool caustics=true,float passed=-1):Canvas(width,look),c(sample,as,passed),cache(dir),dive(c.t){
        const float phase=c.part;
        char buf[64];
        if(!c.under()){
            snprintf(buf,sizeof buf,"/rain%03d.bin",(c.tick-864+78+288)%288);
            drops=readData<Drop>(cache+buf);
            if(phase>0)for(auto &d:drops)d.pos+=d.vel*(phase/FPS);
        }
        if(c.shot!=4){
            // Sample baked displacement, never the shaded pixels.
            auto surface=swell(c.tick);
            if(phase>0 && c.tick!=359){
                const auto next=swell(c.tick+1);
                for(size_t i=0;i<surface.size();++i)surface[i]=mix(surface[i],next[i],phase);
            }
            ocean.load(surface,c.now);
        }
        squall=stormlight(c.beat);
        if(c.shot==6&&c.t>=36)for(const Fork& f:WILD)squall=max(squall,.30f*f.power*burns(f,c.now));
        if(caustics)net.build(c.now*.9f);
        if(c.size>0){moon=cam=c.view();toss(mix(.42f,1.8f,c.gale));}
        if(c.shot==6)day=mix(1.f,.26f,ss(36.6f,39,c.t)*ss(56.5f,52,c.t));
        stage();
    }
    // The baked sea at a frame of the clock. There are forty-four seconds of the open one. When the film is longer
    // than that it goes round, and for two seconds the end of it turns into its beginning. The two have
    // nothing to do with each other, so they are weighted to leave the waves as high as they are.
    static constexpr int BAKED=603,ROUND=1000,OVERLAP=48;
    vector<V> swell(int f)const{
        auto bake=[&](int k){char buf[64];snprintf(buf,sizeof buf,"/sea%04d.bin",k);return readData<V>(cache+buf,65536);};
        if(f<BAKED+ROUND)return bake(f);
        const int k=(f-BAKED)%ROUND;auto surface=bake(BAKED+k);
        if(k<OVERLAP){
            const auto old=bake(BAKED+ROUND+k);const float a=(k+.5f)/OVERLAP*PI/2,in=sinf(a),out=cosf(a);
            for(size_t i=0;i<surface.size();++i)surface[i]=surface[i]*in+old[i]*out;
        }
        return surface;
    }
    // How many looks a pixel gets of something so wide in the picture: more where it is small, which costs nothing there.
    // A blurred copy of the picture, or of a layer of it. Where only a part is drawn, the copy of the whole stands behind it.
    void stack(Pyramid& p,const vector<V>& of,int count){
        p.build(of,w,h,s,count,oy,ox);Tape* t=look.tape;if(!t)return;
        if(t->made)p.whole=&t->copies.at(t->copy++);else t->copies.push_back(p);}
    V agreed(V light){Tape* t=look.tape;if(!t)return light;if(t->made)return t->lights.at(t->light++);t->lights.push_back(light);return light;}
    int looks(float wide)const{return std::clamp(int(4*sq(120/max(1.f,wide*s))),4,16);}
    template<class Keep> void trace(const Scene& scene,const View& view,const Rig& g,float x0,float y0,float x1,float y1,int spp,Keep keep,float most=22);
    // How high the sea runs. The lens stays above it.
    void toss(float roll){ocean.roll=roll;ocean.lens={cam.eye.x,cam.eye.z};ocean.calm=clamp((c.height()-9)/(roll*Ocean::HIGH*(1-Ocean::FLAT*ocean.shoal(ocean.lens).z)));ocean.crest+=1.15f*roll*Ocean::HIGH;}
    vector<float> deep;            // how far ahead the sea is in each pixel, or 1e9
    // What else water() leaves behind for what is seen through it, dip.h: how clear it is there, and the light of the water itself.
    struct Below {
        vector<V> body;vector<float> clear;int w=0,h=0;float s=1,ox=0,level=0;View cam;
        int at(V d)const{                // the pixel that looks that way, or -1
            const V l=cam.local(d);if(l.z<.05f)return -1;
            const int i=int(floorf((960+cam.F*l.x/l.z+ox)*s)),j=int(floorf((level-cam.F*l.y/l.z)*s));return i<0||j<0||i>=w||j>=h?-1:j*w+i;
        }
    } below;
    Skirt skirt;                   // his outline on the water
    struct Dip {V at,way,body;float t=1e9f,clear=0;};       // where a look goes into it, which way it goes on, the light of the water there, how far that is, and how much gets out
    bool dip(V eye,V d,float fine,Dip& o)const;
    V sunken(V from,V p)const;
    // What a thing under water with the light `col` at `p` changes: its own light, and that of the water behind it, which it hides.
    V lift(const Dip& w,V col,V p)const{return col*sunken(w.at,p)*w.clear-w.body*expf(-.05f*apart(p,w.at));}
    V froth;                       // the light of foam: see water()
    V seam(const Dip& w,V p,float pixel)const;
    template<class See> void sunk(const View& view,float x0,float y0,float x1,float y1,int spp,See see);
    void patter();                 // the drops that strike the water: weather.h
    bool drowned(float far,float x,float y)const{         // a wave stands before what is this far ahead
        if(deep.empty())return false;
        return deep[spot(x,y)]<far-25;}
    void stage();
    bool moored()const{return c.shot==6&&c.t<36;}      // the buoy: the lens has left it behind by then
    void scene();                  // sky, sea and tower
    // What stands before her when she turns up: the city itself, all of it, for her eye.
    static const Pyramid& before(const std::string& cache);
    void split(const Scene* directed=nullptr,float recoveryTime=-1);                  // the second sea: air above the line, city below it
    void sky();
    vector<Cloud::Flash> bolts;    // those that light the cloud just now
    V aloft()const;                // the lens, as the clouds count: sky.h
    float afar(P top)const;
    void strikes(P top,P foot,float power,float lift=0);
    void span(int k,P& top,P& foot)const;
    template<class On> void spark(const struct Bolt& bolt,P top,P d,float wide,vector<float>& lit,On on);      // a channel of lightning: bolt.h
    void channel(int k);          // see bolt.h
    void hits();
    void fork(const Fork& f,float t,float level,float x0=0);
    void tempest();
    vector<Blaze> blazes;         // the fuel that burns on the water, and its light in the waves
    vector<Blaze::Ember> embers;
    Fires fires;                 // the same light on what is solid
    void kindle(float t);          // `t` as in slick.h
    float slick=1e9f,lent=0;      // that time, and how much of what floats crash.h draws itself
    void burn(const Blaze& b,const vector<float>& solid={});
    V blaze;                       // which way the bolt of the painting burns, for the same
    void kindled();
    void wreck(bool front);        // the tail of DF-0301 and what burns round it: wreck.h
    void mirror();
    void lighthouse();
    void drowned();
    void mist();
    void glare();
    void shaft(bool front);       // the light in the air, air.h
    void aglow(bool front);
    V sparkles(V p,V d)const;
    float reach(float x,float y,V d)const;
    vector<float> stands;          // how far ahead something solid stands in each pixel, or 1e9
    void bird(P p,float size,float phase);
    void birds();
    void whale(Whale w);
    void water();
    void driven(float t,float flash,P lamp,float floor);
    void rain();void spray();
    void abyss();
    void addSkyline(Scene& streets)const;
    void skyline(const Scene* directed=nullptr);
    void snow(int count,float light);
    void meniscus();
    float lap(float x)const;       // lens waterline in the split shot
    void tagline(const struct Tagline& words,float q,float left,P middle,float wide);     // the words under it, tagline.h
    void hoist(float t,float level,const vector<float>& shore,V fire);     // the sign, and the water coming off it
    void focus(P at,float sharp,float soft,float blur);
    // A real camera, camera.h: what each pixel shows is so near, what is to be sharp is so many metres off, and the way through the glass.
    vector<float> away;float focus_=0;bool bare=false,taken=false;float looks_=0;vector<Dazzle> dazzle;     // looks_: F of his view if it is not that of cam. taken: his eyes have had it. bare: something is still to come before the lens, and the camera takes both together
    float reach()const;                            // how long the lens of this picture is, in units of it
    vector<float> nearness()const;void take();bool eyes()const;             // eyes: his own, src/eye.h
    void print(unsigned char* buf,int x0=0,int wide=0);      // or only `wide` columns of it from `x0` on
    void draw();
};
