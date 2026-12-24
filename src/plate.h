#pragma once
#include "cut.h"
#include "volume.h"
#include "solid.h"
#include "sights.h"
#include "storm.h"

// Between two baked pictures, two before and two after count, weighed by Catmull-Rom.
// Where a run of them ends, one or two are missing, for the next belong to another shot
// or were never baked. There it is the cubic through the last four that are left.
struct Near {
    int first;float w[4];
    Near(Moment m,int from,int end):first(std::clamp(m.frame-1,from,end-4)){
        const float x=m.frame-first+m.part,u=x-1;
        if(u>=0&&u<=1){w[0]=.5f*u*(u*(2-u)-1);w[1]=.5f*(u*u*(3*u-5)+2);w[2]=.5f*u*(u*(4-3*u)+1);w[3]=.5f*u*u*(u-1);}
        else for(int k=0;k<4;k++){w[k]=1;for(int q=0;q<4;q++)if(q!=k)w[k]*=(x-q)/(k-q);}
    }
};
// The Blender ocean tile, prefiltered. Each level keeps mean slope, height and
// the slope variance that was averaged away, so distant water turns into
// roughness instead of aliasing.
struct Ocean {
    struct Cell {float x=0,z=0,h=0,s=0;};
    struct Wave {float x=0,z=0,h=0,s=0;};
    static constexpr float LIFT=6.2f;             // world units per solver metre
    vector<vector<Cell>> mip;
    float seconds=0,crest=0;                      // crest: no wave stands higher
    bool ready()const{return !mip.empty();}
    void load(const vector<V>& raw,float t){
        seconds=t;mip.assign(1,vector<Cell>(65536));float top=0;
        for(int i=0;i<65536;i++){
            float nz=sqrtf(max(.05f,1-raw[i].x*raw[i].x-raw[i].y*raw[i].y));
            float x=-raw[i].x/nz,z=-raw[i].y/nz;
            mip[0][i]={x,z,raw[i].z,x*x+z*z};top=max(top,raw[i].z);
        }
        crest=0;for(int k=0;k<2;k++)crest+=max(0.f,top)*layers[k].height*LIFT;
        crest+=.01f;                              // more than rounding can add
        for(int n=128;n>=1;n/=2){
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
    // The sea between four baked pictures. Slopes add up and normals do not, so the slopes are
    // blended and made into a normal of length one again.
    static vector<V> blend(const vector<V> (&near)[4],const float* w){
        vector<V> out(near[0].size());
        for(size_t i=0;i<out.size();i++){
            V a;for(int k=0;k<4;k++){const V n=near[k][i];const float f=w[k]/sqrtf(max(.05f,1-n.x*n.x-n.y*n.y));a+=V{n.x*f,n.y*f,n.z*w[k]};}
            const float f=1/sqrtf(1+a.x*a.x+a.y*a.y);out[i]={a.x*f,a.y*f,a.z};
        }
        return out;
    }
    // Frames of the clock with a sea in them, first and end of each run.
    static constexpr int BAKED[][2]={{0,144},{252,GAPS[0]},{GAPS[1]+SKIPPED,1656}};
    static vector<V> at(Moment m,const std::string& cache){
        auto read=[&](int f){char name[16];snprintf(name,sizeof name,"/sea%04d.bin",f);return readData<V>(cache+name,65536);};
        if(m.part>0)for(auto run:BAKED)if(m.frame>=run[0]&&m.frame<run[1]){
            const Near n(m,run[0],run[1]);return blend({read(n.first),read(n.first+1),read(n.first+2),read(n.first+3)},n.w);
        }
        return read(m.frame);
    }
    Cell tap(int l,float u,float v)const{
        int n=256>>l;u=u*n-.5f;v=v*n-.5f;
        int i=int(floorf(u)),j=int(floorf(v));u-=i;v-=j;
        const Cell* m=mip[l].data();
        const int j0=(j&(n-1))*n,j1=((j+1)&(n-1))*n,i0=i&(n-1),i1=(i+1)&(n-1);
        F4 a,b,c,d;memcpy(&a,m+j0+i0,16);memcpy(&b,m+j0+i1,16);memcpy(&c,m+j1+i0,16);memcpy(&d,m+j1+i1,16);
        const F4 p=a+(b-a)*u,q=c+(d-c)*u,r=p+(q-p)*v;
        return {r[0],r[1],r[2],r[3]};
    }
    struct Layer {float tile,angle,height,slope,du,dv;};
    static constexpr Layer layers[3]={{690,.35f,1.f,.92f,.11f,.07f},{251,1.37f,.30f,.62f,.31f,.72f},{88,2.51f,.085f,.50f,.77f,.19f}};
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
        explicit Foot(float foot){for(int k=0;k<2;k++)level[k]=std::clamp(int(log2f(max(1.f,foot*256/layers[k].tile))),0,8);}
    };
    float height(P p,const Foot& foot)const{
        float h=0;
        for(int k=0;k<2;k++){
            const Layer& L=layers[k];P q=along(p,k)/L.tile;
            h+=tap(foot.level[k],q.x+L.du,q.y+L.dv).h*L.height;
        }
        return h*LIFT;
    }
    float height(P p,float foot)const{return height(p,Foot(foot));}
    // Two neighbouring mip levels, blended, for each layer.
    struct Blend {
        int level[3];float part[3];
        explicit Blend(float foot){
            for(int k=0;k<3;k++){float l=clamp(log2f(max(1.f,foot*256/layers[k].tile)),0,7.99f);level[k]=int(l);part[k]=l-level[k];}
        }
    };
    Wave at(P p,float foot)const{return at(p,Blend(foot));}
    Wave at(P p,const Blend& foot)const{
        Wave w;
        for(int k=0;k<3;k++){
            const Layer& L=layers[k];P q=along(p,k)/L.tile;
            const int i=foot.level[k];const float f=foot.part[k];
            Cell a=tap(i,q.x+L.du,q.y+L.dv),b=tap(i+1,q.x+L.du,q.y+L.dv);
            P s=back({mix(a.x,b.x,f),mix(a.z,b.z,f)},k)*L.slope;
            w.x+=s.x;w.z+=s.y;w.h+=mix(a.h,b.h,f)*L.height*LIFT;
            w.s+=max(0.f,mix(a.s-a.x*a.x-a.z*a.z,b.s-b.x*b.x-b.z*b.z,f))*L.slope*L.slope;
        }
        return w;
    }
};

// Box-filtered copies of an image, for glossy reflection and water blur.
struct Pyramid {
    struct Level {int w,h;vector<V> p;};
    vector<Level> level;float s=1;
    void build(const vector<V>& img,int w,int h,float scale,int count=8){
        s=scale;level.assign(1,{w,h,{}});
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
    V tap(int l,float x,float y)const{
        // Small previews have fewer levels than a master, so stop at the last.
        l=min(l,int(level.size())-1);
        const Level& a=level[l];float k=s/(1<<l);
        x=clamp(x*k-.5f,0,a.w-1.01f);y=clamp(y*k-.5f,0,a.h-1.01f);
        int i=int(x),j=int(y);float u=x-i,v=y-j;const V* p=&a.p[j*a.w+i];
        F4 q,r,t,o;memcpy(&q,p,16);memcpy(&r,p+1,16);memcpy(&t,p+a.w,16);memcpy(&o,p+a.w+1,16);
        const F4 m=q+(r-q)*u,n=t+(o-t)*u,c=m+(n-m)*v;
        return {c[0],c[1],c[2]};
    }
    float depth(float blur)const{return clamp(log2f(max(1.f,blur*s)),0,level.size()-1.01f);}
    V at(float x,float y,float blur)const{return blend(x,y,depth(blur));}
    V blend(float x,float y,float l)const{int i=int(l);return mix(tap(i,x,y),tap(i+1,x,y),l-i);}
};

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

struct Plate : Canvas {
    Cut c;
    std::string cache;
    struct Drop {V pos,vel;float radius;};
    // The rain between two of its pictures. Both list the drops in the order they fell from the
    // cloud, and a drop keeps its size. Of the few with the same one, the next comes two metres
    // behind, so where it is due tells them apart. It takes the smooth path from here to there.
    // A drop that is gone by the next picture keeps its speed until then, and a new one is
    // there from when it left the cloud. A picture is .04 s to Blender's particles.
    static vector<Drop> fall(const vector<Drop>& now,const vector<Drop>& next,float x){
        constexpr float STEP=.04f,CLOUD=11;
        vector<Drop> out;out.reserve(now.size()+200);size_t j=0;const float y=1-x;
        for(const Drop& a:now){
            const V due=a.pos+a.vel*STEP;size_t k=j;
            while(k<next.size()&&(next[k].radius!=a.radius||dot(next[k].pos-due,next[k].pos-due)>.01f))k++;
            if(k==next.size()){out.push_back({a.pos+a.vel*(STEP*x),a.vel,a.radius});continue;}
            const Drop& b=next[k];j=k+1;
            out.push_back({a.pos*(y*y*(1+2*x))+b.pos*(x*x*(3-2*x))+(a.vel*y-b.vel*x)*(STEP*x*y),mix(a.vel,b.vel,x),a.radius});
        }
        for(;j<next.size();j++){Drop b=next[j];b.pos=b.pos-b.vel*(STEP*y);if(b.pos.z<=CLOUD)out.push_back(b);}
        return out;
    }
    vector<Drop> drops;
    Ocean ocean;
    Caustics net;
    Pyramid air;                  // sky without foreground, for reflections
    Pyramid behind;               // the sea and the city with nothing in front, for the rock to fade into
    View cam;
    Mesh limb;                    // the arm that reaches for the bathysphere, built for its frame
    Scene set;                    // lighthouse, optic, reef, buoy
    Rig rig;
    Dive dive;                    // the bathysphere, on its way
    float day=1;                  // light under the farewell: next to none until the city shows
    vector<float> fore,hid;       // what stands nearer than a whale swims, for passing behind
    V dark=rgb(0x06111d),haze;
    float squall;                 // how much light the storm throws on everything just now
    Pyramid arc,halo;             // the channel of the strike that burns now, alone, and its glow in the cloud
    // With an open shutter a picture is made of `many` moments, and this is number `turn`, which
    // stands for `lasts` seconds. They share the rays of a pixel out between them and each takes
    // its own part of the pattern, so many of them cost little more than one.
    int many=1,turn=0;float lasts=0;
    int rays(int all)const{return (all+many-1)/many;}
    Plate(Moment f,int width,const std::string& dir,bool sea=false):Canvas(width),c(f,sea),cache(dir),dive(c.t){
        if(!c.under()&&c.shot!=7){
            auto read=[&](int n){char name[16];snprintf(name,sizeof name,"/rain%03d.bin",n);return readData<Drop>(cache+name);};
            const int n=(c.frame-Cut::marks[c.shot]+13*c.shot)%288;
            drops=read(n);if(c.part>0)drops=fall(drops,n<287?read(n+1):vector<Drop>(),c.part);
        }
        if(c.shot!=1&&c.shot!=4&&c.shot!=7)ocean.load(Ocean::at(f,cache),c.t);
        squall=stormlight(c.t);
        if(c.shot>1)net.build(c.t*.9f);
        if(c.size>0)cam=c.view();
        if(c.shot==6)day=mix(1.f,.26f,ss(36.6f,39,c.t)*ss(56.5f,52,c.t));
        stage();
    }
    template<class Keep> void trace(const Scene& scene,const View& view,const Rig& g,float x0,float y0,float x1,float y1,int spp,Keep keep);
    void stage();
    void bottle();
    void scene();                  // sky, sea and tower
    void split();                  // the second sea: air above the line, city below it
    void sky();
    void span(int k,P& top,P& foot)const;
    void channel(int k);          // see bolt.h
    void hits();
    void mirror();
    void lighthouse();
    void drowned();
    void glare();
    void shaft(bool front);
    void bird(P p,float size,float phase);
    void birds();
    void whale(Whale w);
    void water();
    void rain(float open=1);       // how long the shutter is, against that of the film at 24
    void abyss();
    void skyline();
    void snow(int count,float light);
    void shoal(P at,float size,int count,uint32_t seed,V tint,float heading);
    void meniscus();
    float lap(float x)const;       // lens waterline in the split shot
    void hoist();                  // the sign, and the water coming off it
    void focus(P at,float sharp,float soft,float blur);
    void print(unsigned char* buf);
    void draw();
};
