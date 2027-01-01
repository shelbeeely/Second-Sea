#pragma once
#include "cut.h"
#include "trace.h"
#include "rapture.h"
#include <functional>
#include <fstream>
#include <stdexcept>
// Modelling kit and the built world. Units match the plate: one unit is one
// design pixel when Cut::size is 1. The lamp is the origin, +Y is up and +Z
// faces the gateway side of the tower. Mean sea level is y = -368.

// Retain the exact wall frame and unwrapped room grid for close director shots.
struct FacadeWall {
    V origin,right;
    float width,height,u,v;
    uint32_t id;
    bool shop;
};
struct Builder {
    vector<FacadeWall>* walls=nullptr;
    Mesh& m;
    Mat mat=STONE;
    uint32_t id=0;
    V X={1,0,0},Y={0,1,0},Z={0,0,1},O={};float k=1;    // frame and scale
    explicit Builder(Mesh& mesh):m(mesh){}
    V to(V p)const{return O+(X*p.x+Y*p.y+Z*p.z)*k;}
    V dir(V p)const{return X*p.x+Y*p.y+Z*p.z;}
    void yaw(float a){X={cosf(a),0,-sinf(a)};Z={sinf(a),0,cosf(a)};Y={0,1,0};}
    // Stand on a battered face: x across it, y up its slope, z out of it. The
    // face is `r0` from the axis at height y0 and `r1` at y1.
    float lean(float a,float r0,float y0,float r1,float y1){
        yaw(a);O=Z*r0+V{0,y0,0};V up=norm(Z*(r1-r0)+V{0,y1-y0,0});Y=up;Z=cross(X,Y);
        return sqrtf(sq(r1-r0)+sq(y1-y0));
    }
    void tri(V a,V b,V c,P ua={},P ub={},P uc={}){
        a=to(a);b=to(b);c=to(c);V n=norm(cross(b-a,c-a));
        m.tri(a,b,c,n,n,n,mat,id,ua,ub,uc);
    }
    void smoothTri(V a,V b,V c,V na,V nb,V nc,P ua={},P ub={},P uc={}){
        m.tri(to(a),to(b),to(c),dir(na),dir(nb),dir(nc),mat,id,ua,ub,uc);
    }
    void quad(V a,V b,V c,V d){tri(a,b,c,{0,0},{1,0},{1,1});tri(a,c,d,{0,0},{1,1},{0,1});}
    // Extrude a convex footprint in XZ. The top edge carries a real chamfer so
    // it can catch a highlight at any distance.
    void prism(const vector<P>& foot,float y0,float y1,float bevel=.5f,float taper=1){
        int n=foot.size();P mid;
        for(P p:foot)mid=mid+p/float(n);
        auto ring=[&](float y,float s,float in){
            vector<V> r;
            for(P p:foot){P d=(p-mid)*s;float l=len(d)+1e-6f;d=d*max(0.f,1-in/l);r.push_back({mid.x+d.x,y,mid.y+d.y});}
            return r;
        };
        bevel=min(bevel,(y1-y0)*.45f);
        auto a=ring(y0,1,0),b=ring(y1-bevel,taper,0),c=ring(y1,taper,bevel);
        for(int i=0;i<n;i++){
            int j=(i+1)%n;
            quad(a[i],a[j],b[j],b[i]);
            if(bevel>.01f)quad(b[i],b[j],c[j],c[i]);
        }
        for(int i=1;i+1<n;i++){tri(c[0],c[i],c[i+1]);tri(a[0],a[i+1],a[i]);}
    }
    void box(float x0,float x1,float y0,float y1,float z0,float z1,float bevel=.35f){
        prism({{x0,z1},{x1,z1},{x1,z0},{x0,z0}},y0,y1,bevel);
    }
    static vector<P> octagon(float half,float cut){
        float a=half,b=half-cut;
        return {{-b,a},{b,a},{a,b},{a,-b},{b,-a},{-b,-a},{-a,-b},{-a,b}};
    }
    // Extrude a flat outline in XY between two depths. Convex, or star-shaped
    // about the first point.
    void slab(const vector<P>& p,float z0,float z1){
        int n=p.size();
        for(int i=1;i+1<n;i++){
            tri({p[0].x,p[0].y,z1},{p[i].x,p[i].y,z1},{p[i+1].x,p[i+1].y,z1});
            tri({p[0].x,p[0].y,z0},{p[i+1].x,p[i+1].y,z0},{p[i].x,p[i].y,z0});
        }
        for(int i=0;i<n;i++){
            P a=p[i],b=p[(i+1)%n];
            quad({a.x,a.y,z0},{b.x,b.y,z0},{b.x,b.y,z1},{a.x,a.y,z1});
        }
    }
    // Profile is (radius, height), from bottom to top.
    void lathe(const vector<P>& prof,int seg,V at={},bool smoothed=true,float a0=0,float a1=TAU){
        for(size_t k=1;k<prof.size();k++){
            P a=prof[k-1],b=prof[k],d=b-a;float l=len(d)+1e-9f;P s={d.y/l,-d.x/l};
            for(int i=0;i<seg;i++){
                float f=mix(a0,a1,float(i)/seg),g=mix(a0,a1,float(i+1)/seg);
                V u={sinf(f),0,cosf(f)},v={sinf(g),0,cosf(g)};
                V p0=at+u*a.x+V{0,a.y,0},p1=at+v*a.x+V{0,a.y,0},p2=at+v*b.x+V{0,b.y,0},p3=at+u*b.x+V{0,b.y,0};
                if(smoothed){
                    V n=u*s.x+V{0,s.y,0},q=v*s.x+V{0,s.y,0};
                    smoothTri(p0,p1,p2,n,q,q);smoothTri(p0,p2,p3,n,q,n);
                }else{tri(p0,p1,p2);tri(p0,p2,p3);}
            }
        }
    }
    void tube(const vector<V>& path,float r0,float r1=-1,int sides=8){
        if(r1<0)r1=r0;
        int n=path.size();
        vector<vector<V>> ring(n),nor(n);
        V ref={0,0,1};
        for(int i=0;i<n;i++){
            V t=norm(path[min(i+1,n-1)]-path[max(i-1,0)]);
            if(abs(dot(ref,t))>.95f)ref={0,1,0};
            V a=norm(cross(ref,t)),b=cross(t,a);ref=b;
            float r=mix(r0,r1,float(i)/max(1,n-1));
            for(int j=0;j<sides;j++){
                float f=TAU*j/sides;V d=a*cosf(f)+b*sinf(f);
                nor[i].push_back(d);ring[i].push_back(path[i]+d*r);
            }
        }
        for(int i=1;i<n;i++)for(int j=0;j<sides;j++){
            int k=(j+1)%sides;
            smoothTri(ring[i-1][j],ring[i-1][k],ring[i][k],nor[i-1][j],nor[i-1][k],nor[i][k]);
            smoothTri(ring[i-1][j],ring[i][k],ring[i][j],nor[i-1][j],nor[i][k],nor[i][j]);
        }
        for(int j=1;j+1<sides;j++){
            tri(ring[0][0],ring[0][j+1],ring[0][j]);
            tri(ring[n-1][0],ring[n-1][j],ring[n-1][j+1]);
        }
    }
    void ball(V o,float r,int seg=16){
        vector<P> p;
        for(int i=0;i<=seg/2;i++){float a=PI*i/(seg/2)-PI/2;p.push_back({r*cosf(a)+1e-4f,r*sinf(a)});}
        lathe(p,seg,o);
    }
    // Naive surface nets over a signed distance function. One vertex per
    // crossing cell, gradient normals, no lookup tables.
    void net(const std::function<float(V)>& f,V lo,V hi,float h){
        int nx=int((hi.x-lo.x)/h)+2,ny=int((hi.y-lo.y)/h)+2,nz=int((hi.z-lo.z)/h)+2;
        vector<float> g(size_t(nx)*ny*nz);
        auto at=[&](int i,int j,int k){return (size_t(k)*ny+j)*nx+i;};
        #pragma omp parallel for schedule(static)
        for(int k=0;k<nz;k++)for(int j=0;j<ny;j++)for(int i=0;i<nx;i++)
            g[at(i,j,k)]=f(lo+V{i*h,j*h,k*h});
        vector<int> cell(g.size(),-1);
        vector<V> pts,nor;
        for(int k=0;k+1<nz;k++)for(int j=0;j+1<ny;j++)for(int i=0;i+1<nx;i++){
            float c[8];int inside=0;
            for(int q=0;q<8;q++){c[q]=g[at(i+(q&1),j+(q>>1&1),k+(q>>2))];inside+=c[q]<0;}
            if(inside==0||inside==8)continue;
            V sum;int cuts=0;
            for(int a=0;a<8;a++)for(int bit:{1,2,4}){
                int b=a|bit;if(b==a||(c[a]<0)==(c[b]<0))continue;
                float t=c[a]/(c[a]-c[b]);
                V p={float(a&1),float(a>>1&1),float(a>>2)};
                p=p+V{bit==1?t:0,bit==2?t:0,bit==4?t:0};sum+=p;cuts++;
            }
            V p=lo+(V{float(i),float(j),float(k)}+sum/cuts)*h;
            float e=h*.5f;
            cell[at(i,j,k)]=pts.size();pts.push_back(p);
            nor.push_back(norm({f(p+V{e,0,0})-f(p-V{e,0,0}),f(p+V{0,e,0})-f(p-V{0,e,0}),f(p+V{0,0,e})-f(p-V{0,0,e})}));
        }
        auto face=[&](int a,int b,int c,int d,bool flip){
            if(a<0||b<0||c<0||d<0)return;
            if(flip)std::swap(b,d);
            smoothTri(pts[a],pts[b],pts[c],nor[a],nor[b],nor[c]);
            smoothTri(pts[a],pts[c],pts[d],nor[a],nor[c],nor[d]);
        };
        for(int k=1;k+1<nz;k++)for(int j=1;j+1<ny;j++)for(int i=1;i+1<nx;i++){
            bool s=g[at(i,j,k)]<0;
            if(s!=(g[at(i+1,j,k)]<0))face(cell[at(i,j,k)],cell[at(i,j-1,k)],cell[at(i,j-1,k-1)],cell[at(i,j,k-1)],s);
            if(s!=(g[at(i,j+1,k)]<0))face(cell[at(i,j,k)],cell[at(i,j,k-1)],cell[at(i-1,j,k-1)],cell[at(i-1,j,k)],s);
            if(s!=(g[at(i,j,k+1)]<0))face(cell[at(i,j,k)],cell[at(i-1,j,k)],cell[at(i-1,j-1,k)],cell[at(i,j-1,k)],s);
        }
    }
};

namespace sdf {
    inline float blend(float a,float b,float k){float h=max(k-abs(a-b),0.f)/k;return min(a,b)-h*h*k*.25f;}
    inline float carve(float a,float b,float k){return -blend(-a,b,k);}
    inline float ellipsoid(V p,V r){
        float a=sqrtf(sq(p.x/r.x)+sq(p.y/r.y)+sq(p.z/r.z)),b=sqrtf(sq(p.x/(r.x*r.x))+sq(p.y/(r.y*r.y))+sq(p.z/(r.z*r.z)));
        return a<1e-4f?-min({r.x,r.y,r.z}):a*(a-1)/b;
    }
    inline float capsule(V p,V a,V b,float ra,float rb){
        V d=b-a,v=p-a;float t=clamp(dot(v,d)/dot(d,d));V q=v-d*t;
        return sqrtf(dot(q,q))-mix(ra,rb,t);
    }
    inline float slab(V p,V half,float r){
        V q={abs(p.x)-half.x+r,abs(p.y)-half.y+r,abs(p.z)-half.z+r};
        V o={max(q.x,0.f),max(q.y,0.f),max(q.z,0.f)};
        return sqrtf(dot(o,o))+min(max({q.x,q.y,q.z}),0.f)-r;
    }
}

// Every fixed or moving solid in the film. Built once per process.
// The way the bathysphere goes. There is no track: it hangs in the water and steers for
// itself. The route is the one in the owner's reference video, seen from outside. Out of
// the lock and down the rock; away from it towards the city; across in front of the towers,
// under a walkway of glass, to the great statue; and round into the arches at the Welcome
// Pavilion. Measured along the ground; heights are those of the middle of the ball.
struct Track {
    static constexpr float LOCK=42,OUT=66,END=2070,RIM=1910.7f,DROP=26.6f;     // where it waits; the end of the level; the end of the way; the rim; its middle above the cradle in the lock
    static constexpr float SLOPE=.21156f,HILL=.1278f;                // how steeply it goes in: just as the lens looks down on it; and before that
    // The last stretch is dead straight along the line of sight, through the arches
    // (entrance.h); then away to the right inside, where it cannot be seen any more.
    static constexpr P way[]={{0,20},{0,62},{0,124},{-20,190},{-80,231},{-160,238},{-226,262},{-268,312},{-262,376},{-206,432},{-118,482},{-10,534},{110,588},{230,642},{340,686},{410,707.4f},{462.7f,710.3f},{489.1f,696.6f},{504.3f,670.9f},{503.5f,641.2f},{487.1f,616.4f},{460.1f,604},{409.5f,602.8f},{388.7f,594.3f},{374,577.3f},{368.7f,555.4f},{375,495.7f},{382.3f,426.1f},{389.6f,356.5f},{395.8f,296.8f},{401,247.1f},{405.8f,209},{425,184},{466,172},{520,169}};
    static constexpr int N=std::size(way),FINE=1024;
    struct Stand {V at,x,y,z;};
    vector<P> plan;                                                 // even steps along the ground
    static float fall(float s){return .60f*ramp(OUT,OUT+110,s)-.53f*ramp(290,470,s)+(HILL-.07f)*ramp(470,620,s)+(SLOPE-HILL)*ramp(1520,1620,s);}
    Track(){
        // A natural cubic through the points, by the chords between them.
        float at[N]={},g[N]={};P u[N],bend[N];
        for(int i=1;i<N;i++)at[i]=at[i-1]+len(way[i]-way[i-1]);
        for(int i=1;i+1<N;i++){
            const float a=at[i]-at[i-1],b=at[i+1]-at[i],q=2*(a+b)-a*g[i-1];g[i]=b/q;
            u[i]=(((way[i+1]-way[i])/b-(way[i]-way[i-1])/a)*6-u[i-1]*a)/q;
        }
        for(int i=N-2;i>0;i--)bend[i]=u[i]-bend[i+1]*g[i];
        vector<P> p;vector<float> far;
        for(int i=1;i<N;i++)for(int k=0;k<64;k++){
            const float h=at[i]-at[i-1],b=k/64.f,a=1-b;p.push_back(way[i-1]*a+way[i]*b+(bend[i-1]*(a*a*a-a)+bend[i]*(b*b*b-b))*(h*h/6));
            far.push_back(p.size()<2?0:far.back()+len(p.back()-p[p.size()-2]));
        }
        size_t k=1;for(int i=0;i<=FINE;i++){
            const float s=min(END*i/FINE,far.back()-1e-3f);while(k+1<p.size()&&far[k]<s)k++;
            const float f=(s-far[k-1])/(far[k]-far[k-1]);plan.push_back(p[k-1]*(1-f)+p[k]*f);
        }
    }
    V mid(float s)const{
        const float q=clamp(s/END*FINE,1.f,FINE-2.f);const int i=int(q);const float f=q-i;
        const P a=plan[i-1],b=plan[i],c=plan[i+1],d=plan[i+2];                // through the steps without a corner
        const P p=b+((c-a)*f+(a*2-b*5+c*4-d)*(f*f)+((b-c)*3+d-a)*(f*f*f))*.5f;
        return{p.x,-511-fall(s),p.y};
    }
    Stand stand(float s)const{
        Stand r;r.at=mid(s);r.z=norm(mid(s+3)-mid(s-3));r.x=norm(cross({0,1,0},r.z));r.y=cross(r.z,r.x);return r;}
};
inline const Track& track(){static const Track t;return t;}
struct World {
    vector<FacadeWall> facades;
    Mesh tower,rock,lens,pod,line,doorL,doorR,buoy,tongue,city,spire,heights,floe[4],vessel[2];
    static constexpr float GATE_Z=132,GATE_HALF=33,GATE_SPRING=-318;
    static constexpr float GLOBE=12.2f,LENS_BALL=11.2f,FEET=-98;   // the lamp glass, the lens inside it, the guardian's plinth
    // The four lamps on the landing before the door, that the imported stairs come with, and their light.
    static constexpr V LANDING[]={{72.4f,-334,8.2f},{56.5f,-334,8.1f},{72.4f,-334,-13},{56.4f,-334,-13.2f}};
    static bool imported(){static const bool is=[]{const char* c=std::getenv("SECOND_SEA_LIGHTHOUSE");return c&&*c;}();return is;}
    static constexpr V GATE={0,-186,-24};       // offset of the submerged lock

