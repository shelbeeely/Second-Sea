#pragma once
#include "trace.h"
#include <functional>
// Modelling kit and the built world. Units match the plate: one unit is one
// design pixel when Cut::size is 1. The lamp is the origin, +Y is up and +Z
// faces the gateway side of the tower. Mean sea level is y = -368.
constexpr float SEA=-368;

struct Builder {
    Mesh& m;
    Mat mat=STONE;
    uint32_t id=0;
    V X={1,0,0},Y={0,1,0},Z={0,0,1},O={};
    explicit Builder(Mesh& mesh):m(mesh){}
    V to(V p)const{return O+X*p.x+Y*p.y+Z*p.z;}
    V dir(V p)const{return X*p.x+Y*p.y+Z*p.z;}
    void yaw(float a){X={cosf(a),0,-sinf(a)};Z={sinf(a),0,cosf(a)};Y={0,1,0};}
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
struct World {
    Mesh tower,rock,lens,pod,doorL,doorR,buoy,tongue,city,spire;
    static constexpr float GATE_Z=132,GATE_HALF=33,GATE_SPRING=-318,DRUM=17.2f;
    static constexpr V GATE={0,-186,-24};       // offset of the submerged lock

    // ---- Lighthouse ------------------------------------------------------
    struct Tier {float y0,y1,half;};
    static constexpr Tier tiers[5]={{-272,-216,47},{-216,-168,41},{-168,-124,35.5f},{-124,-84,30.5f},{-84,-52,26}};