    // ---- Lighthouse ------------------------------------------------------
    // One battered octagon, set back twice under the crown. Every face carries
    // a single tall slot, and every corner a rib that runs past the cornice.
    static constexpr float FOOT=-298,HEAD=-172,WIDE=51.f,SLIM=34.f;
    static constexpr float TERRACE=80,STAIR=34;                      // half the width of the terrace, and of its steps
    static vector<P> eight(float apothem){return Builder::octagon(apothem,apothem*.585786f);}

    // The entrance, as wide as the steps that lead up to it: gilded double doors under a round copper Securis disc, between two
    // men of chromium, who carry on their long arms the lintel with the welcome on it, and the tower on that.
    static constexpr float PORTAL=-274,LINTEL=-302;                  // the tops of the whole, and of their hands
    static float bearer(V p){                                        // his feet at 0, his hands at 46
        using namespace sdf;
        const V m={abs(p.x),p.y,p.z};
        float d=blend(capsule(m,{1.9f,0,.2f},{2.1f,8.6f,.5f},1.15f,1.5f),capsule(m,{2.1f,8.6f,.5f},{1.9f,17,0},1.5f,2.1f),.6f);
        d=min(d,ellipsoid(m-V{2.0f,.7f,1.5f},{1.3f,.9f,2.6f}));
        d=blend(d,ellipsoid(p-V{0,18.4f,0},{3.6f,2.7f,2.5f}),1.2f);
        d=blend(d,ellipsoid(p-V{0,22,.1f},{3.1f,4.2f,2.2f}),1.2f);
        d=blend(d,ellipsoid(p-V{0,26.6f,.1f},{4.9f,3.6f,2.7f}),1.4f);
        d=blend(d,ellipsoid(m-V{2.0f,27.4f,1.9f},{2.2f,1.6f,1.1f}),.7f);
        d=blend(d,ellipsoid(m-V{4.8f,28.8f,0},{1.8f,2.0f,1.7f}),1.0f);
        d=blend(d,capsule(m,{4.9f,29,0},{5.3f,37,.7f},1.5f,1.1f),.8f);
        d=blend(d,capsule(m,{5.3f,37,.7f},{4.3f,44.6f,.6f},1.15f,.75f),.5f);
        d=blend(d,ellipsoid(m-V{4.3f,45.4f,.8f},{1.3f,.6f,1.8f}),.4f);
        d=blend(d,capsule(p,{0,29,0},{0,31.6f,.3f},1.35f,1.2f),.7f);
        return blend(d,ellipsoid(p-V{0,33.6f,.5f},{1.65f,2.3f,1.9f}),.4f);
    }
    static void doorway(Builder& b,V o,float k,float disc);
    void portal(Builder& b);                                         // in letters.h: it has a word to say
    // The map stores the surface as separate actors. Its opaque globe is
    // removed at export so the spinning optic remains visible in both cuts.
    void surface(const char* path){
        std::ifstream in(path);
        std::string tag;
        int count;
        if(!(in>>tag>>count)||tag!="coast1"||count<1||count>500000)
            throw std::runtime_error("Expected a Lighthouse coast1 export");
        Builder b(tower);
        constexpr Mat materials[]={STONE,BRONZE,BRASS,PORTHOLE};
        for(int i=0;i<count;i++){
            int kind;
            V v[3];
            if(!(in>>kind)||kind<0||kind>3)throw std::runtime_error("Invalid coast finish");
            for(V& p:v)
                if(!(in>>p.x>>p.y>>p.z)||!(dot(p,p)<1000000))
                    throw std::runtime_error("Invalid coast vertex");
            b.mat=materials[kind];b.id=kind==3?1:40;
            b.tri(v[0],v[1],v[2]);
        }
        // Close the missing wall surfaces behind the exterior posts.
        b.mat=STONE;b.id=200;b.O={.65f,0,-2.6f};
        b.prism(eight(45),-310,-160,.4f,38.f/45);
        b.prism(eight(39),-162,-157,.3f,33.f/39);
        b.prism(eight(50),-306,-303,.35f);
        b.prism(eight(49),-407,-303,.5f);
        // The set it comes from has no doors in it, only the wall. These are ours, on the landing, looking east.
        b.yaw(PI/2);doorway(b,{2.6f,-345.4f,49.2f},.62f,46);b.yaw(0);b.mat=STONE;b.id=200;
        // Landing below the four freestanding lamps on the stair approach.
        b.box(43,72,-346,-342,-13,13,.45f);
        b.mat=BRONZE;
        for(float x:{56.5f,71.1f})for(float z:{-10.5f,10.8f})
            b.box(x-1,x+1,-343,-339,z-1,z+1,.12f);
        island(b);
    }
    // The islet the stairs stand on, of basalt columns (owner, 2026-12-30). The map's two flights are a shell that ends
    // at the mean sea, and a trough of the storm lies two metres under that. Both are the same about MIDST. Along a
    // flight runs `a`, down to the sea, and across it `w`. Its last tread ends at a=FLIGHT, y=TREAD.
    static constexpr float MIDST=-2.285f,FLIGHT=26.15f,TREAD=-367.55f,RISE=.755f,RUN=1.61f;
    static float isle(P at){
        const P q={at.x,fabsf(at.y-MIDST)};const float a=(q.y-q.x)*.70710678f,w=(q.y+q.x)*.70710678f;
        // How far outside of tower and stairs, by their shadow on the ground from sixteen sides.
        static const auto reach=[]{std::array<float,17> r{};const P rim[]={{34.1f,73.5f},{42.5f,65.6f},{64.4f,43.8f},{69.6f,35.6f},{72.3f,27.f},{72.9f,23.f}};
            for(int k=0;k<17;k++){const P n={cosf(PI*k/16),sinf(PI*k/16)};r[k]=0;for(P p:rim)r[k]=max(r[k],dot(p,n));for(P p:eight(50))r[k]=max(r[k],dot(p,n));}return r;}();
        float out=-99;for(int k=0;k<17;k++)out=max(out,q.x*cosf(PI*k/16)+q.y*sinf(PI*k/16)-reach[k]);
        const float tread=TREAD+RISE/RUN*(FLIGHT-a),lee=ss(-10,45,q.x);           // low by the tower, where the craft goes down
        float y=mix(-373.f,-361.5f,lee)-.30f*max(0.f,out)-1.6f*max(0.f,out-16);
        if(out<0)y=w<56&&a>-28?min(-355.f,max(tread+1,-357.f)):-366.f;                               // up the gap between the stairs and the wall
        if(w>54&&w<78)y=min(y,tread-RISE/RUN*4-2);                                 // never through a step
        // It stands on the foundation, and behind and beside that on the head of the shaft. The way of the lock is free.
        const float in=min(min(84-fabsf(at.x),84-fabsf(at.y)),(146-fabsf(at.x)-fabsf(at.y))*.70710678f);float ground=-404+3.4f*in;
        if(at.x>64||at.y<-66)ground=max(ground,-436+4.2f*(108-max(max(fabsf(at.x),fabsf(at.y)),(fabsf(at.x)+fabsf(at.y))*.70710678f)));
        // A submerged shelf carries the two mapped rocks down to the casing.
        const float shelf=len(P{at.x+44,(at.y+69)*.72f});
        const float rim=max(-at.y,(fabsf(at.x)-at.y)*.70710678f);
        const float bed=min(-366.f-2.9f*max(0.f,shelf-15),-436.f+6.f*(109-rim));
        return max(min(y,ground),bed);
    }
    void island(Builder& b){
        // He goes on down under the water, on steps of the same measure.
        b.mat=STONE;b.id=40;
        for(int e:{-1,1}){
            const float r=.70710678f;b.O={0,0,MIDST};b.X={r,0,e*r};b.Z={r*-1,0,e*r};
            for(int k=1;k<=12;k++)b.box(56.6f,75.5f,-405,TREAD-RISE*k,FLIGHT+RUN*(k-1)-3,FLIGHT+RUN*k,.12f);
        }
        b.O={};b.yaw(0);b.mat=BASALT;
        #include "island.h"
        for(int i=0;i<2;i++){
            b.id=1090+i;
            for(const auto& f:rockFaces)b.tri(rocks[i][f[0]],rocks[i][f[1]],rocks[i][f[2]]);
        }
        // Columns half a metre thick, broken off at different heights.
        constexpr float SIDE=5.2f,GRID=1.25f;constexpr int W=156,H=176;const P corner={-86,-112};
        struct Top {float y;uint32_t id;};vector<Top> top(size_t(W+1)*(H+1));
        const auto site=[&](int i,int j){const uint32_t k=hash32(uint32_t(i+512)*73856093u^uint32_t(j+512)*19349663u);return std::pair<P,uint32_t>{{SIDE*(i+.15f+.7f*rnd(k)),SIDE*(j+.15f+.7f*rnd(k+1))},k};};
        for(int j=0;j<=H;j++)for(int i=0;i<=W;i++){
            const P p=corner+P{GRID*i,GRID*j};const int ci=int(floorf(p.x/SIDE)),cj=int(floorf(p.y/SIDE));float best=1e9f;P at;uint32_t id=0;
            for(int v=-1;v<2;v++)for(int u=-1;u<2;u++){const auto [q,k]=site(ci+u,cj+v);const float d=dot(q-p,q-p);if(d<best){best=d;at=q;id=k;}}
            const float swell=2.6f*sinf(at.x*.085f+1.3f)*sinf(at.y*.071f+.4f),broken=5.f*rnd(id+7)-3.6f;
            top[size_t(j)*(W+1)+i]={max(-440.f,min(isle(at)+swell+broken,isle(p)+2.2f)),id};
        }
        for(int j=0;j<H;j++)for(int i=0;i<W;i++){
            const Top *t=&top[size_t(j)*(W+1)+i],*n=t+W+1;if(max(max(t[0].y,t[1].y),max(n[0].y,n[1].y))<-438)continue;
            const P p=corner+P{GRID*i,GRID*j};b.id=1000+t->id%89;
            b.quad({p.x,t[0].y,p.y},{p.x,n[0].y,p.y+GRID},{p.x+GRID,n[1].y,p.y+GRID},{p.x+GRID,t[1].y,p.y});
        }
    }
    void shaft(bool imported=false){
        Builder b(tower);
        const float corner=1.0823922f,face=.41421356f;      // circumradius and half side of a unit octagon
        b.mat=STONE;b.id=40;
        // It stands as the lighthouse of Alexandria did: a square terrace of cut stone straight out of
        // the open sea, the eight-sided shaft on it, and a round lantern on top of that.
        const auto square=[](float h,float cut){return Builder::octagon(h,cut);};
        if(!imported){
            b.prism(square(TERRACE+5,7),-420,-377,2.f);b.prism(square(TERRACE+2,6),-378,-364,1.6f);b.prism(square(TERRACE,5),-366,-352.4f,1.4f);
            b.id=244;b.prism(square(TERRACE+3.2f,6),-357.5f,-352.8f,1.f);b.id=40;
            b.prism(eight(62),-354,-350,1.f);
        }
        for(int side=0;side<8;side++){
            // Piers that run on down into the dark.
            b.yaw(side*PI/4);b.id=60+side;
            b.box(-9,9,-900,side?-404.f:-604.f,60,side%2?78.f:86.f,2);
        }
        b.yaw(0);
        // The foundation is notched on the seaward side to take the pressure lock.
        auto notched=[&](float half,float cut,float y0,float y1){
            vector<P> back;for(P p:Builder::octagon(half,cut))back.push_back({p.x,min(p.y,10.f)});
            b.prism(back,y0,y1,1.5f);
            for(int s:{-1,1})b.box(min(s*58.f,s*(half-cut*.6f)),max(s*58.f,s*(half-cut*.6f)),y0,y1,6,half-4,1.5f);
        };
        b.prism(Builder::octagon(84,22),-900,-604,2);notched(84,22,-606,-440);
        b.prism(Builder::octagon(84,22),-432,-404,2);notched(90,24,-458,-436);
        if(imported)return;
        // The landing: broad steps from the door down into the water, as wide as a launch is long, between
        // two walls with bollards on them. Boats tie up at these.
        b.mat=STONE;b.id=152;
        for(int k=0;k<11;k++)b.box(-STAIR,STAIR,-420,-352.5f-3.4f*k,TERRACE-6,TERRACE+5+5.6f*k,.4f);
        for(int e:{-1,1}){
            const float a=e*STAIR,c=e*(STAIR+9);
            // Each wall is one smooth slope down into the water, and at its foot stands a bollard.
            b.X={0,0,1};b.Z={-1,0,0};b.id=244;const float T=TERRACE;b.slab({{T-4,-420},{T+66,-420},{T+66,-366},{T+54,-361},{T+12,-342},{T-4,-342}},min(-a,-c),max(-a,-c));b.yaw(0);
            b.id=248;b.box((a+c)/2-5,(a+c)/2+5,-344,-332.6f,T-1,T+9,.9f);
            b.lathe({{3.4f,-368},{3.4f,-354},{2.5f,-353},{2.5f,-350},{3.9f,-349},{3.9f,-347},{0,-345.6f}},20,{(a+c)/2,0,T+50});b.id=152;
            // On its head a lamp as tall as a man, a bright cylinder in a dark cage with a stepped hood.
            {const V o={(a+c)/2,-332.6f,TERRACE+4};b.mat=BRONZE;b.id=0;b.lathe({{4.f,0},{4.f,1.6f},{3.2f,2.2f},{3.2f,3.6f},{2.6f,4}},24,o);b.lathe({{3.3f,17.6f},{3.7f,18.2f},{3.7f,19.6f},{2.7f,20.2f},{2.7f,21.6f},{1.6f,22.4f},{1.2f,25},{0,26.4f}},24,o);
                for(int k=0;k<6;k++){const float f=TAU*(k+.5f)/6;b.tube({o+V{3.1f*sinf(f),3.4f,3.1f*cosf(f)},o+V{3.1f*sinf(f),18,3.1f*cosf(f)}},.36f,.36f,5);}
                b.mat=PORTHOLE;b.id=1;b.lathe({{2.4f,3.8f},{2.5f,4.6f},{2.5f,17.2f},{2.3f,17.8f}},20,o);b.mat=STONE;b.id=152;}
        }
        // It breathes for the city: on every corner of the terrace a great cowl draws in the clean air
        // of the surface, with louvres in its mouth, and sends it down the shaft.
        for(int e=0;e<4;e++){
            b.yaw(PI/4+e*PI/2);const float r=TERRACE*1.4142f-20;
            b.O=b.Z*r;b.mat=STONE;b.id=248;b.prism(Builder::octagon(14,5),-353,-341,1.2f);b.prism(Builder::octagon(11.5f,4),-342,-336,1.f);
            vector<V> neck={{0,-338,0},{0,-320,0}};for(int k=1;k<=7;k++){const float a=PI/2*k/7;neck.push_back({0,-320+11*sinf(a),11*(1-cosf(a))});}neck.push_back({0,-309,16});
            b.mat=BRONZE;b.id=77;b.tube(neck,7.f,12.6f,24);
            b.tube({{0,-338,0},{0,-333,0}},9,9,24);
            {vector<V> lip;for(int k=0;k<=28;k++)lip.push_back({12.4f*sinf(TAU*k/28),-309+12.4f*cosf(TAU*k/28),17});b.id=0;b.tube(lip,1.1f,-1,8);}
            b.mat=IRON;b.id=0;for(int k=0;k<28;k++){const float a=TAU*k/28,c=TAU*(k+1)/28;b.tri({0,-309,14},{12*sinf(c),-309+12*cosf(c),14},{12*sinf(a),-309+12*cosf(a),14});}
            b.mat=BRONZE;b.id=170;for(int k=-3;k<=3;k++){const float y=3.3f*k,w=sqrtf(12*12-y*y);b.quad({-w,-309+y-1.1f,17.4f},{w,-309+y-1.1f,17.4f},{w,-309+y+1.f,15.2f},{-w,-309+y+1.f,15.2f});}
            b.O={};
        }
        // Base storey: pale patinated panels between heavy ribs.
        b.yaw(0);b.mat=STONE;b.id=100;
        b.prism(eight(54),-352,FOOT,1.f);
        b.prism(eight(59),-352,-347.6f,.9f);b.prism(eight(56.4f),-326.6f,-324.4f,.5f);// the great ledge, rounded like a rope
        b.id=244;b.prism(eight(57.4f),FOOT-9,FOOT-6.6f,.6f);for(int k=0;k<6;k++){const float f=PI*(k+.5f)/6;b.prism(eight(57.2f+4.2f*sinf(f)),FOOT-6.8f+1.5f*k,FOOT-5.f+1.5f*k,.5f);}b.id=100;
        for(int side=0;side<8;side++){
            b.yaw(side*PI/4);b.O={};
            const float w=54*face;
            if(side){
                b.mat=BRONZE;b.id=110+side;b.box(-w+4.4f,w-4.4f,-346.4f,-328,52,55.2f,.4f);
                // A sun rising out of the sea, in flat rays.
                for(int k=0;k<7;k++){
                    const float a=PI*(k+.5f)/7,g=.115f;P q={cosf(a),sinf(a)};
                    const float l=min((w-5.6f)/max(.02f,abs(q.x)),16.4f/max(.02f,q.y));
                    b.slab({{q.x*4.6f,-345.4f+q.y*4.6f},{l*cosf(a-g),-345.4f+min(16.4f,l*sinf(a-g))},{l*cosf(a+g),-345.4f+min(16.4f,l*sinf(a+g))}},55,55.8f);
                }
                b.mat=STONE;b.id=248;for(int s:{-1,1})b.box(min(s*(w-4.6f),s*(w-3.2f)),max(s*(w-4.6f),s*(w-3.2f)),-347,-327,52,56.4f,.3f);
            }
            b.yaw((side+.5f)*PI/4);b.mat=STONE;b.id=240+side;
            const float c=54*corner;b.box(-4.4f,4.4f,-352,-322,c-8,c+1.8f,.9f);b.box(-2.6f,2.6f,-352,FOOT+1,c-8,c+3.0f,.8f);
        }
        b.yaw(0);b.O={};portal(b);
        // The shaft: eight leaning faces, each with its slot, eight leaning ribs.
        for(int side=0;side<8;side++){
            const float len=b.lean(side*PI/4,WIDE,FOOT,SLIM,HEAD),w0=WIDE*face,w1=SLIM*face,slot=4.1f,y0=side?11.f:PORTAL-FOOT+24,y1=len-28;
            b.mat=STONE;b.id=200+side;
            for(int s:{-1,1})b.slab({{s*slot,0},{s*w0,0},{s*w1,len},{s*slot,len}},-8,0);
            b.box(-slot-.1f,slot+.1f,0,y0,-8,0,.1f);b.box(-slot-.1f,slot+.1f,y1,len,-8,0,.1f);
            // Raised frame, stepped once, and a keystone over it.
            for(int s:{-1,1}){
                b.box(min(s*slot,s*(slot+1.5f)),max(s*slot,s*(slot+1.5f)),y0-1.6f,y1+1.6f,-3,1.1f,.3f);
                b.box(min(s*(slot+1.4f),s*(slot+2.7f)),max(s*(slot+1.4f),s*(slot+2.7f)),y0-3,y1+3,-3,.55f,.25f);
            }
            b.box(-slot-2.7f,slot+2.7f,y0-3,y0-.2f,-3,1.6f,.3f);b.box(-slot-2.7f,slot+2.7f,y1+.2f,y1+3,-3,1.2f,.3f);
            // The tower breathes for the city below: under the crown every face has a grille of bronze louvres.
            {const float a=y1+5.2f,c=len-3.2f,w=8.f;b.mat=BRONZE;b.id=170+side;b.box(-w,w,a,c,-3,.25f,.1f);
                for(int s:{-1,1})b.box(min(s*w,s*(w+1.5f)),max(s*w,s*(w+1.5f)),a-1,c+1,-3,1.8f,.3f);
                b.box(-w-1.5f,w+1.5f,a-1.5f,a,-3,1.8f,.3f);b.box(-w-1.5f,w+1.5f,c,c+1.5f,-3,1.8f,.3f);b.box(-.6f,.6f,a,c,-3,1.7f,.2f);
                const int n=6;for(int k=0;k<n;k++){const float y=mix(a,c,(k+.5f)/n),t=(c-a)/n*.36f;b.quad({-w,y-t,1.9f},{w,y-t,1.9f},{w,y+t,.3f},{-w,y+t,.3f});b.quad({-w,y-t-.35f,.2f},{w,y-t-.35f,.2f},{w,y-t,1.9f},{-w,y-t,1.9f});}}
            
            // Glazing at the back of the slot, behind a bronze ladder.
            const int rows=12;
            for(int r=0;r<rows;r++){
                const float a=mix(y0,y1,r/float(rows)),c=mix(y0,y1,(r+1)/float(rows));
                b.mat=WINDOW;b.id=1000+100*side+r;b.quad({-slot,a,-5.2f},{slot,a,-5.2f},{slot,c,-5.2f},{-slot,c,-5.2f});
                // a lattice of bronze stands before the light
                b.mat=BRONZE;for(int e:{-1,1})b.tube({{-slot*e,a,-3.6f},{slot*e,c,-3.6f}},.42f,.42f,5);
            }
            b.mat=BRONZE;b.box(-.35f,.35f,y0,y1,-5.4f,-4.1f,.1f);
            // Rib on the corner: a flat pier, a rounded nosing, a stepped cap.
            const float up=b.lean((side+.5f)*PI/4,WIDE*corner,FOOT,SLIM*corner,HEAD);
            b.mat=STONE;b.id=240+side;
            b.box(-4.6f,4.6f,0,up+1,-9,.9f,.6f);b.box(-2.7f,2.7f,-2,up+2.6f,-9,2.6f,.9f);
        }
        b.yaw(0);b.O={};b.mat=STONE;b.id=300;
        b.prism(eight(43),FOOT+4,HEAD-2,.1f,(SLIM-7.5f)/43);       // backing, never seen but through a joint
        b.id=244;b.prism(eight(SLIM+1),HEAD-4.6f,HEAD-2.8f,.6f);b.prism(eight(SLIM+3.2f),HEAD-2,HEAD+2.6f,1.f);
        // Setback: plain panels under a frieze of three chevron waves.
        const float ledge=-133,wall=30;
        b.prism(eight(wall-1),HEAD,ledge,.6f);b.prism(eight(wall+1.6f),HEAD+1,HEAD+5,.8f);b.prism(eight(wall+1.4f),ledge-3.6f,ledge+.8f,.9f);
        for(int side=0;side<8;side++){
            const float w=(wall-1)*face-2.8f;
            b.yaw(side*PI/4);b.mat=STONE;b.id=310+side;b.box(-w+1,w-1,HEAD+7,HEAD+18,wall-3,wall-.2f,.5f);
            for(int row=0;row<3;row++){
                b.mat=row==1?BRASS:BRONZE;b.id=320+row;
                const int teeth=4;const float y=HEAD+20.4f+4.3f*row,h=2.9f,t=1.5f;
                for(int k=0;k<teeth*2;k++){
                    const float x0=mix(-w,w,k/(2.f*teeth)),x1=mix(-w,w,(k+1)/(2.f*teeth)),a=k%2?h:0,c=k%2?0:h;
                    b.slab({{x0,y+a},{x1,y+c},{x1,y+c+t},{x0,y+a+t}},wall-1.6f,wall+.2f);
                }
            }
            b.yaw((side+.5f)*PI/4);b.mat=STONE;b.id=240+side;const float c=(wall-1)*corner;
            b.box(-2.7f,2.7f,HEAD,ledge+.4f,c-6,c+1.2f,.6f);b.box(-1.5f,1.5f,HEAD,ledge+1.6f,c-6,c+2.1f,.6f);
        }
        // Watch room: one square opening in every face, dark but for its lamp.
        b.yaw(0);b.O={};b.mat=STONE;b.id=340;
        b.prism(eight(19),ledge,-115,.2f);b.prism(eight(27.4f),ledge,ledge+3.2f,.6f);
        for(int side=0;side<8;side++){
            b.yaw(side*PI/4);b.mat=WINDOW;b.id=2000+side;b.quad({-7.4f,ledge+3,19.4f},{7.4f,ledge+3,19.4f},{7.4f,-117,19.4f},{-7.4f,-117,19.4f});
            b.yaw((side+.5f)*PI/4);b.mat=STONE;b.id=240+side;const float c=25.4f*corner;
            b.box(-3.6f,3.6f,ledge,-115,c-7,c,.5f);b.box(-1.7f,1.7f,ledge,-114,c-5,c+1.1f,.5f);
        }
        b.yaw(0);b.mat=STONE;b.id=360;
        b.prism(eight(27),-118,-113.4f,.8f);
        b.lathe({{23,-114},{23,-110.6f},{22.2f,-109.6f},{19.4f,-109.2f},{19.4f,-106.6f},{18.4f,-105.6f},{14.6f,-105},{0,-105}},56);
        b.mat=BRONZE;b.lathe({{12.4f,-105.4f},{12.4f,-103.8f},{10.8f,-102.6f},{7.6f,-101.4f},{6.4f,-100},{6.4f,FEET-.3f},{5.8f,float(FEET)},{0,float(FEET)}},40);
        b.yaw(0);
    }
    // The lamp: a globe of glass in a light cage, small enough to be carried.
    void lantern(){
        Builder b(tower);const float R=GLOBE;
        // A plain ball of ruby glass. Cup and cap are small, so nothing crosses
        // the band the beam leaves by.
        const float lip=1.27f;
        for(int s:{-1,1}){
            vector<P> cap;for(int i=0;i<=10;i++){const float f=mix(lip,PI/2,i/10.f);cap.push_back({(R+.35f)*cosf(f)+.01f,s*(R+.35f)*sinf(f)});}
            if(s<0)std::reverse(cap.begin(),cap.end());
            b.mat=BRONZE;b.lathe(cap,144);
            b.mat=BRASS;const float y=s*(R+.3f)*sinf(lip),r=(R+.3f)*cosf(lip);
            b.lathe({{r-.3f,y-.5f},{r+.55f,y-.5f},{r+.55f,y+.5f},{r-.3f,y+.5f},{r-.3f,y-.5f}},144,{},false);
        }
        b.mat=PANE;{vector<P> p;for(int i=0;i<=28;i++){const float f=mix(-lip,lip,i/28.f);p.push_back({R*cosf(f),R*sinf(f)});}b.lathe(p,96);}
        // The socket it rests in.
        b.mat=BRASS;b.lathe({{.1f,-R-3.5f},{1.5f,-R-3.2f},{2.0f,-R-2.3f},{1.7f,-R-1.7f},{3.4f,-R-.9f},{4.3f,-R-.1f},{4.0f,-R+.5f}},144);
        // A yoke from wrist to wrist, so it is carried and does not float.
        b.mat=BRONZE;{vector<V> bar;for(int i=0;i<=24;i++){const float f=mix(-1.f,1.f,i/24.f);bar.push_back({10.0f*f,-R-2.6f+.2f*(1-f*f),2.7f*f*f});}b.tube(bar,.62f,.62f,12);}
        // The flame, in the middle of the lens ball.
        b.k=.42f;b.mat=FLAME;b.lathe({{.1f,-4.2f},{1.6f,-3.2f},{2.1f,0},{1.6f,3.2f},{.1f,4.2f}},20);
    }
    // Upright on both feet, broad at the shoulder, wrapped from the waist and
    // tapering to the ankle, with both arms raised to the light.
    static float figure(V p){
        using namespace sdf;
        const V m={abs(p.x),p.y,p.z};
        const float u=clamp((p.y-FEET)/39);                          // ankle to waist
        const float r=2.9f+3.5f*ss(.04f,.80f,u)-1.7f*ss(.80f,1,u)+.8f*ss(.05f,0,u);
        const float a=atan2f(p.x,p.z),fold=(.34f*abs(sinf(a*5+p.y*.10f))+.14f*abs(sinf(a*13-p.y*.06f)))*ss(1.02f,.75f,u);
        float d=max(sqrtf(sq(p.x)+sq(p.z*1.12f))-r-fold,max(FEET-p.y,p.y+58))*.8f;
        // One knee eases the line of the wrap.
        d=blend(d,ellipsoid(p-V{1.7f,-78,2.6f},{2.5f,7,2.3f}),2.2f);
        d=blend(d,ellipsoid(p-V{0,-54,.2f},{4.7f,8,3.5f}),2.2f);                  // waist
        d=blend(d,ellipsoid(p-V{0,-44.4f,.2f},{7.0f,7.6f,4.6f}),3.f);              // rib cage
        d=blend(d,ellipsoid(m-V{3.2f,-41.2f,3.0f},{3.5f,2.7f,1.9f}),1.2f);
        d=blend(d,ellipsoid(m-V{8.1f,-38.4f,-.2f},{3.0f,2.9f,2.8f}),2.2f);
        // Arms: out at the elbow, then the forearms straight up to the globe.
        d=blend(d,capsule(m,{8.6f,-38,0},{12.6f,-27.4f,1.4f},2.35f,1.75f),1.6f);
        d=blend(d,capsule(m,{12.6f,-27.4f,1.4f},{10.3f,-14.4f,2.7f},1.75f,1.05f),.9f);
        d=blend(d,capsule(p,{0,-39,0},{0,-31.6f,.5f},2.2f,1.8f),1.4f);
        // Girdle.
        d=min(d,max(sqrtf(sq(p.x)+sq(p.z*1.10f))-5.5f,abs(p.y+59)-.95f)*.8f);
        return d;
    }
    // A hand laid along the glass: palm, four fingers and a thumb.
    static float hand(V p){
        using namespace sdf;
        const V m={abs(p.x),p.y,p.z};
        float d=blend(capsule(m,{10.45f,-15.4f,2.65f},{9.5f,-12.2f,2.9f},1.08f,.92f),ellipsoid(m-V{9.35f,-10.5f,3.2f},{.80f,1.9f,1.6f}),.7f);
        // A plain cuff, where forearm and hand were cast together.
        d=min(d,max(abs(sqrtf(sq(m.x-10.35f-.28f*(-15.f-m.y))+sq(m.z-2.67f))-1.15f)-.42f,abs(m.y+15.1f)-.85f)*.9f);
        for(int i=0;i<4;i++){
            const float z=2.0f+.80f*i,l=i==0?.86f:i==3?.80f:1.f;
            const V a={9.25f,-9.0f,z},k={10.55f,-9.0f+2.3f*l,z+.05f},t={11.75f,-9.0f+4.7f*l,z+.1f};
            d=blend(d,min(capsule(m,a,k,.43f,.39f),capsule(m,k,t,.38f,.28f)),.16f);
        }
        return blend(d,min(capsule(m,{9.0f,-11.2f,4.4f},{8.5f,-9.7f,5.7f},.5f,.42f),capsule(m,{8.5f,-9.7f,5.7f},{8.7f,-8.1f,6.6f},.42f,.3f)),.3f);
    }
    static float face(V p){
        using namespace sdf;
        // Head in its own frame: chin at 0, crown near 23, looking down the
        // light. Hard Deco planes, closed lids, long straight nose.
        V q=p-V{0,59,-34.6f};
        float s=sinf(.17f),c=cosf(.17f);
        q={q.x,q.y*c+q.z*s,q.z*c-q.y*s};
        float x=abs(q.x);V m={x,q.y,q.z};
        float skull=ellipsoid(q-V{0,13.2f,-.8f},{7.5f,10.2f,9});
        float jaw=ellipsoid(q-V{0,5.4f,2.2f},{5.1f,6,6});
        float d=blend(skull,jaw,4.5f);
        d=blend(d,ellipsoid(m-V{4.05f,8.7f,5.0f},{2.1f,2.7f,2.3f}),2.6f);
        // Brow ledge, sockets, then the lids set back into them.
        d=blend(d,sdf::slab(m-V{2.9f,13.7f,7.0f},{3.4f,.72f,1.5f},.55f),1.3f);
        d=carve(d,ellipsoid(m-V{3.15f,11.2f,8.9f},{2.25f,1.55f,2.0f}),1.1f);
        d=blend(d,ellipsoid(m-V{3.05f,11.0f,6.55f},{1.75f,1.2f,1.55f}),.35f);
        d=blend(d,capsule(m,{1.3f,10.35f,7.95f},{4.6f,10.55f,6.9f},.24f,.18f),.25f);
        float bridge=capsule(q,{0,13.4f,8.0f},{0,7.7f,10.5f},.85f,1.15f);
        d=blend(d,bridge,.9f);
        d=blend(d,ellipsoid(m-V{1.0f,7.4f,9.2f},{.85f,.8f,1.1f}),.6f);
        d=carve(d,capsule(m,{0,4.55f,8.75f},{1.9f,4.75f,7.9f},.2f,.12f),.3f);
        d=blend(d,ellipsoid(m-V{.7f,5.2f,8.0f},{1.35f,.62f,.95f}),.35f);
        d=blend(d,ellipsoid(q-V{0,3.85f,7.8f},{1.6f,.75f,1.0f}),.4f);
        d=blend(d,ellipsoid(q-V{0,1.2f,6.7f},{2.0f,1.7f,1.7f}),1.3f);
        // Stepped helm, cheek guards and crest.
        float helm=ellipsoid(q-V{0,14.8f,-1.9f},{9.3f,10.8f,10.2f});
        helm=max(helm,-(q.y-15.8f-.34f*x+.0f*(q.z)));
        float back=max(ellipsoid(q-V{0,12,-3.4f},{9.6f,16,8.8f}),q.z-1.4f);
        helm=min(helm,back);
        d=min(d,helm);
        d=min(d,sdf::slab(m-V{0,15.9f+.34f*x,6.1f-.095f*x*x},{8.6f,.55f,2.0f},.3f)*.85f);
        d=min(d,sdf::slab(m-V{7.9f,8.2f,1.2f},{.85f,8.8f,2.7f},.5f));
        d=min(d,sdf::slab(m-V{8.5f,7.0f,.4f},{.8f,6.6f,1.7f},.4f));
        for(int i=0;i<3;i++)
            d=min(d,ellipsoid(q-V{0,17.4f+i*1.9f,-1.7f-i*.8f},{.95f-.12f*i,9.6f,10.7f-i*.5f}));
        return d;
    }
    // One feather along a bent quill: a long leaf, raised at the rib, pointed.
    static void feather(Builder& b,V a,V m,V tip,float w,float thick,V front){
        const int n=14;V prev[3];vector<V> quill;
        for(int i=0;i<=n;i++){
            const float t=float(i)/n,s=1-t;
            const V mid=a*(s*s)+m*(2*s*t)+tip*(t*t),along=norm((m-a)*s+(tip-m)*t),side=norm(cross(along,front)),out=norm(cross(side,along));
            const float h=w*(.30f+.70f*ss(-.03f,.34f,t))*(1-powf(max(0.f,(t-.66f)/.34f),1.6f));
            const V cur[3]={mid-side*h,mid+out*(thick*(1-.55f*t)),mid+side*h},back=out*.55f;
            if(i){
                for(int k=0;k<2;k++){b.quad(prev[k],prev[k+1],cur[k+1],cur[k]);b.quad(prev[k+1]-back,prev[k]-back,cur[k]-back,cur[k+1]-back);}
                for(int k:{0,2})b.quad(prev[k],cur[k],cur[k]-back,prev[k]-back);
            }
            for(int k=0;k<3;k++)prev[k]=cur[k];
            if(t<.96f)quill.push_back(mid+out*(thick*(1-.55f*t)+.05f));
        }
        b.tube(quill,.30f,.12f,5);
    }
    void guardian(){
        Builder b(tower);
        b.mat=BRONZE;b.id=900;
        b.net(figure,{-17,-100,-9},{17,-13,9},.34f);
        b.net(hand,{6.5f,-17,0},{14,-2.5f,8.5f},.12f);b.net(hand,{-14,-17,0},{-6.5f,-2.5f,8.5f},.12f);
        // The head keeps the frame it was modelled in, at this scale.
        b.id=901;b.k=.35f;b.O={0,-33.6f-59*b.k,.5f+34.6f*b.k};
        b.net(face,{-12.5f,56,-51},{12.5f,96,-20},.36f);
        b.k=1;b.O={};
        // Keep the feathered silhouette close to the measured 36-unit span.
        b.X.x=.83f;
        // Two wings leave the small of her back, swell past the shoulders and
        // close above the globe.
        for(int s:{-1,1}){
            auto q=[&](float x,float y,float z){return V{s*x,y,z};};
            const V front={.16f*s,0,1};               // each lies on the next like a slate, thick at the rib
            const float root[][2]={{3.2f,-49},{3.8f,-52.5f},{4.3f,-55.6f},{4.7f,-58.4f},{4.9f,-61},{4.8f,-63.4f}};
            const float bend[][2]={{21,-15},{25,-19},{28,-24},{30,-30},{30.6f,-37},{29.6f,-44}};
            const float tips[][2]={{3.0f,43.4f},{7.0f,34},{10.6f,24.4f},{13.6f,13.6f},{16.0f,2},{17.2f,-10}};
            for(int j=0;j<6;j++){b.id=910+j;feather(b,q(root[j][0],root[j][1],-3.6f-j*.45f),q(bend[j][0],bend[j][1],-17.f+j*.2f),q(tips[j][0],tips[j][1],-4.4f-j*.9f),2.35f-.05f*j,.95f,front);}
            // Coverts, in two shorter ranks that overlap like tiles.
            for(int j=0;j<6;j++){b.id=930+j;
                const V a=q(3.4f+.35f*j,-50.f-2.4f*j,-2.9f-j*.2f);
                feather(b,a,a+q(9.6f+.9f*j,12.5f+.8f*j,-6),a+q(13.6f+.5f*j,33.f-1.6f*j,-7.f),1.9f,.80f,front);}
            for(int j=0;j<6;j++){b.id=950+j;
                const V a=q(3.2f+.35f*j,-51.f-2.3f*j,-2.2f-j*.2f);
                feather(b,a,a+q(6.f+.6f*j,7.f+.5f*j,-3),a+q(9.6f+.6f*j,19.f-.9f*j,-4.4f),1.7f,.72f,front);}
        }
    }
    // ---- The transit lock ------------------------------------------------
    static vector<P> arch(float half,float spring,float rise,float base,int n=24){
        vector<P> p={{0,spring}};
        p.push_back({half,base});
        for(int i=0;i<=n;i++){float a=PI*i/n;p.push_back({half*cosf(a),spring+rise*sinf(a)});}
        p.push_back({-half,base});p.push_back(p[1]);         // and back along the foot, or a wedge stays open under the middle
        return p;
    }
    void gate(){
        Builder b(tower);b.O=GATE;
        const float z=GATE_Z,h=GATE_HALF,spring=GATE_SPRING,rise=30,floor=SEA-34;
        // Opening cut from the facade: vertical strips above the arch line.
        auto wall=[&](float half,float top,float z0,float z1,float open,float openRise){
            const int n=40;
            for(int i=0;i<n;i++){
                float a=-half+2*half*i/n,c=-half+2*half*(i+1)/n;
                auto lip=[&](float x){float u=abs(x)/open;return u>=1?floor:spring+openRise*sqrtf(max(0.f,1-u*u));};
                float la=lip(a),lc=lip(c);
                if(abs(a)<open&&abs(c)>=open)lc=spring;
                if(abs(c)<open&&abs(a)>=open)la=spring;
                if(la>=top&&lc>=top)continue;
                b.quad({a,la,z1},{c,lc,z1},{c,top,z1},{a,top,z1});
                b.quad({a,la,z0},{c,lc,z0},{c,lc,z1},{a,la,z1});
            }
            for(int s:{-1,1}){
                float x=s*half;
                b.quad({x,floor,s>0?z1:z0},{x,floor,s>0?z0:z1},{x,top,s>0?z0:z1},{x,top,s>0?z1:z0});
                b.quad({s*open,floor,z0},{s*open,floor,z1},{s*open,spring,z1},{s*open,spring,z0});
            }
            // Where the opening goes up through the top there is no lid: it would lie across the vault.
            const float bare=spring+openRise>top?open*sqrtf(1-sq((top-spring)/openRise)):0;
            if(bare>0)for(int s:{-1,1})b.quad({min(s*bare,s*half),top,z1},{max(s*bare,s*half),top,z1},{max(s*bare,s*half),top,z0},{min(s*bare,s*half),top,z0});
            else b.quad({-half,top,z1},{half,top,z1},{half,top,z0},{-half,top,z0});
        };
        // Ziggurat gatehouse. Each layer is taller, narrower and further back.
        b.mat=STONE;b.id=800;
        wall(66,-300,z-60,z-7,h+15,rise+13);
        b.id=801;wall(57,-286,z-60,z-3.5f,h+11,rise+10);
        b.id=802;wall(48,-272,z-60,z,h+6.5f,rise+6);
        b.box(-38,38,-273,-263,z-60,z-3,1);b.box(-27,27,-264,-255,z-60,z-6.5f,1);b.box(-15,15,-256,-247,z-60,z-10,1);
        // Fluted pylons on both sides, crowned with a stepped lamp housing.
        for(int s:{-1,1}){
            for(int k=0;k<3;k++){
                float x=s*(43.2f+k*6.2f);
                b.mat=STONE;b.id=810+k;
                b.box(x-1.9f,x+1.9f,floor,-281.f-k*9,z-8,z+2.6f-k*1.3f,.6f);
                b.box(x-1,x+1,floor,-276.f-k*9,z-8,z+1.7f-k*1.3f,.5f);
            }
            b.mat=BRONZE;b.box(s*61.f-4.6f,s*61.f+4.6f,-352,-349,z-8,z+1.8f,.4f);
        }
        // Bronze archivolt, two mouldings, and a sunburst keystone.
        auto moulding=[&](float half,float up,float w,float z0,float z1,Mat mat){
            b.mat=mat;b.id=830;
            const int n=36;P last,lastIn;
            for(int i=0;i<=n+2;i++){
                float a=i==0?0:i==n+2?PI:PI*(i-1)/n;
                P p={half*cosf(a),spring+up*sinf(a)},q={(half+w)*cosf(a),spring+(up+w)*sinf(a)};
                if(i==0||i==n+2){p.y=floor;q.y=floor;}
                if(i){
                    b.quad({last.x,last.y,z1},{lastIn.x,lastIn.y,z1},{q.x,q.y,z1},{p.x,p.y,z1});
                    b.quad({lastIn.x,lastIn.y,z1},{lastIn.x,lastIn.y,z0},{q.x,q.y,z0},{q.x,q.y,z1});
                    b.quad({last.x,last.y,z0},{last.x,last.y,z1},{p.x,p.y,z1},{p.x,p.y,z0});
                }
                last=p;lastIn=q;
            }
        };
        moulding(h+3.4f,rise+3.2f,3,z-2,z+2.2f,BRONZE);
        moulding(h,rise,2.2f,z-7,z-.6f,BRASS);
        for(int i=0;i<11;i++){
            float a=PI*(i+1)/12;P c={cosf(a),sinf(a)},n={-c.y,c.x};
            float r0=40,r1=i%2?47.f:54.f+4*ss(0,1,1-abs(i-5)/5.f);
            P o={0,spring-3};
            b.mat=i%2?BRONZE:BRASS;
            P p=o+c*r0,q=o+c*r1;
            if(q.y>-251||abs(q.x)>46)continue;
            b.slab({p-n*.7f,q-n*1.3f,q+c*1.6f,q+n*1.3f,p+n*.7f},z,z+1.1f);
        }
        b.mat=BRASS;
        for(int i=0;i<13;i++){
            float a=PI*(i+.5f)/13;
            b.ball({(h+4.9f)*cosf(a),spring+(rise+4.7f)*sinf(a),z+2.3f},.62f,8);
        }
        // Tunnel: ribbed barrel vault with a floor of black water.
        b.mat=TUNNEL;b.id=840;
        const int n=28;
        for(int k=0;k<9;k++){
            float z1=z-2-k*9,z0=z1-9;
            for(int pass=0;pass<2;pass++){
                float R=pass?h-1.6f:h+.6f,za=pass?z1-3.4f:z1,zb=pass?z1-5.8f:z0;
                b.mat=pass?BRONZE:TUNNEL;
                for(int i=0;i<n;i++){
                    float a=PI*i/n,c=PI*(i+1)/n;
                    V p={R*cosf(a),spring+(rise-(pass?1.6f:0))*sinf(a),0},q={R*cosf(c),spring+(rise-(pass?1.6f:0))*sinf(c),0};
                    b.quad({p.x,p.y,za},{p.x,p.y,zb},{q.x,q.y,zb},{q.x,q.y,za});
                    if(pass){
                        V e={p.x*1.07f,p.y+.9f,0},g={q.x*1.07f,q.y+.9f,0};
                        b.quad({p.x,p.y,za},{q.x,q.y,za},{g.x,g.y,za},{e.x,e.y,za});
                    }
                }
                for(int s:{-1,1}){
                    b.quad({s*R,floor,za},{s*R,floor,zb},{s*R,spring,zb},{s*R,spring,za});
                    if(pass)b.quad({s*R,floor,za},{s*R,spring,za},{s*R*1.07f,spring,za},{s*R*1.07f,floor,za});
                }
            }
        }
        // It ends in a wall as wide as the opening, which closes the gap round the vault
        // too, and goes down into the bed.
        b.mat=TUNNEL;b.slab(arch(h+7,spring,rise+7,floor-12),z-84,z-83);
        // Back wall: a second, closed inner door with a great wheel.
        b.mat=BRONZE;
        for(int i=0;i<12;i++){
            float a=TAU*i/12;P c={cosf(a),sinf(a)},m={-c.y,c.x};P o={0,-318};
            b.slab({o+c*3-m*.6f,o+c*19-m*1.5f,o+c*19+m*1.5f,o+c*3+m*.6f},z-83,z-81);
        }
        // Pressure lamps: three amber on the left pylon, a red on the right.
        for(int i=0;i<3;i++){
            b.mat=BRONZE;b.lathe({{2.7f,-2},{2.7f,2.6f},{2,3.4f}},16,{-52.4f,-337.f+i*17,z+2.2f});
            b.mat=PILOT;b.id=i;b.ball({-52.4f,-337.f+i*17,z+3.4f},1.9f,14);
            b.mat=BRONZE;b.lathe({{2.7f,-2},{2.7f,2.6f},{2,3.4f}},16,{52.4f,-337.f+i*17,z+2.2f});
            b.mat=PILOT;b.id=3+i;b.ball({52.4f,-337.f+i*17,z+3.4f},1.9f,14);
        }
    }
    void leaf(Mesh& mesh,int s){
        // One pressure door, 7 units thick, half of the arch. Local x runs
        // from the meeting stile at 0 out to the jamb.
        Builder b(mesh);
        const float h=GATE_HALF+3,spring=GATE_SPRING,rise=32,floor=SEA-34;
        b.mat=DOOR;b.id=s>0;
        auto outline=[&](float in,float inset){
            vector<P> p={{s*(h*.5f),spring-10}};
            p.push_back({s*in,floor});p.push_back({s*(h-inset),floor});
            for(int i=0;i<=14;i++){float a=PI*.5f*i/14;p.push_back({s*max(in,(h-inset)*cosf(a)),spring+(rise-inset)*sinf(a)});}
            p.push_back(p[1]);                               // and back along the edge where the leaves meet
            return p;
        };
        b.slab(outline(.25f,0),-3.5f,2.2f);
        b.mat=BRONZE;
        b.box(min(s*.2f,s*2.6f),max(s*.2f,s*2.6f),floor,spring+rise-1.6f,-3.6f,3.7f,.4f);
        for(int k=0;k<6;k++){
            float y=floor+9+k*13.2f;
            float reach=(h-3)*(y<spring?1.f:sqrtf(max(0.f,1-sq((y-spring)/rise))));
            b.box(min(s*2.f,s*reach),max(s*2.f,s*reach),y,y+2.1f,2,3.4f,.35f);
            b.mat=BRASS;
            for(int i=0;i<7;i++){float x=mix(5.f,reach-2,i/6.f);if(x<reach)b.ball({s*x,y+1.05f,3.4f},.55f,8);}
            b.mat=BRONZE;
        }
        // Fan of raised ribs. Closed, the two leaves complete one sunburst.
        b.mat=BRASS;
        for(int i=0;i<7;i++){
            float a=PI*.5f*(i+.35f)/7;P c={s*cosf(a),sinf(a)},m={-c.y,c.x};P o={0,spring-4};
            float r1=27;
            b.slab({o+c*8-m*.35f,o+c*r1-m*.9f,o+c*(r1+1.4f),o+c*r1+m*.9f,o+c*8+m*.35f},2,3.2f);
        }
    }
    // The bathysphere is a round ball, measured from its middle: a cast hull with
    // round windows in short necks, a round hatch, and lamps set close against it.
    static constexpr float HULL=24;
    static constexpr V LAMP[2]={{13.6f,14.4f,18.4f},{-13.6f,14.4f,18.4f}},SEEK={0,-19.3f,19.5f};
    void bathysphere(){
        Builder b(pod);const float R=HULL;
        b.mat=BRONZE;b.id=901;b.ball({},R,96);
        // Stand on the hull: x to the right, z up it, y out of it.
        auto on=[&](float lon,float lat){
            const V out={sinf(lon)*cosf(lat),sinf(lat),cosf(lon)*cosf(lat)},side=abs(out.y)>.95f?V{1,0,0}:norm(cross({0,1,0},out));
            b.O={};b.X=side;b.Y=out;b.Z=cross(side,out);};
        // The two halves meet in a low flange, and every seam is riveted.
        auto seam=[&](float lon,float lat,float r,int rivets){
            on(lon,lat);b.mat=BRASS;b.lathe({{R-.4f,-r},{R+.55f,-r*.8f},{R+.55f,r*.8f},{R-.4f,r}},96);
            for(int i=0;i<rivets;i++){const float a=TAU*(i+.5f)/rivets;for(int s:{-1,1}){const float h=s*(r+1.2f),q=sqrtf(R*R-h*h)+.05f;b.ball({q*sinf(a),h,q*cosf(a)},.42f,6);}}
        };
        seam(0,PI/2,1.5f,44);
        // A round window: a turned neck, a ring of bolts, thick glass.
        auto window=[&](float lon,float lat,float r,uint32_t id,int bolts){
            on(lon,lat);const float h=sqrtf(R*R-sq(r+2.6f));
            b.mat=BRONZE;b.id=902;b.lathe({{r+2.6f,h-1},{r+2.6f,h+1.6f},{r+2.1f,h+2.2f}},48);
            b.mat=BRASS;b.lathe({{r+2.2f,h+2},{r+2.f,h+3.1f},{r+1,h+3.6f},{r+.2f,h+3.3f},{r-.2f,h+2.3f}},48);
            for(int i=0;i<bolts;i++){const float a=TAU*(i+.5f)/bolts;b.ball({(r+1.6f)*sinf(a),h+3.3f,(r+1.6f)*cosf(a)},.5f,7);}
            b.mat=PORTHOLE;b.id=id;{vector<P> dome;for(int i=0;i<=6;i++){const float q=1-i/6.f;dome.push_back({(r+.1f)*q,mix(max(h+3.2f,R+1.9f),h+2.3f,q*q)});}b.lathe(dome,36);}   // clear of the hull behind it
        };
        window(0,.02f,9.6f,7,14);window(1.12f,.05f,4.4f,9,9);window(-1.12f,.05f,4.4f,9,9);
        // The hatch over the crew, bolted down from outside, with its wheel.
        on(0,1.42f);b.mat=BRONZE;b.id=903;b.lathe({{8.f,R-2.f},{8.f,R-.2f},{6.8f,R+.5f},{0,R+1.1f}},40);
        b.mat=BRASS;for(int i=0;i<10;i++){const float a=TAU*i/10;b.ball({7.1f*sinf(a),R+.35f,7.1f*cosf(a)},.5f,7);}
        b.lathe({{2.6f,R+1.8f},{3.1f,R+2.1f},{2.6f,R+2.4f},{2.1f,R+2.1f},{2.6f,R+1.8f}},24);
        // Three fish over the round door, side by side, with their mouths wide open.
        for(int k:{-1,0,1}){
            on(k*.40f,k?.70f:.76f);b.mat=BRASS;b.id=905;b.Z=b.Z*1.22f;                       // taller than they are wide
            b.lathe({{3.3f,R-1.5f},{3.5f,R+.6f},{2.9f,R+1.9f},{2.5f,R+2.7f},{2.9f,R+3.4f},{2.7f,R+3.9f},{2.0f,R+3.7f},{1.7f,R+2.8f}},24);
            b.mat=IRON;b.lathe({{1.7f,R+2.8f},{1.5f,R+1.2f},{0,R+.9f}},16);b.mat=BRASS;
            for(int e:{-1,1}){b.ball({e*2.7f,R+1.6f,-1.5f},.85f,8);
                b.slab({{e*3.0f,R+.2f},{e*4.7f,R+1.6f},{e*4.4f,R+.1f},{e*4.9f,R-.8f},{e*3.1f,R-.9f}},-.35f,.35f);}
            for(int q=0;q<4;q++)b.tube({{0,R+2.0f-.5f*q,-2.8f-.55f*q},{0,R+3.4f-.8f*q,-4.0f-.9f*q}},.5f,.22f,5);
        }
        // Lamps, low against the hull. `Dive` lights the water in front of them.
        auto light=[&](V at,V look,float r,uint32_t id){
            b.O={};b.yaw(0);look=norm(look);const V in=norm(at)*(R-1);
            b.mat=IRON;b.tube({in,at-look*1.6f},r*.62f,r*.5f,10);
            b.O=at-look*3;b.Y=look;b.X=norm(cross(look,V{0,.3f,1}));b.Z=cross(b.X,b.Y);
            b.mat=BRASS;b.lathe({{0,-.4f},{r*.7f,-.2f},{r,1.2f},{r,2.4f},{r*1.16f,2.6f},{r*1.16f,3.1f},{r*.9f,3.2f}},24);
            b.mat=PORTHOLE;b.id=id;b.lathe({{r*.94f,2.9f},{r*.5f,3.3f},{0,3.5f}},20);
        };
        light(LAMP[0],{.18f,.02f,1},2.5f,1);light(LAMP[1],{-.18f,.02f,1},2.5f,1);light(SEEK,{0,-.72f,.7f},3.3f,8);
        // Two ducted screws behind, and the runners it sits on in the lock.
        for(int s:{-1,1}){
            on(PI+s*.62f,-.12f);b.mat=BRONZE;b.id=904;b.lathe({{5.4f,R-3},{5.8f,R+1},{5.6f,R+3.6f},{5,R+3.6f},{4.9f,R-1}},32);
            // Four bronze blades, twisted from the root out and thin at the tip, on a hub.
            b.mat=BRASS;b.lathe({{1.3f,R-2.5f},{1.3f,R+2.f},{.7f,R+3.1f},{0,R+3.3f}},20);
            for(int k=0;k<4;k++){
                constexpr int N=6;V front[N+1][2],back[N+1][2];
                for(int i=0;i<=N;i++){
                    const float u=i/float(N),r=1.f+3.75f*u,wide=mix(.62f,.78f,sinf(PI*u))*(1-.45f*u*u*u),turn=mix(1.05f,.38f,u),thick=mix(.26f,.06f,u);
                    for(int e=0;e<2;e++){const float a=TAU*k/4+(e?wide:-wide)*.72f*mix(1.f,.8f,u),y=R+1.4f+(e?1:-1)*.72f*wide*r*sinf(turn)*.75f;const V p={r*sinf(a),y,r*cosf(a)};front[i][e]=p+V{0,thick,0};back[i][e]=p-V{0,thick,0};}
                }
                for(int i=0;i<N;i++){b.quad(front[i][0],front[i][1],front[i+1][1],front[i+1][0]);b.quad(back[i][0],back[i+1][0],back[i+1][1],back[i][1]);
                    for(int e:{0,1})b.quad(front[i][e],front[i+1][e],back[i+1][e],back[i][e]);}
                b.quad(front[N][0],front[N][1],back[N][1],back[N][0]);
            }
        }
        b.O={};b.yaw(0);b.mat=IRON;
        for(int s:{-1,1}){b.tube({{s*9.f,-24.4f,-11},{s*9.f,-25.4f,-7},{s*9.f,-25.4f,7},{s*9.f,-24.4f,11}},1.2f,1.2f,8);
            for(int k:{-1,1})b.tube({{s*8.5f,-21,k*6.f},{s*9.f,-25,k*6.f}},1.1f,1.1f,7);}
    }
    // The cradle it waits in, inside the lock. From the sill on there is nothing under it.
    void cradle(){
        Builder b(line);const Track& t=track();const float from=24,to=60;
        auto on=[&](float s,float x,float y){const Track::Stand q=t.stand(s);return q.at+q.x*x+q.y*(y-Track::DROP);};
        for(int s:{-1,1}){
            b.mat=BRASS;b.id=910;b.tube({on(from,s*9.f,-1.3f),on(to,s*9.f,-1.3f)},1.35f,1.35f,7);
            b.mat=IRON;b.id=911;b.tube({on(from,s*9.f,-4.6f),on(to,s*9.f,-4.6f)},1.6f,1.6f,7);
            for(float q:{from+3,(from+to)/2,to-3})b.tube({on(q,s*9.f,-4.6f),on(q,s*11.f,-30)},1.6f,2.0f,7);
        }
        for(float q=from+2;q<to;q+=8)b.tube({on(q,-10,-4),on(q,10,-4)},1.1f,1.1f,5);
    }
    void optic(){
        // A ball of cast glass just inside the ruby one, with six round
        // bull's-eyes about its waist. Their rings are shaded, not modelled:
        // see glassPanel(), which lights one only while it faces the lens.
        Builder b(lens);b.mat=LENS;vector<P> p;
        for(int i=0;i<=48;i++){const float f=PI*(i/48.f-.5f);p.push_back({max(0.f,LENS_BALL*cosf(f)),LENS_BALL*sinf(f)});}
        b.lathe(p,144);
    }
    // ---- The shaft ---------------------------------------------------------
    // The tower stands alone in open water, on a shaft that men built. Its own foundation ends a
    // little under the surface and falls away on every side. Shared with the surf in sea.h.
    static float reef(P p){const float r=len(p);return r<96?-376.f:-376-9*(r-96);}
    // The entrance shaft: eight sides of cut stone with ribs up its corners, a ring round it every few
    // fathoms and lamps between them, down to its stepped foot on the floor of the crater. In front
    // it is open for the lock, and below that the bathysphere goes down beside it.
    static constexpr float CASING=112,RINGS[]={-612,-664,-760,-856,-952};
    void casing(){
        Builder b(rock);b.mat=STONE;b.id=70;const float c=CASING,k=c*.41421356f,under=-606,crown=-436,foot=-1130;
        b.prism(eight(c),foot,under,2);
        // Round the lock: a cheek on either side and a back.
        const float in=64,cut=c+k-in;
        for(int s:{-1,1}){vector<P> side={{in,cut},{c,k},{c,-k},{in,-cut}};if(s<0){for(P& p:side)p.x=-p.x;std::reverse(side.begin(),side.end());}b.prism(side,under-2,crown,2);}
        b.prism({{-in,-66},{in,-66},{in,-cut},{k,-c},{-k,-c},{-in,-cut}},under-2,crown,2);
        for(int side=0;side<8;side++){
            b.yaw((side+.5f)*PI/4);b.id=60+side;const float out=c*1.0823922f;const bool front=side==0||side==7;
            b.box(-6,6,foot,front?under:crown+7,out-14,out+5,1.5f);b.box(-3,3,foot,front?under:crown+3,out-14,out+8,1);
        }
        b.yaw(0);b.id=248;
        for(float y:RINGS){b.prism(eight(c+15),y-9,y,1.6f);b.prism(eight(c+8),y-17,y-8,1.6f);}
        b.id=70;b.prism(eight(c+22),foot,-1006,3);b.prism(eight(c+44),foot,-1026,3);
        for(int side=0;side<8;side++){
            b.yaw(side*PI/4);
            for(size_t i=0;i+1<std::size(RINGS);i++){
                const float y=RINGS[i]-34;
                b.mat=BRONZE;b.id=9;b.box(-5.4f,5.4f,y-13,y+13,c-2,c+1.6f,.8f);b.mat=GLOW;b.id=9;b.box(-3.2f,3.2f,y-11,y+11,c-1,c+2.2f,.3f);}
        }
        b.yaw(0);
    }
    // ---- Bell buoy -------------------------------------------------------
    static constexpr float BUOY=15.5f;            // world units per solver metre
    void bell(){
        Builder b(buoy);const float k=BUOY;
        auto cyl=[&](std::initializer_list<P> list,Mat mat,int seg=40,bool sm=false){
            vector<P> p;for(P q:list)p.push_back({q.x*k,q.y*k});b.mat=mat;b.lathe(p,seg,{},sm);
        };
        cyl({{0,-.62f},{.62f,-.62f},{.84f,-.42f},{.92f,-.2f},{.92f,.12f},{.86f,.18f}},HULLRED);
        cyl({{.95f,-.04f},{.98f,0},{.95f,.05f}},IRON);
        cyl({{.86f,.18f},{.80f,.21f},{0,.21f}},IRON);
        for(int i=0;i<4;i++){
            float a=PI/4+i*PI/2;V u={sinf(a),0,cosf(a)};float c=PI/4+(i+1)*PI/2;V v={sinf(c),0,cosf(c)};
            auto R=[&](V d,float r,float y){return d*(r*k)+V{0,y*k,0};};
            b.mat=IRON;
            b.tube({R(u,.70f,.18f),R(u,.30f,1.92f)},.046f*k,.036f*k,8);
            for(float y:{.55f,1.15f,1.75f}){float r=mix(.70f,.30f,(y-.18f)/1.74f);b.tube({R(u,r,y),R(v,r,y)},.024f*k,.024f*k,6);}
            b.tube({R(u,.61f,.55f),R(v,.475f,1.15f)},.017f*k,.017f*k,5);
            b.tube({R(v,.61f,.55f),R(u,.475f,1.15f)},.017f*k,.017f*k,5);
        }
        cyl({{0,1.90f},{.36f,1.90f},{.38f,1.95f},{.36f,2.0f},{0,2.0f}},HULLRED);
        cyl({{.10f,2.0f},{.10f,2.06f},{.13f,2.07f},{.13f,2.10f}},BRONZE,24);
        cyl({{.115f,2.08f},{.115f,2.27f},{.07f,2.33f},{0,2.35f}},PILOT,24,true);
        // Cast bronze bell. Its tongue is a separate body.
        cyl({{.27f,1.02f},{.285f,1.05f},{.22f,1.18f},{.17f,1.42f},{.13f,1.52f},{.03f,1.56f},{.03f,1.76f}},BRONZE,36,true);
        b.mat=IRON;b.tube({{.24f*k,1.95f*k,0},{.25f*k,2.75f*k,0}},.013f*k,.008f*k,5);
        Builder t(tongue);t.mat=IRON;
        t.tube({{0,0,0},{0,-.5f*k,0}},.02f*k,.02f*k,6);t.ball({0,-.53f*k,0},.07f*k,14);
    }
    // ---- Ice and boats ---------------------------------------------------
    // Winter in the North Atlantic: floes some four to fourteen metres across, with snow on them,
    // broken edges, and a pressed-up ridge here and there. The water is at y = 0 of each.
    static float crags(V q,int octaves){float s=0,a=1;for(int o=0;o<octaves;o++,a*=.5f,q=V{q.z*2.03f+7,q.x*2.03f,q.y*2.03f+3})s+=a*(1-2.6f*fabsf(noise3(q)));return s;}
    void winter(){
        for(int k=0;k<4;k++){
            Builder b(floe[k]);b.mat=STONE;b.id=790;const uint32_t id=k*977+31;const float own=37.f*k+11;
            // It broke along straight lines, and has rubbed its corners off on others since.
            constexpr int SIDES=9;P side[SIDES];float far[SIDES];
            for(int i=0;i<SIDES;i++){const float a=TAU*(i+.8f*(rnd(hash32(id+i))-.5f))/SIDES;side[i]={sinf(a),cosf(a)};far[i]=38+11*rnd(hash32(id+i+50));}
            const auto edge=[&](P w){float r=0;for(int i=0;i<SIDES;i++)r+=powf(max(0.f,dot(w,side[i]))/far[i],14.f);return powf(r,-1/14.f)+1.3f*crags({w.x*2.6f,own,w.y*2.6f},3)-.6f;};
            // Snow in drifts, a rim pushed up where floes grind together, and a ridge of tilted blocks where it was pressed.
            const float a=TAU*rnd(hash32(id+90)),off=22*(rnd(hash32(id+91))-.5f);const P go{sinf(a),cosf(a)},out{go.y,-go.x};
            const auto high=[&](P p,float in){
                const float l=dot(p,go),v=dot(p,out)-off-7*noise3({l*.045f,own,3}),long_=ss(.25f,-.10f,noise3({l*.05f,7,own}))*ss(2,10,in),bell=expf(-sq(v/5.5f))*long_;
                float y=4.5f+1.3f*noise3({p.x*.045f,own,p.y*.045f})+.4f*noise3({p.x*.15f,own,p.y*.15f})+.9f*ss(4.5f,1,in)*(.5f+.5f*noise3({p.x*.2f,9,p.y*.2f}));
                if(bell>.02f){const float x_=l/5.2f+.6f*noise3({p.x*.11f,1,p.y*.11f}),z_=v/4.1f+.6f*noise3({p.x*.11f,5,p.y*.11f});const uint32_t one=hash32(uint32_t(int(floorf(x_)))*7919u+uint32_t(int(floorf(z_)))*104729u+id);
                    y+=bell*(1.5f+7*sq(rnd(one))+3.4f*(fract(x_)-.5f)*(rnd(one+1)-.5f)*2+3.4f*(fract(z_)-.5f)*(rnd(one+2)-.5f)*2);}
                return y;};
            constexpr int N=176,TOP=42,WALL=13,L=TOP+WALL;vector<V> p(size_t(N)*(L+1)),nm(p.size());
            for(int i=0;i<N;i++){const float t=TAU*i/N;const P w{sinf(t),cosf(t)};const float r=edge(w),rim=high(w*r,0);
                for(int j=0;j<=L;j++){V& o=p[size_t(j)*N+i];
                    if(j<=TOP){const float u=1-powf(1-j/float(TOP),1.35f);const P q=w*(r*u);o={q.x,high(q,r*(1-u)),q.y};}
                    // Down the side: broken above, a notch where the swell licks at it, and a foot under water before it draws in.
                    else{const float d=(j-TOP)/float(WALL),y=mix(rim,-20.f,powf(d,1.5f)),x=r-1.9f*expf(-sq((y-.4f)/1.3f))+3.4f*ss(-.5f,-5,y)-13*ss(-8,-20,y)+.9f*crags({w.x*5,y*.16f+own,w.y*5},3)*ss(0,.15f,d);o={w.x*x,y,w.y*x};}
                }}
            const auto at=[&](int i,int j){return size_t(j)*N+(i+N)%N;};
            for(int j=0;j<=L;j++)for(int i=0;i<N;i++){const V d=cross(p[at(i,min(L,j+1))]-p[at(i,max(0,j-1))],p[at(i+1,j)]-p[at(i-1,j)]);nm[at(i,j)]=dot(d,d)>1e-9f?norm(d):V{0,1,0};}
            for(int j=0;j<L;j++)for(int i=0;i<N;i++){const auto a_=at(i,j),c=at(i+1,j),d=at(i+1,j+1),e=at(i,j+1);if(j)b.smoothTri(p[a_],p[c],p[d],nm[a_],nm[c],nm[d]);b.smoothTri(p[a_],p[d],p[e],nm[a_],nm[d],nm[e]);}
        }
    }
    // Snow and ice float wherever there is room: not at the steps, not at the buoy.
    struct Floe {V at;float size,turn;int kind;};
    static const vector<Floe>& floes(){
        static const vector<Floe> all=[]{
            vector<Floe> v;
            for(uint32_t i=0;i<900&&v.size()<64;i++){
                const float a=TAU*rnd(hash32(i*13+5)),r=175+1500*powf(rnd(hash32(i*17+6)),.8f),size=.36f+1.05f*sq(rnd(hash32(i*19+7)));const V at={r*sinf(a),SEA,r*cosf(a)};
                bool room=!(fabsf(at.x)<170+50*size&&at.z>0&&at.z<900)&&len(P{at.x-MOORED.x,at.z-MOORED.z})>170;
                for(const Floe& f:v)room&=len(P{at.x-f.at.x,at.z-f.at.z})>62*(size+f.size);
                if(room)v.push_back({at,size,TAU*rnd(hash32(i*23+8)),int(i%4)});
            }
            return v;}();
        return all;
    }
    enum Afloat {BERG,TOOTH};
    struct Hull {V at;float turn;int kind;float size,tall;};
    // One small berg drifts down on the lighthouse, and knocks against its terrace: score.py has the clang.
    static constexpr float KNOCK=38.8f,KNOCKED=-TERRACE-104;
    static vector<Hull> afloat(float t){
        const float go=t-30;
        return {{{-5200,SEA,-6400},.4f,BERG,900,330},{{7000,SEA,-7600},2.1f,BERG,900,330},{{-1450+5*go,SEA,-900},1.2f,TOOTH,240,120},
            {{KNOCKED-15*max(0.f,KNOCK-t)-3.5f*(1-expf(-max(0.f,t-KNOCK)*.9f)),SEA,34},2.6f-.9f*(1-expf(-fabsf(t-KNOCK)/22)),TOOTH,240,120},
        };
    }
    void bergs(){
        // An iceberg: broken faces, a leaning top, and blue where it has only just broken.
        auto berg=[&](Mesh& m,float r,float h,uint32_t q){
            Builder b(m);b.mat=STONE;b.id=791;const int n=17,rows=7;
            auto at=[&](int i,int k){i%=n;const float v=k/float(rows),a=TAU*i/n,j=rnd(hash32(q+i*13+k*101)),g=rnd(hash32(q+i*7));
                const float high=h*(.45f+.55f*sq(.5f+.5f*cosf(a-.8f))+.20f*(g-.5f)),l=r*(1-.62f*powf(v,1.7f))*(.78f+.34f*g+.13f*(j-.5f));
                return V{l*sinf(a)+.12f*h*v,mix(-.12f*h,high,v)+.05f*h*(j-.5f)*(k>0),.62f*l*cosf(a)};};
            // The great faces are where it broke. On them: ledges, flutes that the melt has cut, and the notch of the swell.
            V mid;for(int i=0;i<n;i++)mid+=at(i,rows)/float(n);
            constexpr int FINE=9,TOP=10;const int N=n*FINE,M=rows*FINE,L=M+TOP;vector<V> p(size_t(N)*(L+1)),nm(p.size());
            const auto ridge=[](V q,int octaves){float s=0,a=1;for(int o=0;o<octaves;o++,a*=.5f,q=V{q.z*2.03f+7,q.x*2.03f,q.y*2.03f+3})s+=a*(1-2.6f*fabsf(noise3(q)));return s;};
            for(int j=0;j<=L;j++)for(int i=0;i<N;i++){
                V o;if(j<=M){const float u=i/float(FINE),v=j/float(FINE);const int a=int(u),k=min(rows-1,int(v));const float x=u-a,y=v-k;o=mix(mix(at(a,k),at(a+1,k),x),mix(at(a,k+1),at(a+1,k+1),x),y);}
                else{const float u=i/float(FINE);const int a=int(u);o=mix(mix(at(a,rows),at(a+1,rows),u-a),mid,(j-M)/float(TOP));}
                const V w=o*(1/r),out=norm(V{o.x-.12f*h*max(0.f,o.y)/h,.5f*max(0.f,o.y)*(j>M?6.f:.6f),o.z*1.6f});const float above=ss(-.02f*h,.10f*h,o.y);
                const float big=ridge(w*2.3f+V{float(q),0,0},4),flute=ridge(V{w.x*9,w.y*1.3f,w.z*9},2),cut=expf(-sq(o.y/(.035f*h)));
                p[size_t(j)*N+i]=o+out*(r*(.055f*big+.013f*flute*above-.05f*cut))+V{0,.05f*h*ridge(w*3.1f+V{5,float(q),0},3)*above*(j>M?1.f:.6f),0};
            }
            const auto id=[&](int i,int j){return size_t(j)*N+(i+N)%N;};
            for(int j=0;j<=L;j++)for(int i=0;i<N;i++){const V d=cross(p[id(i,min(L,j+1))]-p[id(i,max(0,j-1))],p[id(i+1,j)]-p[id(i-1,j)]);nm[id(i,j)]=dot(d,d)>1e-9f?norm(d)*(j<=M&&dot(d,p[id(i,j)]-V{0,p[id(i,j)].y,0})<0?-1.f:d.y<0&&j>M?-1.f:1.f):V{0,1,0};}
            for(int j=0;j<L;j++)for(int i=0;i<N;i++){const auto a=id(i,j),c=id(i+1,j),d=id(i+1,j+1),e=id(i,j+1);b.smoothTri(p[a],p[c],p[d],nm[a],nm[c],nm[d]);b.smoothTri(p[a],p[d],p[e],nm[a],nm[d],nm[e]);}
            // Most of it is under water, and there it is wider before it is narrower.
            for(int j=0;j<6;j++)for(int i=0;i<N;i++){
                auto low=[&](int i,int j){const V o=p[id(i,0)];const float v=j/6.f,k=1+.22f*sinf(PI*min(1.f,1.3f*v))-.45f*v*v;return V{o.x*k,o.y-1.05f*h*v,o.z*k};};
                const V a=low(i,j+1),c=low(i+1,j+1),d=low(i+1,j),e=low(i,j);const auto out=[&](V q){return norm(V{q.x,-.1f*h,q.z});};
                b.smoothTri(a,c,d,out(a),out(c),out(d));b.smoothTri(a,d,e,out(a),out(d),out(e));}
        };
        berg(vessel[BERG],450,310,17);berg(vessel[TOOTH],118,105,71);
    }
    // ---- The drowned city ------------------------------------------------
    // A city built to be sung to. Its towers are ranks of round pipes with
    // arched mouths, its halls are ribbed like baleen, and everything steps up
    // around one great glass bell. Ground at y = 0, camera looking down -Z.
    // UVs are in world units along a wall so the shader can lay out storeys.
    struct Block {P at;float half,height;uint32_t id;int kind;};
    enum {PIPES,BALEEN,DOME,DECO,SITE};            // a site is kept free for something of its own: rapture.h, landmarks.h
    static constexpr V MOORED={-1012,SEA,746};     // the buoy, on the left of the storm
    static constexpr P HEART=Rapture::at(Rapture::ARCADIA);        // the glass bell, in plan
    static constexpr V COLOSSUS={168,0,-300},COLOSSUS_LAMP={168,86,-222};   // the statue, and the light at its feet; see sights.h
    static constexpr float PLINTH=106;
    // The last tower on the east edge of the shelf, where the picture ends. It is as far off
    // as the names are, or it would slide across them when the lens draws back.
    static constexpr V SPIRE={1210,-6,-60};
    static constexpr float BELL=190;               // its radius
    static const vector<Block>& plan(){
        static const vector<Block> blocks=[]{
            vector<Block> v;RNG r{40417};
            v.push_back({HEART,BELL+26,330,0,DOME});
            for(const Rapture::Site& q:Rapture::sites())v.push_back({q.at,q.half,0,0,SITE});
            auto add=[&](P at,float half,float height,int kind){
                for(auto& b:v)if(max(abs(b.at.x-at.x),abs(b.at.y-at.y))<b.half+half+12)return false;
                if(Rapture::lava(at)<half+16||Rapture::lane(at,half,height+Rapture::ground(at)))return false;
                // One avenue stays open, straight up to the bell.
                if(at.y>HEART.y&&abs(at.x-HEART.x)<half+52)return false;
                // Nobody builds over the edge, or on the steep of the mountain.
                float low=1e9f,high=-1e9f;for(int i=0;i<8;i++){const float g=Rapture::ground(at+P{sinf(TAU*i/8),cosf(TAU*i/8)}*(half*1.3f));low=min(low,g);high=max(high,g);}
                if(low<-60||high-low>150)return false;
                v.push_back({at,half,height,hash32(v.size()*977+13),kind});return true;
            };
            // Hand-placed: high on either side, low before the bell, and a few great glass domes.
            add({-1330,-640},70,520,DECO);add({-250,-650},74,520,PIPES);add({-1090,-800},84,540,DECO);
            add({-150,-190},50,250,BALEEN);add({-1230,-420},74,470,PIPES);
            add({200,-150},44,120,DOME);add({900,-580},58,330,DECO);
            add({150,-900},70,300,BALEEN);add({790,-1010},76,330,DECO);add({-1330,-240},60,330,PIPES);
            add({276,-1372},112,330,DOME);add({-930,-1360},108,240,DOME);add({-330,-1330},104,236,DOME);add({1080,-1450},112,250,DOME);
            // Then house by house, close together, over all of the three miles.
            for(int i=0;i<6500;i++){
                P at={r(Rapture::WEST,Rapture::EAST),r(Rapture::NORTH,20)};
                float half=r(24,58),q=r();
                // The skyline is a valley: heights rise with distance from the bell.
                const float away=ss(420,1300,abs(at.x-HEART.x+120)),back=ss(-700,-1500,at.y),d=1750-at.y;
                float height=r(70,150)+q*(60+330*max(away,.55f*back))*(.35f+.65f*q);
                const float kind=r(),most=r();
                const int is=kind<.40f?DECO:kind<.68f?PIPES:kind<.84f?BALEEN:DOME;
                if(is==DOME)height=min(height,half*2.3f);
                // Nothing here is as tall as the scrapers, and nothing stands before a name.
                height=min(height,(.62f+.16f*most)*(735-.030f*d));
                height=min(height,Rapture::cap(at,half)-Rapture::ground(at));if(height<44)continue;
                add(at,half,height,is);
            }
            return v;
        }();
        return blocks;
    }
    // Small houses in the gaps between the others, after all of those, so that none of them moves. They keep out from
    // under the names, off the lava, the lanes and the avenue, clear of the galleries, and leave the ground free where the tail
    // comes down and Jack walks through the tunnels.
    static const vector<Block>& infill(){
        static const vector<Block> blocks=[]{
            const vector<Block>& old=plan();const auto pipes=tubes();vector<Block> v;RNG r{71993};
            auto taken=[](const vector<Block>& all,P at,float half,float gap){for(const Block& b:all)if(max(abs(b.at.x-at.x),abs(b.at.y-at.y))<b.half+half+gap)return true;return false;};
            for(int i=0;i<20000;i++){
                const P at={r(Rapture::WEST,Rapture::EAST),r(-1700,360)};const float half=r(11,21),tall=r(),kind=r(),stand=Rapture::ground(at);
                if(at.x>-340&&at.x<380&&at.y>-780&&at.y<-400)continue;
                if(abs(at.y-Rapture::DECK_SOUTH-20)<half+34)continue;                 // the side of the Olympian stays in view
                if(taken(old,at,half,7)||taken(v,at,half,9)||Rapture::lava(at)<half+14)continue;
                if(at.y>HEART.y&&at.y<20&&abs(at.x-HEART.x)<half+52)continue;
                float low=1e9f,high=-1e9f;for(int k=0;k<4;k++){const float g=Rapture::ground(at+P{sinf(TAU*k/4),cosf(TAU*k/4)}*(half*1.3f));low=min(low,g);high=max(high,g);}
                if(low<-60||high-low>60)continue;
                float height=min(half*(3.5f+8*sq(tall)),Rapture::cap(at,half)-stand);
                for(const auto& t:pipes){const P a={t[0].x,t[0].z},u=P{t[1].x,t[1].z}-a,w=at-a;const float q=clamp((u.x*w.x+u.y*w.y)/(u.x*u.x+u.y*u.y));
                    if(len(w-u*q)<half*1.5f+12)height=min(height,min(t[0].y,t[1].y)-stand-22);}
                if(Rapture::lane(at,half,height+stand))height=min(height,130-stand);
                if(height<34)continue;
                v.push_back({at,half,height,hash32(uint32_t(i)*977+4001),kind<.72f?DECO:PIPES});
            }
            return v;}();
        return blocks;
    }
    // Surface of revolution with UVs measured along the wall.
    static void turn(Builder& b,const vector<P>& prof,int seg,V at){
        float R=prof[0].x;
        for(size_t k=1;k<prof.size();k++){
            P a=prof[k-1],c=prof[k],d=c-a;float l=len(d)+1e-9f;P s={d.y/l,-d.x/l};
            for(int i=0;i<seg;i++){
                float f=TAU*i/seg,g=TAU*(i+1)/seg;V u={sinf(f),0,cosf(f)},v={sinf(g),0,cosf(g)},up={0,1,0};
                V p0=at+u*a.x+up*a.y,p1=at+v*a.x+up*a.y,p2=at+v*c.x+up*c.y,p3=at+u*c.x+up*c.y;
                V n=u*s.x+up*s.y,q=v*s.x+up*s.y;
                b.smoothTri(p0,p1,p2,n,q,q,{f*R,a.y},{g*R,a.y},{g*R,c.y});
                b.smoothTri(p0,p2,p3,n,q,n,{f*R,a.y},{g*R,c.y},{f*R,c.y});
            }
        }
    }
    // One pipe: a banded shaft, a rounded cap and an arched mouth that glows.
    static void pipe(Builder& b,V at,float r,float h,uint32_t id,int seg,bool speaks){
        b.id=id;b.mat=CITY;turn(b,{{r,0},{r,h}},seg,at);
        b.mat=CONCRETE;
        turn(b,{{r*1.07f,h-1.5f},{r*1.07f,h+1.5f},{r*.97f,h+r*.34f},{r*.76f,h+r*.72f},{r*.42f,h+r*.98f},{0,h+r*1.08f}},seg,at);
        turn(b,{{r*1.09f,0},{r*1.09f,h*.055f+4},{r,h*.055f+7}},seg,at);
        if(!speaks)return;
        // The mouth, a third of the way up, cut on the side that faces the avenue.
        float y=h*.19f+6,w=r*.50f,t=r*1.75f;
        vector<P> arch={{0,y+t*.5f},{-w,y},{w,y},{w,y+t}};
        for(int i=1;i<8;i++){float a=PI*i/8;arch.push_back({w*cosf(a),y+t+w*1.25f*sinf(a)});}
        arch.push_back({-w,y+t});arch.push_back({-w,y});
        for(P& p:arch)p.x+=at.x;
        b.mat=BEACON;b.slab(arch,at.z+r*.70f,at.z+r*1.02f);
        // Its lips.
        b.mat=CONCRETE;b.box(at.x-w*1.5f,at.x+w*1.5f,y-r*.20f,y,at.z+r*.7f,at.z+r*1.22f,.5f);
    }
    // A rank: concentric rings of pipes that step down from the centre.
    static void rank(Builder& b,V at,float half,float height,uint32_t id,int seg){
        const float p=half*.36f;
        pipe(b,at,p*1.12f,height,id,seg,true);
        for(int ring=1;ring<=2;ring++){
            int n=ring==1?6:10;float R=ring==1?p*1.72f:half*1.04f,q=ring==1?p*.80f:p*.56f;
            for(int i=0;i<n;i++){
                float a=TAU*(i+(ring==2?.5f:0))/n;
                // Heights follow a scale, not chance, so each rank reads as an instrument.
                float step=powf(.84f,float((i*5+int(id%3))%n)*(ring==1?.55f:.42f));
                float h=height*(ring==1?.80f:.50f)*step;
                pipe(b,at+V{R*sinf(a),0,R*cosf(a)},q,h,hash32(id+ring*31+i),max(8,seg-4*ring),cosf(a)>.15f);
            }
        }
        b.mat=CONCRETE;b.id=id;
        turn(b,{{half*1.42f,0},{half*1.42f,9},{half*1.34f,13},{half*1.30f,13},{0,14}},24,at);
    }
    // A skyscraper of the thirties: a broad foot, setbacks, piers that run up past them, and a
    // crown of fins with light between them. `fine` is how much of it can be seen from here.
    static void deco(Builder& b,P at,float w,float h,uint32_t id,int fine){
        const float step[][2]={{1,.40f},{.80f,.63f},{.62f,.82f},{.44f,.94f}};float y=0;
        auto walls=[&](float x,float z,float y0,float y1){
            b.mat=DECO_WALL;const P c[]={{-x,z},{x,z},{x,-z},{-x,-z}};float u=0;
            for(int i=0;i<4;i++){const P p=c[i]+at,q=c[(i+1)%4]+at;const float l=len(q-p);if(i==2&&!fine){u+=l;continue;}
                if(b.walls)b.walls->push_back({b.to({p.x,y0,p.y}),b.dir({(q.x-p.x)/l,0,(q.y-p.y)/l}),l,y1-y0,u,y0,b.id,i==0&&y0==0});
                b.tri({p.x,y0,p.y},{q.x,y0,q.y},{q.x,y1,q.y},{u,y0},{u+l,y0},{u+l,y1});b.tri({p.x,y0,p.y},{q.x,y1,q.y},{p.x,y1,p.y},{u,y0},{u+l,y1},{u,y1});u+=l;}
            b.mat=CONCRETE;b.box(at.x-x,at.x+x,y1-1,y1+3,at.y-z,at.y+z,.8f);};
        b.id=id;b.mat=CONCRETE;b.box(at.x-w*1.16f,at.x+w*1.16f,0,h*.035f+5,at.y-w*1.16f,at.y+w*1.16f,1.2f);
        const float deep=.80f+.20f*rnd(id+3);
        for(int i=0;i<4;i++){
            const float x=w*step[i][0],z=x*deep,top=h*step[i][1];b.id=hash32(id+i);walls(x,z,y,top);b.mat=CONCRETE;b.id=id;
            const int n=fine?3-i/2:1;for(int k=0;k<=n;k++){const float c=(2.f*k/n-1)*x*.86f,up=top+h*(.030f-.012f*abs(2.f*k/n-1));b.box(at.x+c-w*.045f,at.x+c+w*.045f,y,up,at.y+z-1,at.y+z+w*.06f,.4f);
                if(fine)for(int e:{-1,1})b.box(at.x+(e>0?x-1:-x-w*.06f),at.x+(e>0?x+w*.06f:1-x),y,up,at.y+c*deep-w*.045f,at.y+c*deep+w*.045f,.4f);}
            y=top;}
        const float x=w*.26f;b.box(at.x-x,at.x+x,y,h,at.y-x*deep,at.y+x*deep,.8f);
        for(int k=-1;k<=1;k++)b.box(at.x+k*x*.8f-w*.035f,at.x+k*x*.8f+w*.035f,y,h*(1.02f-.02f*abs(k)),at.y+x*deep-1,at.y+x*deep+w*.10f,.4f);
        b.mat=BEACON;for(int e:{-1,1})b.box(at.x+e*x*.4f-w*.05f,at.x+e*x*.4f+w*.05f,y+h*.006f,h*.985f,at.y+x*deep,at.y+x*deep+w*.03f,.2f);
        b.mat=IRON;b.id=0;b.tube({{at.x,h,at.y},{at.x,h+w*.55f,at.y}},w*.03f,w*.01f,5);
    }
    // The air scrapers are houses like that, only as tall as the sea allows. Beside each, a shaft
    // of glass and rings of lamps, in which bathyspheres go straight up from the street.
    static void scrapers(Builder& b){
        for(size_t i=0;i<std::size(Rapture::SCRAPER);i++){
            const Rapture::Scraper& s=Rapture::SCRAPER[i];
            const float top=Rapture::over(s),crown=top-s.half*.62f;deco(b,s.at,s.half,crown,hash32(uint32_t(i)*61+5),2);
            // Wings at its feet, and a lantern in the crown.
            for(int e:{-1,1})deco(b,s.at+P{e*s.half*1.18f,s.half*.18f},s.half*.36f,crown*(.46f+.05f*float(i%3)),hash32(uint32_t(i)*61+9+e),1);
            b.mat=GLOW;b.id=i%2?12:9;for(float y:{.945f,.965f,.985f})b.tube({{s.at.x-s.half*.30f,crown*y,s.at.y+s.half*.36f},{s.at.x+s.half*.30f,crown*y,s.at.y+s.half*.36f}},1.5f,1.5f,6);
            b.id=13;b.ball({s.at.x,top-3,s.at.y},3,8);
            hoist(b,{s.at.x+(i%2?1:-1)*s.half*.98f,0,s.at.y+s.half*1.32f},crown*.60f,uint32_t(i));
        }
    }
    static void hoist(Builder& b,V o,float high,uint32_t seed,float r=13,bool deep=false){
        b.mat=TUBE;b.id=deep?804:803;b.tube({o,o+V{0,high,0}},r,r,12);
        b.mat=IRON;b.id=0;for(int k=0;k<4;k++){const float a=TAU*(k+.5f)/4;const V e={r*1.05f*sinf(a),0,r*1.05f*cosf(a)};b.tube({o+e,o+e+V{0,high,0}},1.1f,1.1f,4);}
        const int n=max(3,int(high/34));
        for(int i=0;i<=n;i++){const float y=high*i/n;vector<V> ring;for(int k=0;k<=12;k++)ring.push_back(o+V{r*1.12f*sinf(TAU*k/12),y,r*1.12f*cosf(TAU*k/12)});b.mat=IRON;b.id=0;b.tube(ring,1.7f,1.7f,5);
            if(!deep){b.mat=GLOW;b.id=9;for(int e:{-1,1})b.ball(o+V{e*r*.8f,y+4,r*.95f},1.7f,6);}}
        b.mat=CONCRETE;b.id=773;b.box(o.x-r*1.5f,o.x+r*1.5f,high,high+7,o.z-r*1.5f,o.z+r*1.5f,1);
        b.mat=GLOW;b.id=14;b.ball(o+V{0,high*(.2f+.6f*rnd(seed*7+3)),0},5,10);          // someone is on the way
    }
    // A transit tube: round, of glass, from one house to the next, with rings to hold it and lamps along it.
    static void transit(Builder& b,V a,V c,uint32_t id){
        const V go=c-a;const float l=sqrtf(dot(go,go)),r=6.5f;const int n=max(3,int(l/20));vector<V> p;for(int i=0;i<=n;i++){const float u=float(i)/n;p.push_back(a+go*u-V{0,l*.035f*4*u*(1-u),0});}
        b.mat=TUBE;b.id=id;b.tube(p,r,r,10);b.mat=IRON;b.id=0;const V x=go/l,z=norm(cross(x,V{0,1,0})),y=cross(z,x);
        for(int i=0;i<=n;i++){vector<V> ring;for(int k=0;k<=10;k++)ring.push_back(p[i]+(z*cosf(TAU*k/10)+y*sinf(TAU*k/10))*(r*1.10f));b.tube(ring,1.1f,1.1f,4);}
        if(id==804)return;
        b.mat=GLOW;b.id=14;for(int i=0;i<n;i++)b.ball((p[i]+p[i+1])*.5f+(z.z>0?z:z*-1)*(r*.9f)+V{0,1,0},1.3f,6);
    }
    // Which houses the tubes join: tall neighbours, two to a house at most.
    static vector<std::array<V,2>> tubes(){
        const auto& v=plan();vector<int> used(v.size());vector<std::array<V,2>> out;
        for(size_t i=0;i<v.size();i++)for(size_t k=i+1;k<v.size();k++){
            const Block &a=v[i],&c=v[k];if(!a.id||!c.id||a.kind==DOME||c.kind==DOME||min(a.height,c.height)<170||used[i]>1||used[k]>1)continue;
            const P go=c.at-a.at;const float l=len(go),gap=l-a.half-c.half;if(gap<34||gap>150||a.at.y>-430||c.at.y>-430)continue;
            const P d=go/l,from=a.at+d*(a.half*.45f),to=c.at-d*(c.half*.45f);const float low=max(Rapture::ground(a.at),Rapture::ground(c.at)),y=low+min(a.height,c.height)*(.34f+.26f*rnd(a.id^c.id));
            // Not across the avenue, and not where the bathyspheres go about.
            if((from.x-HEART.x)*(to.x-HEART.x)<0&&max(from.y,to.y)>HEART.y)continue;
            if(y>290&&y<450&&max(from.y,to.y)>-790&&min(from.y,to.y)<-540)continue;
            if(y+9>min(Rapture::cap(from,14),min(Rapture::cap(to,14),Rapture::cap((from+to)*.5f,40))))continue;
            bool clear=true;for(size_t m=0;m<v.size()&&clear;m++)if(m!=i&&m!=k){const P w=v[m].at-from,u=to-from;const float q=clamp((u.x*w.x+u.y*w.y)/(u.x*u.x+u.y*u.y));clear=len(w-u*q)>v[m].half+9;}
            if(!clear)continue;
            used[i]++;used[k]++;out.push_back({V{from.x,y,from.y},V{to.x,y+(rnd(a.id+c.id)-.5f)*26,to.y}});
        }
        return out;}
    void metropolis(){
        auto land=[&](P at){return Rapture::ground(at);};
        Builder b(city);b.walls=&facades;
        for(const Block& k:plan()){
            if(!k.id)continue;
            RNG r{k.id};V at={k.at.x,0,k.at.y};const float w=k.half;
            // It stands on the ground there, on a footing that goes down to rock.
            const float stand=land(k.at);b.O={0,max(0.f,stand-4),0};
            if(b.O.y>2){b.mat=CONCRETE;b.id=k.id;turn(b,{{w*1.12f,-min(b.O.y+6,90.f)},{w*1.12f,1}},20,at);}
            if(k.kind==PIPES)rank(b,at,w*.78f,k.height,k.id,k.at.y>-900?18:k.at.y>-1500?12:8);
            else if(k.kind==DECO)deco(b,k.at,w*.92f,k.height,k.id,k.at.y>-1000?2:k.at.y>-1600?1:0);
            else if(k.kind==BALEEN){
                // Parallel plates on an arc, with lit rooms in the slots between.
                int n=9+2*int(r()*3);float gap=2*w/n;
                for(int i=0;i<n;i++){
                    float f=(i+.5f)/n*2-1,h=k.height*sqrtf(1-.62f*f*f),x=at.x+f*w,z=w*(.52f+.40f*sqrtf(1-.8f*f*f));
                    b.mat=CONCRETE;b.id=k.id;b.box(x-gap*.17f,x+gap*.17f,0,h,at.z-z,at.z+z,.6f);
                    b.mat=CITY;b.id=hash32(k.id+i);
                    float x0=x-gap*.5f,x1=x+gap*.5f,zz=at.z+z*.80f,t=h*.955f;
                    b.tri({x0,0,zz},{x1,0,zz},{x1,t,zz},{x0,0},{x1,0},{x1,t});b.tri({x0,0,zz},{x1,t,zz},{x0,t,zz},{x0,0},{x1,t},{x0,t});
                }
                b.mat=CONCRETE;b.id=k.id;b.box(at.x-w*1.12f,at.x+w*1.12f,0,k.height*.10f,at.z-w,at.z+w,1.2f);
            }else{
                // A small glasshouse on its drum.
                float drum=max(10.f,k.height-w);
                b.id=k.id;b.mat=CITY;turn(b,{{w,0},{w,drum}},28,at);
                b.mat=CONCRETE;turn(b,{{w*1.06f,drum-3},{w*1.06f,drum+2},{w*.98f,drum+3}},28,at);
                b.mat=GLASSHOUSE;if(w>90)b.id=3;vector<P> d;
                for(int i=0;i<=8;i++){float a=PI*.5f*i/8;d.push_back({w*.97f*cosf(a),drum+2+w*.86f*sinf(a)});}
                turn(b,d,32,at);
                if(w>90){b.mat=IRON;for(int j=0;j<16;j++){const float f=TAU*j/16;vector<V> rib;for(const P& q:d)rib.push_back(at+V{sinf(f)*q.x*1.01f,q.y+1,cosf(f)*q.x*1.01f});b.tube(rib,2.2f,1.4f,5);}}
                b.mat=CONCRETE;b.id=k.id;turn(b,{{w*.16f,k.height-w*.16f},{w*.16f,k.height},{.4f,k.height+w*.40f}},10,at);
            }
        }
        b.O={};
        for(const Block& k:infill()){
            const float stand=land(k.at);b.O={0,stand-4,0};
            if(k.kind==DECO)deco(b,k.at,k.half*.9f,k.height,k.id,0);
            else{const V at={k.at.x,0,k.at.y};pipe(b,at,k.half*.52f,k.height,k.id,10,false);
                for(int i=0;i<5;i++){const float a=TAU*i/5+k.id%7;pipe(b,at+V{sinf(a),0,cosf(a)}*(k.half*.68f),k.half*.30f,k.height*(.45f+.09f*((i*3)%5)),hash32(k.id+i),8,false);}}
        }
        b.O={};
        for(const auto& t:tubes())transit(b,t[0],t[1],803);
        // The heart: Arcadia. A round hall with tall lit windows between its piers, and on it
        // a shallow dome of clear glass, held by a few heavy ribs that meet in a hub. One
        // sees into the gardens under it, and out through the far side.
        V at={HEART.x,0,HEART.y};auto out=[&](float a,float r,float y){return at+V{sinf(a)*r,y,cosf(a)*r};};
        b.id=1;b.mat=CONCRETE;
        turn(b,{{BELL*1.24f,-30},{BELL*1.24f,8},{BELL*1.16f,12},{BELL*1.12f,20},{BELL*1.03f,20}},72,at);
        turn(b,{{BELL*1.03f,20},{BELL*1.03f,140}},72,at);
        constexpr int BAY=24;
        for(int i=0;i<BAY;i++){
            const float a=TAU*i/BAY;b.O=at;b.yaw(a);
            // The window: a tall round-headed light, its bars, and a stone frame.
            const float w=15.5f,z=BELL*1.045f;vector<P> arch={{0,60},{-w,28},{w,28}};for(int k=0;k<=8;k++)arch.push_back({w*cosf(PI*k/8),112+w*sinf(PI*k/8)});arch.push_back({-w,28});
            b.mat=GLASSHOUSE;b.id=4;for(size_t k=1;k+1<arch.size();k++)b.tri({arch[0].x,arch[0].y,z},{arch[k].x,arch[k].y,z},{arch[k+1].x,arch[k+1].y,z},arch[0]+P{w,0},arch[k]+P{w,0},arch[k+1]+P{w,0});
            b.mat=IRON;b.id=0;for(float x:{-5.2f,5.2f})b.tube({{x,28,z+.6f},{x,124,z+.6f}},.9f,.9f,5);for(float y:{58.f,88.f,112.f})b.tube({{-w,y,z+.6f},{w,y,z+.6f}},.9f,.9f,5);
            b.mat=CONCRETE;b.id=1;vector<V> rim={{-w-1,20,z}};for(int k=8;k>=0;k--)rim.push_back({(w+1)*cosf(PI*k/8),112+(w+1)*sinf(PI*k/8),z});rim.push_back({w+1,20,z});b.tube(rim,1.8f,1.8f,6);
            b.yaw(a+PI/BAY);b.box(-5.2f,5.2f,12,150,BELL*1.02f,BELL*1.085f,1.4f);b.box(-3,3,150,166,BELL*1.02f,BELL*1.075f,1);
            // Every fourth pier goes on as a fin, up past the foot of the dome.
            if(i%4==1){const float r=BELL*1.06f;b.box(-4.2f,4.2f,150,204,r-9,r+3,1.6f);b.box(-2.4f,2.4f,204,222,r-7,r+1,1.2f);b.mat=IRON;b.tube({{0,222,r-3},{0,250,r-3}},1.1f,.4f,6);}
            b.O={};b.yaw(0);
        }
        b.mat=CONCRETE;b.id=1;
        turn(b,{{BELL*1.03f,138},{BELL*1.10f,142},{BELL*1.10f,151},{BELL*1.04f,155},{BELL*1.04f,164},{BELL*1.00f,168},{BELL*1.00f,176},{BELL*.93f,176},{BELL*.93f,150}},72,at);
        b.mat=GLOW;b.id=14;for(int i=0;i<72;i++)b.ball(out(TAU*(i+.5f)/72,BELL*1.045f,166),1.5f,7);
        const float SPAN=BELL*.975f,RISE=122,SPRING=176;
        auto shell=[&](float e,float up){return P{(SPAN+up)*cosf(e),SPRING+(RISE+up)*sinf(e)};};
        b.mat=CLEARDOME;b.id=0;vector<P> dome;for(int i=0;i<=20;i++)dome.push_back(shell(PI*.5f*i/20*.96f,0));turn(b,dome,96,at);
        b.mat=IRON;b.id=0;
        for(int i=0;i<12;i++){const float a=TAU*(i+.5f)/12;vector<V> path;for(int j=0;j<=16;j++){const P q=shell(PI*.5f*j/16*.95f,1.5f);path.push_back(out(a,q.x,q.y));}b.tube(path,4.8f,2.8f,8);}
        for(float e:{.0f,.36f,.72f,1.08f}){const P q=shell(e,1.2f);vector<V> hoop;for(int k=0;k<=72;k++)hoop.push_back(out(TAU*k/72,q.x,q.y));b.tube(hoop,e>0?2.6f:4.4f,-1,7);}
        b.mat=CONCRETE;b.id=1;const float crown=SPRING+RISE;
        turn(b,{{27,crown-9},{30,crown-3},{30,crown+4},{23,crown+8},{17,crown+9}},24,at);b.mat=BEACON;turn(b,{{13,crown+9},{12,crown+22}},16,at);
        b.mat=CONCRETE;turn(b,{{16,crown+22},{15,crown+25},{7,crown+32},{1.6f,crown+42},{.5f,crown+66}},16,at);
        // The gardens: lawns that rise to a hill, trees, paths of light, and one great tree.
        b.mat=GARDEN;b.id=0;turn(b,{{BELL*.93f,150},{BELL*.70f,152},{BELL*.42f,160},{BELL*.20f,170},{0,172}},48,at);
        auto tree=[&](V o,float high,uint32_t seed){
            b.mat=GARDEN;b.id=1;b.tube({o,o+V{high*.05f,high*.6f,0}},high*.045f,high*.03f,6);b.id=2;
            for(int k=0;k<7;k++){const float a=k*2.4f+seed,r=high*(.10f+.20f*rnd(seed*7+k));b.ball(o+V{r*sinf(a),high*(.62f+.30f*rnd(seed*13+k)),r*cosf(a)},high*(.17f+.09f*rnd(seed*5+k)),8);}
        };
        tree(at+V{0,168,0},96,3);
        for(int i=0;i<34;i++){const float a=i*2.39996f,r=BELL*(.26f+.60f*sqrtf((i+.5f)/34));tree(out(a,r,mix(166.f,150.f,r/BELL)),26+30*rnd(hash32(i*91+7)),40+i);}
        b.mat=GLOW;for(int i=0;i<30;i++){const float a=TAU*i/30,r=BELL*(i%2?.80f:.50f);b.id=i%3?14:9;b.ball(out(a+.1f,r,i%2?166:172),1.8f,7);}
        // Lamps down both sides of the avenue, drawing the eye to the bell.
        for(int i=0;i<15;i++)for(int side:{-1,1}){
            float z=HEART.y+BELL*1.36f+i*58;V o={HEART.x+side*42.f,-4,z};
            b.mat=CONCRETE;turn(b,{{1.6f,0},{.9f,4},{.8f,24}},6,o);
            b.mat=PORTHOLE;b.id=0;b.ball(o+V{0,27,0},3.0f,8);
        }
        // The Olympian, by its southern side: a wall of plates with ribs, two rows of lit portholes and a kerb.
        {
            using R=Rapture;const float w0=R::DECK_WEST,w1=R::DECK_EAST,z=R::DECK_SOUTH,low=-46;b.O={};b.yaw(0);
            b.mat=CONCRETE;b.id=773;b.prism({{w0,z-60},{w0,z-18},{w0+18,z},{w1-18,z},{w1,z-18},{w1,z-60}},low,-7,1.5f);b.box(w0+14,w1-14,-10,-5,z-12,z+4,1);b.box(w0+10,w1-10,low,low+9,z-8,z+9,1.5f);
            const int n=24;for(int i=0;i<=n;i++){const float x=mix(w0+26,w1-26,i/float(n));b.box(x-3.2f,x+3.2f,low,-6,z-6,z+7,1);}
            b.mat=GLOW;for(int i=0;i<n;i++)for(int k=0;k<4;k++){const uint32_t r=hash32(uint32_t(i*7+k+40));if(rnd(r)<.22f)continue;const float x=mix(w0+26,w1-26,(i+.2f+.2f*k)/n);b.id=rnd(r+1)<.3f?9:15;b.box(x-1.9f,x+1.9f,-22+(k&1?0.f:-11.f),-17+(k&1?0.f:-11.f),z,z+1.2f,.4f);}
        }
        // The floor of the crater, its rim, the cone and the crevice: see rapture.h.
        b.mat=SEABED;b.id=0;
        constexpr int NX=250,NZ=190;const float X0=-3000,X1=3300,Z0=-2900,Z1=1700;
        auto g=[&](int i,int j){const P q={mix(X0,X1,float(i)/NX),mix(Z0,Z1,float(j)/NZ)};return V{q.x,land(q),q.y};};
        vector<V> net((NX+1)*(NZ+1)),lie(net.size());auto of=[&](int i,int j){return size_t(j)*(NX+1)+i;};
        #pragma omp parallel for schedule(static)
        for(int j=0;j<=NZ;j++)for(int i=0;i<=NX;i++)net[of(i,j)]=g(i,j);
        for(int j=0;j<=NZ;j++)for(int i=0;i<=NX;i++)lie[of(i,j)]=norm(cross(net[of(i,min(j+1,NZ))]-net[of(i,max(j-1,0))],net[of(min(i+1,NX),j)]-net[of(max(i-1,0),j)]));
        for(int j=0;j<NZ;j++)for(int i=0;i<NX;i++){
            const size_t p=of(i,j+1),q=of(i+1,j+1),u=of(i+1,j),v=of(i,j);
            b.smoothTri(net[p],net[q],net[u],lie[p],lie[q],lie[u]);b.smoothTri(net[p],net[u],net[v],lie[p],lie[u],lie[v]);
        }
        // One rank stands by itself: see SPIRE.
        Builder n(spire);rank(n,{},58,690,40961,40);
        Builder a(heights);a.walls=&facades;scrapers(a);
    }
    // Radial surf line measured against the finished mesh, including the steps.
    static constexpr int RAYS=720;
    std::array<float,RAYS> coastRadius{};
    float shore(P direction)const{
        const float u=fract(atan2f(direction.y,direction.x)/(2*PI))*RAYS;
        const int i=int(u)%RAYS;
        return mix(coastRadius[i],coastRadius[(i+1)%RAYS],fract(u));
    }
    // How far the nearest of it is from a place within 250, less than 0 inside. The outline jumps by metres at the side of the steps; this does not.
    static constexpr int GRID=168;static constexpr float CELL=3;
    vector<float> ashore;
    void soundings(){
        ashore.resize(GRID*GRID);vector<P> at(RAYS);for(int i=0;i<RAYS;i++){const float a=2*PI*i/RAYS;at[i]=P{cosf(a),sinf(a)}*coastRadius[i];}
        #pragma omp parallel for
        for(int j=0;j<GRID;j++)for(int i=0;i<GRID;i++){
            const P p{(i-GRID/2)*CELL,(j-GRID/2)*CELL};float best=1e9f;
            for(int k=0;k<RAYS;k++){const P u=at[(k+1)%RAYS]-at[k],q=p-at[k];const P d=q-u*clamp(dot(q,u)/(dot(u,u)+1e-9f));best=min(best,dot(d,d));}
            ashore[j*GRID+i]=sqrtf(best)*(len(p)<shore(p)?-1:1);
        }
    }
    float offshore(P p)const{
        const float x=clamp(p.x/CELL+GRID/2,0,GRID-1.01f),y=clamp(p.y/CELL+GRID/2,0,GRID-1.01f);const int i=int(x),j=int(y);const float* q=&ashore[j*GRID+i];
        return mix(mix(q[0],q[1],x-i),mix(q[GRID],q[GRID+1],x-i),y-j);
    }
    // Only the shots that show the city pay for its million triangles.
    enum Part {COAST,TOWN};
    explicit World(Part part){
        const char* coast=part==COAST?std::getenv("SECOND_SEA_LIGHTHOUSE"):nullptr;
        const bool imported=coast&&*coast;
        if(imported)surface(coast);
        #pragma omp parallel
        #pragma omp single
        if(part==COAST){
            shaft(imported);lantern();if(!imported)guardian();gate();casing();bell();winter();bergs();optic();bathysphere();cradle();
            leaf(doorL,-1);leaf(doorR,1);
            Mesh* all[]={&tower,&rock,&lens,&pod,&line,&doorL,&doorR,&buoy,&tongue,&floe[0],&floe[1],&floe[2],&floe[3],&vessel[0],&vessel[1]};
            for(Mesh* m:all){
                #pragma omp task firstprivate(m)
                m->build();
            }
        }else{
            metropolis();
            #pragma omp task
            spire.build();
            #pragma omp task
            heights.build();
            city.build();
        }
        if(imported)for(int i=0;i<RAYS;i++){
            const float a=2*PI*i/RAYS;
            const V d={cosf(a),0,sinf(a)};
            Hit h;
            if(!tower.cast<false>(d*150+V{0,SEA+PILE-5,0},d*(-1),h))
                throw std::runtime_error("Open lighthouse shore");
            coastRadius[i]=150-h.t;
        }
        if(imported)soundings();
    }
};
inline const World& world(){static const World w(World::COAST);return w;}
inline const World& town(){static const World w(World::TOWN);return w;}