    void shaft(){
        Builder b(tower);
        // Battered plinth: three deep steps, seated in the basalt.
        b.mat=STONE;
        b.prism(Builder::octagon(75,19),-420,-338,2.2f);
        b.prism(Builder::octagon(67,17),-340,-306,1.8f);
        b.prism(Builder::octagon(60,15),-308,-286,1.4f);
        b.prism(Builder::octagon(53,14),-288,-272,1.1f);
        for(int side=0;side<8;side++){
            // Fins on the plinth, and piers that run on down into the dark.
            b.yaw(side*PI/4);float r=side%2?.955f:1.f;b.id=60+side;
            for(int j=-1;j<=1;j++){
                b.box(j*15-3.2f,j*15+3.2f,-420,-312-abs(j)*7,60*r,79*r,1.1f);
                b.box(j*15-1.9f,j*15+1.9f,-420,-300-abs(j)*7,54*r,72*r,.8f);
            }
            b.box(-9,9,-900,side?-404.f:-604.f,60,86*r,2);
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
        for(int t=0;t<5;t++){
            Tier T=tiers[t];float w=T.half,H=T.y1-T.y0;
            b.id=100*t;b.mat=STONE;
            b.prism(Builder::octagon(w-3.6f,w*.27f),T.y0-2,T.y1+2,.6f);
            // Double cornice, with a shadow gap between its two fillets.
            b.prism(Builder::octagon(w-1.1f,w*.27f),T.y1-3.4f,T.y1-1.6f,.35f);
            b.prism(Builder::octagon(w-.1f,w*.27f),T.y1-1.1f,T.y1+1.2f,.6f);
            b.prism(Builder::octagon(w+.9f,w*.27f),T.y0-.4f,T.y0+2.7f,.7f);
            for(int side=0;side<4;side++){
                b.yaw(side*PI/2);
                float flat=w*.73f;                  // half width of the flat face
                float pier=max(1.9f,w*.072f),bay=(flat*2-pier*4)/3;
                // Four piers climb past the setback and finish as stepped finials.
                for(int j=0;j<4;j++){
                    float x=-flat+pier*.5f+j*(bay+pier);
                    float rise=(j==0||j==3)?5.f:10.5f;
                    b.mat=STONE;b.id=100*t+j;
                    b.box(x-pier*.5f,x+pier*.5f,T.y0,T.y1+rise*.45f,w-5,w+.9f,.5f);
                    b.box(x-pier*.34f,x+pier*.34f,T.y1+rise*.3f,T.y1+rise*.78f,w-4.6f,w+.35f,.45f);
                    b.box(x-pier*.18f,x+pier*.18f,T.y1+rise*.7f,T.y1+rise,w-4,w-.3f,.4f);
                    // Raised arris down the face of each pier.
                    b.box(x-pier*.14f,x+pier*.14f,T.y0+4,T.y1-4.4f,w+.8f,w+1.35f,.2f);
                }
                int rows=max(2,int(H/15.5f));
                for(int j=0;j<3;j++){
                    float x0=-flat+pier+j*(bay+pier),x1=x0+bay,mid=(x0+x1)*.5f;
                    float step=(H-7.6f)/rows,z=w-3.6f;
                    for(int r=0;r<rows;r++){
                        float y0=T.y0+3.2f+r*step,y1=y0+step*.68f;
                        // Pane, bronze sash and mullions, then a chevron spandrel.
                        b.mat=WINDOW;b.id=1000*t+100*side+10*r+j;
                        b.quad({x0+.5f,y0,z+.35f},{x1-.5f,y0,z+.35f},{x1-.5f,y1,z+.35f},{x0+.5f,y1,z+.35f});
                        b.mat=BRONZE;
                        b.box(x0,x0+.62f,y0,y1,z,z+1.15f,.12f);b.box(x1-.62f,x1,y0,y1,z,z+1.15f,.12f);
                        b.box(mid-.23f,mid+.23f,y0,y1,z,z+.95f,.1f);
                        for(int k=1;k<4;k++)b.box(x0,x1,mix(y0,y1,k/4.f)-.17f,mix(y0,y1,k/4.f)+.17f,z,z+.8f,.08f);
                        b.box(x0,x1,y1,y0+step,z,z+.75f,.2f);
                        float cy=(y1+y0+step)*.5f,ch=(y0+step-y1)*.5f;
                        for(int k=0;k<3;k++){
                            float o=ch*(-.72f+.5f*k),t0=.36f;
                            for(int s:{-1,1})b.slab({{mid,cy+o+ch*.5f},{mid,cy+o+ch*.5f-t0},{mid+s*bay*.42f,cy+o-ch*.22f-t0},{mid+s*bay*.42f,cy+o-ch*.22f}},z+.7f,z+1.25f);
                        }
                        b.mat=STONE;
                        b.box(x0-.2f,x1+.2f,y0-.8f,y0-.05f,z-.5f,z+2.1f,.2f);
                    }
                }
                // Buttress on the chamfered corner, three receding stages.
                b.yaw(side*PI/2+PI/4);b.mat=STONE;b.id=100*t+9;
                float c=(w*2-w*.27f)*.70710678f,r=w*.105f;
                b.box(-r*1.25f,r*1.25f,T.y0,T.y0+H*.60f,c-7,c+1.9f,.6f);
                b.box(-r*.92f,r*.92f,T.y0,T.y0+H*.84f,c-7,c+1.f,.5f);
                b.box(-r*.55f,r*.55f,T.y0,T.y1+3.6f,c-7,c+.25f,.5f);
            }
            b.yaw(0);
        }
        // Corbelled crown. Radiating fins carry the gallery.
        b.mat=STONE;b.id=700;
        float crown[][3]={{-52,-48,27.5f},{-48,-44.5f,30.5f},{-44.5f,-41,34}};
        for(auto& r:crown)b.prism(Builder::octagon(r[2],r[2]*.42f),r[0],r[1],.6f);
        for(int i=0;i<24;i++){
            b.yaw(TAU*(i+.5f)/24);b.mat=BRONZE;
            b.prism({{-.55f,36.5f},{.55f,36.5f},{.55f,24},{-.55f,24}},-57,-41,.2f);
            b.slab({{-.9f,-41},{.9f,-41},{0,-52}},34,37.2f);
        }
        b.yaw(0);
    }
    void lantern(){
        Builder b(tower);
        b.mat=IRON;
        b.lathe({{0,-41.4f},{39,-41.4f},{40.5f,-40.4f},{40.5f,-38.2f},{39.6f,-37.4f},{0,-37.2f}},64);
        b.mat=BRASS;b.lathe({{40.3f,-40.2f},{41.2f,-39.6f},{40.3f,-38.9f}},64);
        // Gallery rail: paired posts, three rails and an arc in every bay.
        const int posts=20;
        for(int i=0;i<posts;i++){
            float a=TAU*i/posts;
            auto R=[&](float f,float r,float y){return V{r*sinf(f),y,r*cosf(f)};};
            b.mat=IRON;b.tube({R(a,38.6f,-38),R(a,38.6f,-26.6f)},.42f,.36f,6);
            b.mat=BRASS;b.ball(R(a,38.6f,-26),.78f,10);
            b.mat=IRON;
            for(int s=0;s<3;s++){
                float f=a+TAU/posts*(s+1)/4;
                b.tube({R(f,38.6f,-37.4f),R(f,38.6f,s==1?-28.4f:-31.4f)},.17f,.17f,5);
            }
            vector<V> arc;
            for(int s=0;s<=8;s++)arc.push_back(R(a+TAU/posts*s/8,38.6f,-32+4.4f*sinf(PI*s/8)));
            b.tube(arc,.2f,.2f,5);
        }
        auto ring=[&](float r,float y,float w,Mat mat){
            b.mat=mat;b.lathe({{r-w,y-w},{r+w,y-w},{r+w,y+w},{r-w,y+w},{r-w,y-w}},72,{},false);
        };
        ring(38.6f,-27.2f,.36f,BRASS);ring(38.6f,-32,.22f,IRON);ring(38.6f,-37,.28f,IRON);
        // Drum, eight standards and thin glazing bars around the optic.
        b.mat=BRONZE;
        b.lathe({{29.4f,-38},{29.4f,-34.4f},{28.4f,-33.4f},{28.4f,-29.4f},{29,-28.6f},{29,-27.4f},{24.6f,-27.4f}},64);
        b.lathe({{24.6f,25.4f},{29.4f,25.4f},{30.4f,27},{30.4f,29.2f},{28.4f,30.2f},{0,30.2f}},64);
        for(int i=0;i<8;i++){
            b.yaw(TAU*(i+.5f)/8);b.mat=BRONZE;
            b.box(-.95f,.95f,-28,26,25.7f,28.2f,.2f);
            b.mat=BRASS;b.box(-.3f,.3f,-28,26,28.1f,28.8f,.1f);
            b.mat=IRON;b.yaw(TAU*i/8);b.box(-.21f,.21f,-28,26,26.9f,27.5f,.05f);
        }
        b.yaw(0);
        ring(27.3f,8.4f,.24f,IRON);ring(27.3f,-10,.24f,IRON);
        b.mat=PANE;b.lathe({{27,-27.4f},{27,25.4f}},64);
        // Stepped, ribbed cupola with a ventilator ball.
        b.mat=BRONZE;
        b.lathe({{28.6f,30},{27.6f,32.6f},{23.8f,33.4f},{22.8f,37},{18.8f,38},{17.4f,42},{12.6f,43.2f},{10.2f,47.4f},{4.6f,48.3f},{2.6f,49.6f},{1.7f,50.6f}},64);
        for(int i=0;i<16;i++){
            b.yaw(TAU*i/16);b.mat=BRASS;
            b.slab({{-.45f,30.6f},{.45f,30.6f},{.45f,34},{-.45f,34}},27.4f,29.2f);
            b.tube({{0,33.6f,23.4f},{0,37.5f,20.9f},{0,42.4f,15},{0,47.8f,7.6f}},.42f,.24f,6);
        }
        b.yaw(0);b.mat=BRASS;b.ball({0,51.6f,0},1.8f,20);
        // Lamp, pedestal and mercury bath.
        b.mat=BRASS;b.lathe({{15,-28},{15,-25.5f},{11,-24.6f},{9,-22.4f}},48);
        b.mat=FLAME;b.lathe({{.1f,-4.2f},{1.6f,-3.2f},{2.1f,0},{1.6f,3.2f},{.1f,4.2f}},20);
    }
    // ---- Guardian --------------------------------------------------------
    static float figure(V p){
        using namespace sdf;
        V q=p-V{0,0,-37};
        float x=abs(q.x);V m={x,q.y,q.z};
        // Fluted robe, a column rather than legs.
        float yy=clamp((q.y+62)/104);
        float r=mix(17.5f,11.2f,ss(0,.72f,yy))+3.2f*ss(.70f,1.f,yy);
        float ang=atan2f(q.x,q.z+2);
        float flute=.85f*abs(sinf(ang*9))*ss(1.04f,.78f,yy);
        float robe=max(sqrtf(sq(q.x)+sq(q.z*1.18f))-r-flute,max(-64-q.y,q.y-44))*.8f;
        float chest=ellipsoid(m-V{6.8f,36,1.6f},{12.4f,14,9.6f});
        float d=blend(robe,chest,7);
        d=blend(d,ellipsoid(m-V{19.5f,45,-.6f},{8.6f,7.2f,7.8f}),6.5f);
        // Arms come around the glass and settle on the gallery rail.
        float arm=capsule(m,{21.5f,43,0},{35.5f,15,9},6.1f,4.5f);
        arm=blend(arm,capsule(m,{35.5f,15,9},{33.8f,-18,31},4.6f,3),3.2f);
        d=blend(d,arm,3.6f);
        // Broad collar reads as armour and hides the neck joint.
        float collar=max(sqrtf(sq(q.x)+sq(q.z*1.1f))-(21.5f-(q.y-43)*.92f),abs(q.y-49)-4.4f)*.72f;
        d=blend(d,collar,4.2f);
        d=blend(d,capsule(q,{0,50,0},{0,62,1.2f},5.2f,4.4f),2);
        return d;
    }
    // An open hand resting on the rail: palm, four jointed fingers and a thumb.
    static float hand(V p){
        using namespace sdf;
        V m={abs(p.x),p.y,p.z+37};
        float d=blend(capsule(m,{34.1f,-13,28},{33.8f,-19,31.4f},3.5f,2.7f),ellipsoid(m-V{33.7f,-23.0f,33.6f},{2.0f,4.0f,3.7f}),2.2f);
        for(int i=0;i<4;i++){
            float z=30.6f+2.05f*i,l=i==0?.80f:i==3?.86f:1.f;
            V a={33.7f,-25.2f,z},k={35.6f,-28.4f*1.f-.4f*l,z+.1f},t={35.0f,-29.2f-4.6f*l,z+.25f};
            d=blend(d,min(capsule(m,a,k,1.12f,1.02f),capsule(m,k,t,1.0f,.74f)),.45f);
        }
        return blend(d,min(capsule(m,{32.8f,-21.6f,36.2f},{31.6f,-25.2f,38.4f},1.35f,1.1f),capsule(m,{31.6f,-25.2f,38.4f},{32.2f,-29.0f,39.2f},1.08f,.8f)),.8f);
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
    void blade(Builder& b,V a,V tip,float w,float thick,V front){
        // One feather: a long leaf with a raised quill and a pointed end.
        V up=norm(tip-a),side=norm(cross(up,front)),out=norm(cross(side,up));
        const int n=9;
        V prev[3];
        for(int i=0;i<=n;i++){
            float t=float(i)/n;
            float h=w*(.16f+.84f*ss(-.03f,.30f,t))*(1-powf(max(0.f,(t-.72f)/.28f),1.7f));
            V mid=mix(a,tip,t)+out*(2.4f*sinf(PI*t));
            V cur[3]={mid-side*h,mid+out*(thick*(1-.6f*t)),mid+side*h};
            if(i)for(int k=0;k<2;k++){
                b.quad(prev[k],prev[k+1],cur[k+1],cur[k]);
                b.quad(prev[k+1]-out*.7f,prev[k]-out*.7f,cur[k]-out*.7f,cur[k+1]-out*.7f);
            }
            if(i)for(int k:{0,2})b.quad(prev[k],cur[k],cur[k]-out*.7f,prev[k]-out*.7f);
            for(int k=0;k<3;k++)prev[k]=cur[k];
        }
        b.tube({a+out*(thick+.1f),mix(a,tip,.5f)+out*(2.4f+thick*.7f+.1f),mix(a,tip,.94f)+out*(.5f+thick*.42f)},.55f,.22f,5);
    }
    void guardian(){
        Builder b(tower);
        b.mat=BRONZE;b.id=900;
        b.net(figure,{-46,-66,-60},{46,64,2},.92f);
        b.id=901;
        b.net(face,{-12.5f,56,-51},{12.5f,96,-20},.36f);
        b.net(hand,{28,-36,-14},{40,-14,4},.34f);b.net(hand,{-40,-36,-14},{-28,-14,4},.34f);
        for(int s:{-1,1}){
            // Primaries stand nearly upright, each a step shorter than the last.
            float base[][2]={{15,20},{20.5f,17},{26,13},{31,8},{35.4f,2},{39,-5},{41.6f,-13},{43,-21}};
            float tips[][2]={{19,152},{27.5f,146},{36,136},{43.6f,122},{49.8f,105},{54.6f,86},{57.6f,66},{58.6f,46}};
            for(int j=0;j<8;j++){
                b.id=910+j;
                V a={s*base[j][0],base[j][1],-47.f-j*1.15f},t={s*tips[j][0],tips[j][1],-52.f-j*1.5f};
                blade(b,a,t,5.4f-.17f*j,1.6f,{.16f*s,0,1});
            }
            // Coverts, a second shorter rank in front.
            for(int j=0;j<7;j++){
                b.id=930+j;
                V a={s*(16+4.3f*j),24.f-4.6f*j,-44.4f-j*1.1f};
                V t=a+V{s*(3.4f+1.25f*j),62-5.6f*j,-2.5f};
                blade(b,a,t,4.3f-.12f*j,1.3f,{.2f*s,0,1});
            }
            for(int j=0;j<6;j++){
                b.id=950+j;
                V a={s*(17+4.2f*j),26.f-4.4f*j,-42.2f-j*1.1f};
                V t=a+V{s*(3+1.1f*j),30-2.6f*j,-1.2f};
                blade(b,a,t,3.3f,1.1f,{.22f*s,0,1});
            }
            b.id=960;
            b.tube({{s*14.f,45,-45},{s*24.f,42,-43},{s*35.f,30,-45},{s*43.f,10,-49},{s*46.f,-16,-53}},3.9f,1.5f,10);
        }
        // Halo: a stepped disc with sunburst relief, standing behind the helm.
        b.mat=BRONZE;b.id=970;
        V o={0,76,-47};
        auto disc=[&](float r,float z0,float z1,int n){
            vector<P> p;p.push_back({o.x,o.y});
            for(int i=0;i<=n;i++){float a=TAU*i/n;p.push_back({o.x+r*cosf(a),o.y+r*sinf(a)});}
            b.slab(p,z0,z1);
        };
        disc(20.5f,-49.4f,-48,64);disc(17.6f,-48.2f,-47,64);
        b.mat=BRASS;
        for(int i=0;i<36;i++){
            float a=TAU*i/36,g=TAU*.24f/36,r=i%2?16.6f:19.6f;
            P c={cosf(a),sinf(a)};
            b.slab({{o.x+c.x*9,o.y+c.y*9},{o.x+r*cosf(a-g),o.y+r*sinf(a-g)},{o.x+(r+.8f)*c.x,o.y+(r+.8f)*c.y},{o.x+r*cosf(a+g),o.y+r*sinf(a+g)}},-47.2f,-46.2f);
        }
    }
    // ---- The transit lock ------------------------------------------------
    static vector<P> arch(float half,float spring,float rise,float base,int n=24){
        vector<P> p={{0,spring}};
        p.push_back({half,base});
        for(int i=0;i<=n;i++){float a=PI*i/n;p.push_back({half*cosf(a),spring+rise*sinf(a)});}
        p.push_back({-half,base});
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
            b.quad({-half,top,z1},{half,top,z1},{half,top,z0},{-half,top,z0});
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
        b.mat=TUNNEL;b.slab(arch(h+1,spring,rise,floor),z-84,z-83);
        // Back wall: a second, closed inner door with a great wheel.
        b.mat=BRONZE;
        for(int i=0;i<12;i++){
            float a=TAU*i/12;P c={cosf(a),sinf(a)},m={-c.y,c.x};P o={0,-318};
            b.slab({o+c*3-m*.6f,o+c*19-m*1.5f,o+c*19+m*1.5f,o+c*3+m*.6f},z-83,z-81);
        }
        // Rails, hoist and sheave. These do not move.
        b.mat=BRASS;
        for(int s:{-1,1})b.box(s*19.f-1.1f,s*19.f+1.1f,floor,-292,z-45,z-42.4f,.3f);
        b.mat=IRON;b.box(-26,26,-294.6f,-290.6f,z-48,z-39,.6f);
        b.mat=BRASS;b.O=GATE+V{0,-295,z-43};b.X={0,1,0};b.Y={-1,0,0};b.Z={0,0,1};
        b.lathe({{0,-1.4f},{5.6f,-1.4f},{4.6f,0},{5.6f,1.4f},{0,1.4f}},28);
        b.O=GATE;b.yaw(0);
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
    void bathysphere(Mesh& into,bool cable){
        // Origin is the lifting eye, so the hoist can pay out from there.
        Builder b(into);
        const float R=16.4f;V o={0,-25,0};
        b.mat=BRONZE;b.id=1;b.ball(o,R,56);
        // Belly band, meridian straps and riveted seams.
        b.mat=BRASS;
        b.lathe({{R*.99f,-2.2f},{R+1.3f,-1.7f},{R+1.3f,1.7f},{R*.99f,2.2f}},64,o);
        for(int k=0;k<8;k++){
            b.O=o;b.yaw(TAU*(k+.5f)/8);
            vector<V> strap;
            for(int i=0;i<=20;i++){float a=PI*(.06f+.88f*i/20)-PI/2;strap.push_back({0,(R+.25f)*sinf(a),(R+.25f)*cosf(a)});}
            b.tube(strap,.72f,.72f,6);
        }
        for(int k=0;k<40;k++){float a=TAU*k/40;b.O=o;b.yaw(0);b.ball({(R+1.4f)*sinf(a),0,(R+1.4f)*cosf(a)},.46f,8);}
        // Main porthole faces +Z with two smaller lights beside it.
        for(int k=-1;k<=1;k++){
            b.O=o;b.yaw(k*.98f);float r=k?3.2f:7.4f,y=k?3:1.5f,f=sqrtf(R*R-r*r-y*y);
            V Y=b.Y,Z=b.Z;V up=b.Y,out=b.Z;
            b.O=o+out*(f-1)+up*y;b.Y=out;b.Z=up*-1;
            b.mat=BRASS;b.lathe({{r+2.2f,-.5f},{r+2.4f,2.3f},{r+1.4f,3.2f},{r,3},{r-.4f,1.2f}},40);
            for(int i=0;i<(k?8:14);i++){float a=TAU*i/(k?8:14);b.ball({(r+1.5f)*sinf(a),3.2f,(r+1.5f)*cosf(a)},.42f,8);}
            b.mat=PORTHOLE;b.id=k?0:1;b.lathe({{0,1.7f},{r*.5f,1.6f},{r,1.2f}},32);
            b.mat=BRASS;
            if(!k)for(int i=0;i<2;i++){float a=PI*i/2+PI/4;b.tube({{r*cosf(a),2,r*sinf(a)},{-r*cosf(a),2,-r*sinf(a)}},.34f,.34f,5);}
            b.Y=Y;b.Z=Z;
        }
        b.O={};b.yaw(0);b.mat=BRONZE;
        b.lathe({{0,-1},{2.6f,-1.4f},{2.6f,-4},{6.4f,-6},{8.8f,-9.8f}},32);
        for(int s:{-1,1}){
            b.mat=BRONZE;b.box(s*18.2f-2.6f,s*18.2f+2.6f,-30,-19,-2.6f,2.6f,.5f);
            b.mat=IRON;b.tube({{s*18.f,-26,0},{s*15.f,-41,0},{s*8.f,-46,3}},1.1f,.8f,8);
        }
        b.mat=IRON;b.tube({{-9,-47,6},{9,-47,6}},.9f,.9f,8);b.tube({{-9,-47,-6},{9,-47,-6}},.9f,.9f,8);
        if(cable){b.mat=CAGE;b.tube({{0,-1,0},{0,160,0}},.85f,.85f,8);}
    }
    void optic(){
        // Six bull's-eye panels around the lamp. The glass itself is shaded
        // from its focal length, so a whole panel flares only on axis.
        Builder b(lens);
        float half=DRUM*tanf(PI/6);
        for(int i=0;i<6;i++){
            b.yaw(i*PI/3);b.mat=LENS;b.id=i;
            float z=DRUM,w=half-.62f,t=21.5f;
            V a={-w,-t,z},c={w,-t,z},d={w,t,z},e={-w,t,z};
            b.tri(a,c,d,{-w,-t},{w,-t},{w,t});b.tri(a,d,e,{-w,-t},{w,t},{-w,t});
            b.mat=BRASS;
            b.yaw(i*PI/3+PI/6);float r=DRUM/cosf(PI/6);
            b.box(-.8f,.8f,-22.4f,22.4f,r-1.3f,r+.35f,.15f);
            b.yaw(i*PI/3);
            for(int s:{-1,1})b.box(-half,half,s>0?21.3f:-22.6f,s>0?22.6f:-21.3f,z-1,z+.6f,.2f);
        }
        b.yaw(0);
        b.lathe({{DRUM*1.02f,22.4f},{DRUM*.7f,24.6f},{4,25.2f}},36);
        b.lathe({{11,-24.6f},{DRUM*.96f,-23.6f},{DRUM*1.06f,-22.4f}},36);
    }
    // ---- Basalt ----------------------------------------------------------
    // Columnar jointing: a jittered honeycomb whose cells break at different
    // heights. Vertices are hashed by lattice corner so neighbours still meet.
    template<class H> static void columns(Mesh& mesh,float rx,float rz,float r,float floor,float least,H height,uint32_t seed){
        Builder b(mesh);b.mat=BASALT;
        float dx=r*1.7320508f,dz=r*1.5f;
        int nx=int(rx/dx)+2,nz=int(rz/dz)+2;
        for(int j=-nz;j<=nz;j++)for(int i=-nx;i<=nx;i++){
            P c={(i+.5f*(j&1))*dx,j*dz};
            float h=height(c);
            if(h<least)continue;
            uint32_t id=hash32(seed+(i+500)*2003+(j+500));
            b.id=id;
            vector<P> foot;
            for(int k=0;k<6;k++){
                float a=PI/3*k+PI/6;P v={c.x+r*cosf(a),c.y+r*sinf(a)};
                int qx=int(roundf(v.x*2/dx*1.f)),qz=int(roundf(v.y*2/r));
                uint32_t s=hash32(seed+qx*7919+qz*104729);
                v=v+P{rnd(s)-.5f,rnd(s+1)-.5f}*(r*.52f);
                foot.push_back(v);
            }
            // Tilted, slightly domed break with a worn edge.
            float tx=(rnd(id)-.5f)*.34f,tz=(rnd(id+1)-.5f)*.34f+.07f;
            auto top=[&](P p,float in){
                P d=(p-c)*(1-in);return V{c.x+d.x,h-tx*d.x-tz*d.y+(in>0?.35f*r*.2f:0),c.y+d.y};
            };
            V cap={c.x,h+r*.1f,c.y};
            for(int k=0;k<6;k++){
                P p=foot[k],q=foot[(k+1)%6];
                V a=top(p,0),d=top(q,0),e=top(p,.13f),f=top(q,.13f);
                b.quad({q.x,floor,q.y},{p.x,floor,p.y},a,d);
                b.quad(d,a,e,f);
                b.tri(f,e,cap);
            }
        }
    }
    // Plan height of the reef. The tower stands almost bare in open ocean, on
    // a drowned pinnacle. Shared with the surf in sea.h.
    static float reef(P p){
        float a=atan2f(p.y,p.x),r=len(p);P d=p/(r+1e-3f);
        float n=field.f(p.x*2.1f+400,p.y*2.1f+90),fine=field.n(p.x*.21f,p.y*.21f);
        // Buttresses and gullies run down the pinnacle; no two sides match.
        float rib=field.n(d.x*2.2f+11,d.y*2.2f+5)+.55f*field.n(d.x*5.3f+30,d.y*5.3f);
        float skirt=104*(1+.10f*sinf(2*a+.6f)+.20f*rib);
        float out=max(0.f,r-skirt),h=mix(-338.f,-392.f,ss(66,skirt,r+30*n));
        h-=out*(4.6f-1.9f*clamp(out/150)+1.6f*field.n(d.x*3.7f+3,d.y*3.7f+out*.012f));
        h+=(r<skirt?20:64)*n;
        h=mix(h,floorf(h/9.5f+.5f)*9.5f,.45f)+6*fine;
        // The lock and its channel stay clear of rock.
        if(abs(p.x)<70&&p.y>40)h=min(h,-588.f+14*n);
        return h;
    }
    void basalt(){columns(rock,330,330,3.7f,-1100,-950,[](P p){return reef(p);},77);}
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
    // ---- The drowned city ------------------------------------------------
    // A city built to be sung to. Its towers are ranks of round pipes with
    // arched mouths, its halls are ribbed like baleen, and everything steps up
    // around one great glass bell. Ground at y = 0, camera looking down -Z.
    // UVs are in world units along a wall so the shader can lay out storeys.
    struct Block {P at;float half,height;uint32_t id;int kind;};
    enum {PIPES,BALEEN,DOME};
    static constexpr P HEART={477,-420};           // the glass bell, in plan
    static constexpr float BELL=190;               // its radius
    static const vector<Block>& plan(){
        static const vector<Block> blocks=[]{
            vector<Block> v;RNG r{40417};
            v.push_back({HEART,BELL+26,330,0,DOME});
            auto add=[&](P at,float half,float height,int kind){
                for(auto& b:v)if(max(abs(b.at.x-at.x),abs(b.at.y-at.y))<b.half+half+15)return false;
                // One avenue stays open, straight up to the bell.
                if(at.y>HEART.y&&abs(at.x-HEART.x)<half+52)return false;
                v.push_back({at,half,height,hash32(v.size()*977+13),kind});return true;
            };
            // Hand-placed ranks: high on either side, low before the bell.
            add({-560,-360},66,560,PIPES);add({-250,-640},74,610,PIPES);add({-900,-760},84,660,PIPES);
            add({1130,-330},70,500,PIPES);add({1420,-700},88,640,PIPES);add({-150,-190},50,250,BALEEN);
            add({200,-150},44,120,DOME);add({770,-150},46,150,BALEEN);add({900,-560},60,330,PIPES);
            add({60,-470},62,290,PIPES);add({-420,-60},46,190,DOME);add({1010,-60},52,230,PIPES);
            add({150,-900},70,300,BALEEN);add({760,-980},76,310,PIPES);add({-1300,-380},70,420,PIPES);
            for(int i=0;i<1500;i++){
                P at={r(-2300,2700),r(-2300,120)};
                float half=r(24,60),q=r();
                // The skyline is a valley: heights rise with distance from the bell.
                float away=ss(420,1500,abs(at.x-HEART.x+120));
                float height=r(70,150)+q*(60+390*away)*(.35f+.65f*q);
                int kind=r()<.56f?PIPES:r()<.62f?BALEEN:DOME;
                if(kind==DOME)height=min(height,half*2.3f);
                add(at,half,height,kind);
            }
            return v;
        }();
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
    void metropolis(){
        Builder b(city);
        for(const Block& k:plan()){
            if(!k.id)continue;
            RNG r{k.id};V at={k.at.x,0,k.at.y};const float w=k.half;
            if(k.kind==PIPES)rank(b,at,w*.78f,k.height,k.id,k.at.y>-900?18:12);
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
                b.mat=GLASSHOUSE;vector<P> d;
                for(int i=0;i<=8;i++){float a=PI*.5f*i/8;d.push_back({w*.97f*cosf(a),drum+2+w*.86f*sinf(a)});}
                turn(b,d,32,at);
                b.mat=CONCRETE;turn(b,{{w*.16f,k.height-w*.16f},{w*.16f,k.height},{.4f,k.height+w*.40f}},10,at);
            }
        }
        // The heart. An arcade, a drum, and a ribbed bell of glass.
        V at={HEART.x,0,HEART.y};
        b.id=1;b.mat=CONCRETE;
        turn(b,{{BELL*1.30f,0},{BELL*1.30f,10},{BELL*1.22f,14},{BELL*1.10f,14}},64,at);
        b.mat=GLASSHOUSE;b.id=2;turn(b,{{BELL*.96f,14},{BELL*.96f,78}},64,at);
        b.mat=CONCRETE;b.id=1;
        for(int i=0;i<40;i++){
            float a=TAU*i/40;V o=at+V{sinf(a),0,cosf(a)}*(BELL*1.02f);
            turn(b,{{4.6f,12},{3.9f,20},{3.6f,72},{5.4f,80}},9,o);
        }
        turn(b,{{BELL*1.06f,78},{BELL*1.08f,82},{BELL*1.08f,92},{BELL*.99f,95}},64,at);
        b.mat=GLASSHOUSE;b.id=3;
        vector<P> bell;for(int i=0;i<=18;i++){float a=PI*.5f*i/18;bell.push_back({BELL*.98f*powf(max(0.f,cosf(a)),.86f),94+BELL*1.02f*sinf(a)});}
        turn(b,bell,96,at);
        b.mat=CONCRETE;b.id=1;
        for(int i=0;i<16;i++){                          // ribs stand proud of the glass
            float a=TAU*(i+.5f)/16;V o={sinf(a),0,cosf(a)};vector<V> path;
            for(int j=0;j<=14;j++){float e=PI*.5f*j/14*.97f;path.push_back(at+o*(BELL*1.0f*powf(cosf(e),.86f))+V{0,94+BELL*1.035f*sinf(e),0});}
            b.tube(path,3.0f,1.7f,6);
        }
        turn(b,{{20,94+BELL-4},{22,94+BELL+4},{16,94+BELL+8}},20,at);
        b.mat=BEACON;turn(b,{{13,94+BELL+6},{11,94+BELL+24}},16,at);
        b.mat=CONCRETE;turn(b,{{19,94+BELL+26},{17,94+BELL+31},{7,94+BELL+42},{1.4f,94+BELL+60},{.5f,94+BELL+92}},16,at);
        // Lamps down both sides of the avenue, drawing the eye to the bell.
        for(int i=0;i<15;i++)for(int side:{-1,1}){
            float z=HEART.y+BELL*1.36f+i*58;V o={HEART.x+side*42.f,-4,z};
            b.mat=CONCRETE;turn(b,{{1.6f,0},{.9f,4},{.8f,24}},6,o);
            b.mat=PORTHOLE;b.id=0;b.ball(o+V{0,27,0},3.0f,8);
        }
        // Glazed causeways strung between neighbours.
        const auto& v=plan();RNG r{8821};
        for(size_t i=0;i<v.size();i++)for(size_t j=i+1;j<v.size();j++){
            P d=v[j].at-v[i].at;float l=len(d);
            if(l>320||v[i].at.y<-1200||min(v[i].height,v[j].height)<90||r()>.30f)continue;
            d=d/l;P a=v[i].at+d*(v[i].half*.9f),c=v[j].at-d*(v[j].half*.9f);
            float h=r(26,min(v[i].height,v[j].height)*.32f);
            vector<V> path;for(int k=0;k<=8;k++){P p=mix(a,c,k/8.f);path.push_back({p.x,h+5*sinf(PI*k/8.f),p.y});}
            b.mat=TUBE;b.id=i*31+j;b.tube(path,4.2f,4.2f,10);
        }
        b.mat=SEABED;
        for(int j=0;j<60;j++)for(int i=0;i<80;i++){
            auto g=[&](int a,int c){float x=mix(-3000.f,3300.f,a/80.f),z=mix(-2900.f,700.f,c/60.f);
                float lane=ss(60,150,abs(x-HEART.x));
                return V{x,-6+18*lane*field.f(x*.3f,z*.3f),z};};
            b.quad(g(i,j+1),g(i+1,j+1),g(i+1,j),g(i,j));
        }
        // One rank stands close to the lens, dark, so that she passes behind it.
        Builder n(spire);rank(n,{},58,690,40961,40);
    }
    // Only the shots that show the city pay for its million triangles.
    enum Part {COAST,TOWN};
    explicit World(Part part){
        #pragma omp parallel
        #pragma omp single
        if(part==COAST){
            shaft();lantern();guardian();gate();basalt();bell();optic();bathysphere(pod,false);
            leaf(doorL,-1);leaf(doorR,1);
            Mesh* all[]={&tower,&rock,&lens,&pod,&doorL,&doorR,&buoy,&tongue};
            for(Mesh* m:all){
                #pragma omp task firstprivate(m)
                m->build();
            }
        }else{
            metropolis();
            #pragma omp task
            spire.build();
            city.build();
        }
    }
};
inline const World& world(){static const World w(World::COAST);return w;}
inline const World& town(){static const World w(World::TOWN);return w;}
