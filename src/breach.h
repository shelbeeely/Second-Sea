#pragma once
#include "bubble.h"
#include "flight.h"
// The bay of the tunnel that the tail strikes, as bodies: panes, ribs, rails and slabs of the deck, broken where the bay
// is broken and in their places until something reaches them. The hull breaks what it touches, the shock and the sea
// the rest. They sink as such things sink in water, broad side on, tumbling, and strike the hull, what is left of the
// tunnel, the ground and one another. It is worked out once, in fixed steps from a second before the strike, and is the
// same in every process and for every camera.
struct Breach {
    static constexpr float BEGINS=-1.25f,ENDS=19.6f,FRAME=1/24.f;static constexpr int STEPS=10;    // seconds from the strike
    static constexpr float SEA=1,ADDED=.6f;                            // the density of the sea, and what a body has to move of it
    static constexpr float HARD=45;                                    // the fastest anything is pushed: the hull comes at 28
    // The bay lets its air go in gulps, each smaller than the one before: when, and how much of it in cubic units.
    struct Gulp {float at,volume;};
    static constexpr Gulp GULP[]={{0,6000},{.40f,3400},{.90f,2100},{1.55f,1300},{2.4f,800},{3.5f,500}};
    enum Kind {GLASS,RIB,RAIL,SLAB,KINDS};
    struct Body {
        Kind kind;V at,half;Quat turn;                                 // half its size, along its own axes
        float density,free,r;                                          // when the shock frees it; how thick it is round its points
        vector<V> points;                                              // what of it touches things
        vector<V> pins;                                                // where it still hangs, its own place and that in the world
        Mesh skin,whole;                                               // as a piece, and as it is seen while it is in its place
        V move{},spin{};float inverse=0;V inertia{};bool loose=false;float rest=0,size=0;
        V in(V p)const{return turn.conj().rotate(p-at);}
        V out(V p)const{return at+turn.rotate(p);}
    };
    struct Pose {V at;Quat turn;};
    struct Clank {float at;Kind kind;float force;V where;};            // for the sound: score.py has the loudest of them
    vector<Body> bodies;Mesh stays;
    vector<Pose> track;vector<float> freed;                            // [picture][body], and when each came loose
    vector<Clank> clanks;
    float sinks,gap;                                                   // how long the tail was on its way, and from the strike to the rocks

    // ---- the pieces ------------------------------------------------------
    static constexpr float K=Flight::WIDE,X0=Flight::FROM.x,Y0=Flight::FROM.y,Z0=Flight::BAY0,Z1=Flight::BAY1,W=Flight::DEEP*K,HALL=9*K,TOP=(Flight::HIGH-9)*K;
    static V arch(float r,float z,float grow=1){return{X0-W*grow*cosf(r),Y0+HALL+TOP*grow*sinf(r),z};}
    static Quat facing(V x,V y){                                       // the turn that brings the axes there
        x=norm(x);const V z=norm(cross(x,y));y=cross(z,x);
        const float m[3][3]={{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}},sum=m[0][0]+m[1][1]+m[2][2];
        if(sum>0){const float s=.5f/sqrtf(sum+1);return Quat{.25f/s,{(m[2][1]-m[1][2])*s,(m[0][2]-m[2][0])*s,(m[1][0]-m[0][1])*s}}.unit();}
        const int i=m[0][0]>m[1][1]&&m[0][0]>m[2][2]?0:m[1][1]>m[2][2]?1:2,j=(i+1)%3,k=(i+2)%3;
        const float s=2*sqrtf(1+m[i][i]-m[j][j]-m[k][k]);float v[3];v[i]=.25f*s;v[j]=(m[j][i]+m[i][j])/s;v[k]=(m[k][i]+m[i][k])/s;
        return Quat{(m[k][j]-m[j][k])/s,{v[0],v[1],v[2]}}.unit();
    }
    // A flat piece with straight edges, `thick` through along its normal.
    static void slab(Mesh& m,const vector<V>& p,V through,Mat mat,uint32_t id){
        Builder b(m);b.mat=mat;b.id=id;const int n=p.size();const V t=through*.5f;
        for(int i=2;i<n;i++){b.tri(p[0]+t,p[i-1]+t,p[i]+t);b.tri(p[0]-t,p[i]-t,p[i-1]-t);}
        for(int i=0;i<n;i++){const V a=p[i],c=p[(i+1)%n];b.quad(a-t,c-t,c+t,a+t);}
    }
    void add(Body b,vector<V> world){
        // Its own axes: along its longest edge, its normal, and across.
        V mid;for(V p:world)mid+=p/float(world.size());
        V lo{1e9f,1e9f,1e9f},hi=lo*-1;for(V p:world){const V q=b.turn.conj().rotate(p-mid);lo={min(lo.x,q.x),min(lo.y,q.y),min(lo.z,q.z)};hi={max(hi.x,q.x),max(hi.y,q.y),max(hi.z,q.z)};}
        b.at=mid+b.turn.rotate((lo+hi)*.5f);
        const V size=(hi-lo)*.5f;b.half={max(size.x,b.half.x),max(size.y,b.half.y),max(size.z,b.half.z)};
        b.size=sqrtf(dot(b.half,b.half));
        for(V p:world)b.points.push_back(b.in(p));
        for(Mesh* m:{&b.skin,&b.whole})for(size_t i=0;i<m->face.size();i++){auto& f=m->face[i];f.a=b.in(f.a);f.e=b.turn.conj().rotate(f.e);f.f=b.turn.conj().rotate(f.f);for(V& n:m->skin[i].n)n=b.turn.conj().rotate(n);}
        const float fill=b.kind==RIB||b.kind==RAIL?.35f:.9f,mass=8*b.half.x*b.half.y*b.half.z*fill*(b.density+ADDED);
        b.inverse=1/mass;const V h=b.half;b.inertia={3/(mass*(h.y*h.y+h.z*h.z)),3/(mass*(h.x*h.x+h.z*h.z)),3/(mass*(h.x*h.x+h.y*h.y))};
        bodies.push_back(std::move(b));
    }
    void breaks(){
        RNG r{uint32_t(4759)};const int n=4;const float step=(Z1-Z0)/n;
        // Glass: eight panes from the crown down each side and one that stands on the deck, between every two ribs. The far
        // side is all that shows of it while it is whole, as in Landmarks::gallery.
        for(int side=0;side<2;side++)for(int i=0;i<9;i++)for(int m=0;m<n;m++){
            auto at=[&](float u,float v){                              // over the pane, along the tunnel and downwards
                const float z=Z0+(m+u)*step;V p=i<8?mix(arch(PI/2+PI/2*i/8,z,.98f),arch(PI/2+PI/2*(i+1)/8,z,.98f),v):V{X0+W*.98f,Y0+HALL*(1-v),z};
                if(i<8){p.y=Y0+HALL+mix(TOP*sinf(PI/2+PI/2*i/8),TOP*sinf(PI/2+PI/2*(i+1)/8),v);}
                return side?V{2*X0-p.x,p.y,p.z}:p;};
            const float a=r(.25f,.75f),c=r(.25f,.75f);
            vector<vector<P>> parts={{{0,0},{a,0},{c,1},{0,1}},{{a,0},{1,0},{1,1},{c,1}}};
            for(int k:{1,0})if(r()<.55f){const auto q=parts[k];parts[k]={q[0],q[1],q[2]};parts.push_back({q[0],q[2],q[3]});}
            const V across=norm(at(.5f,1)-at(.5f,0)),normal=norm(cross(V{0,0,1},across));
            for(auto& part:parts){
                vector<V> p;for(P q:part)p.push_back(at(q.x,q.y));
                Body b;b.kind=GLASS;b.density=2.5f;b.r=.12f;b.half={.1f,.18f,.1f};
                V far=p[1]-p[0];for(size_t k=1;k<p.size();k++){const V e=p[(k+1)%p.size()]-p[k];if(dot(e,e)>dot(far,far))far=e;}
                b.turn=facing(far,normal);
                slab(b.skin,p,normal*.36f,GLASSHOUSE,814);
                if(!side){Builder w(b.whole);w.mat=TUBE;w.id=4759;for(size_t k=2;k<p.size();k++)for(int e:{0,1}){if(e)w.tri(p[0],p[k-1],p[k]);else w.tri(p[0],p[k],p[k-1]);}}
                b.free=.03f+.30f*sq(r())+.004f*fabsf(p[0].z-Flight::HIT.z)+(i==8?.15f:0);
                add(b,p);
            }
        }
        // Three ribs, each in four; the two at the ends belong to what is left standing.
        for(int m=1;m<n;m++)for(int k=0;k<4;k++){
            static constexpr int cut[]={0,4,7,10,14};
            auto rib=[&](int i){const float z=Z0+m*step;return i==0?V{X0-W*1.03f,Y0,z}:i==14?V{X0+W*1.03f,Y0,z}:arch(PI*(i-1)/12,z,1.03f);};
            vector<V> p;for(int i=cut[k];i<=cut[k+1];i++)p.push_back(rib(i));
            Body b;b.kind=RIB;b.density=7.8f;b.r=1.75f;b.half={1.75f,1.75f,1.75f};b.turn=facing(p.back()-p[0],V{0,0,1});
            Builder w(b.skin);w.mat=IRON;w.id=0;w.tube(p,1.75f,1.75f,7);b.whole=b.skin;b.free=.20f+.6f*r()+(k==0||k==3?.5f:0);
            add(b,p);
        }
        // Six rails, each in three.
        for(float q:{0.f,.95f,PI-.95f,.10f,PI-.10f,PI/2}){
            const float cut[]={0,r(.22f,.42f),r(.55f,.78f),1};
            for(int k=0;k<3;k++){
                auto at=[&](float u){V p=arch(q,mix(Z0,Z1,u),1);p.x=X0+(p.x-X0)*1.02f;if(q==0)p.y=Y0+1.5f*K;return p;};
                vector<V> p;for(int i=0;i<=3;i++)p.push_back(at(mix(cut[k],cut[k+1],i/3.f)));
                Body b;b.kind=RAIL;b.density=7.8f;b.r=.85f;b.half={.85f,.85f,.85f};b.turn=facing(p.back()-p[0],V{0,1,0});
                Builder w(b.skin);w.mat=IRON;w.id=0;w.tube(p,.85f,.85f,6);b.whole=b.skin;b.free=.12f+.5f*r();
                add(b,p);
            }
        }
        // The deck, four by three. At both ends some of it goes on hanging by its rods.
        const float wide=(Flight::DEEP+2.4f)*K,low=Y0-5.5f*K;P grid[5][4];
        for(int i=0;i<5;i++)for(int k=0;k<4;k++)grid[i][k]={X0-wide+2*wide*k/3+(k%3?r(-3.4f,3.4f):0),Z0+step*i+(i%4?r(-2.8f,2.8f):0)};
        for(int i=0;i<4;i++)for(int k=0;k<3;k++){
            const P q[]={grid[i][k],grid[i][k+1],grid[i+1][k+1],grid[i+1][k]};vector<V> p;for(P a:q)p.push_back({a.x,(Y0+low)/2,a.y});
            Body b;b.kind=SLAB;b.density=2.4f;b.r=.15f;b.turn=facing({1,0,0},{0,1,0});slab(b.skin,p,V{0,low-Y0,0},CONCRETE,783);
            vector<V> all;for(V a:p)for(float y:{Y0,low})all.push_back({a.x,y,a.z});
            if((i==0||i==3)&&k!=1){const int e=i?2:0;for(V a:{p[e],p[e+1]})b.pins.push_back({a.x,low,a.z});}
            {Builder w(b.skin);w.k=K;                                  // the weed under it goes where it goes
             for(int s=0;s<5;s++){const V o{X0-(s%2?1:-1)*8.f*K,Y0-5*K,Z0+(.12f+.19f*s)*(Z1-Z0)};if(o.x<min(p[0].x,p[3].x)||o.x>=max(p[1].x,p[2].x)||o.z<Z0+step*i||o.z>=Z0+step*(i+1))continue;w.O=o;Flight::strand(w,{},22+30*rnd(hash32(4759+s)),hash32(4759*7+s),.9f);}}
            b.whole=b.skin;b.free=.55f+.7f*r()+(i==0||i==3?.35f:0);
            add(b,all);
        }
        for(Body& b:bodies)for(V& p:b.pins)p=b.in(p);
        // Its four struts stand on the ground and stay.
        Builder b(stays);b.mat=IRON;b.id=0;
        for(int e:{-1,1})for(float u:{0.f,1.f}){const float q=u>0?.70f:.30f;b.tube({{X0+e*7*K,Y0-46*K,mix(Z0,Z1,u)},{X0+e*7*K,Y0-5*K,mix(Z0,Z1,q)}},1.9f*K,1.5f*K,6);}
    }

    // ---- what they meet --------------------------------------------------
    Flight::Pose tail(float t)const{
        const float on=ss(4.4f,6.5f,t);const auto a=Flight::falling(sinks+t,sinks);if(on<=0)return a;
        const auto b=Flight::sliding(t-Flight::GLIDE-gap);return on>=1?b:Flight::lean(mix(a.x,b.x,on),mix(a.y,b.y,on),mix(a.at,b.at,on));
    }
    struct Touch {float deep=0;V n,move;int what=0;};                  // how far in, which way out, how fast that goes; 1 ground, 2 deck, 3 glass or rib of the ends, 4 the hull
    // The hull now and a step later.
    struct Hull {Flight::Pose now,next;V z,far;float dt;V local(V p)const{p=p-now.at;return{dot(p,now.x),dot(p,now.y),dot(p,z)};}
        V world(V d)const{return now.x*d.x+now.y*d.y+z*d.z;}
        V speed(V q)const{return (next.at+next.x*q.x+next.y*q.y+far*q.z-(now.at+now.x*q.x+now.y*q.y+z*q.z))/dt;}
    };
    Hull hull(float t,float dt)const{Hull h;h.now=tail(t);h.next=tail(t+dt);h.z=cross(h.now.x,h.now.y);h.far=cross(h.next.x,h.next.y);h.dt=dt;return h;}
    static void meets(Touch& best,float deep,V n,V move,int what){if(deep>best.deep)best={deep,n,move,what};}
    static Touch around(V p,float r,const Hull& h){
        Touch best;
        if(p.y<0){const float g=Flight::R::ground({p.x,p.z});meets(best,g+r-p.y,{0,1,0},{},1);}
        // The deck and the arches that are left, on either side of the bay.
        const float past=max(Z0-p.z,p.z-Z1);
        if(past>-r&&p.y>Y0-5.5f*K-r&&fabsf(p.x-X0)<(Flight::DEEP+2.4f)*K+r){
            const float wide=(Flight::DEEP+2.4f)*K,over=Y0+r-p.y,under=p.y-(Y0-5.5f*K-r),aside=wide+r-fabsf(p.x-X0),along=past+r;
            if(over>0&&under>0){const float least=min({over,under,aside,along});meets(best,least,least==over?V{0,1,0}:least==along?V{0,0,p.z<Z0?1.f:-1.f}:least==aside?V{p.x>X0?1.f:-1.f,0,0}:V{0,-1,0},{},2);}
        }
        if(past>0&&p.y>Y0){
            const float x=(p.x-X0)/W,y=(p.y-Y0-HALL)/TOP,e=y>0?sqrtf(x*x+y*y):fabsf(x),off=(e-1)*W;const V n=y>0?norm(V{x/W,y/TOP,0}):V{x>0?1.f:-1.f,0,0};
            meets(best,.9f+r-fabsf(off),off>0?n:n*-1,{},3);
        }
        const V q=h.local(p);
        if(q.x>Flight::BREAK-r&&q.x<120&&fabsf(q.z)<24+r&&q.y>-24-r&&q.y<24+r){
            const auto ring=Flight::hull(q.x);const float y=q.y-ring.mid,ry=y>0?ring.top-ring.mid:ring.mid-ring.low,e=sqrtf(sq(y/ry)+sq(q.z/ring.half)),off=(e-1)*min(ry,ring.half);
            const V n=h.world(norm(V{0,y/sq(ry),q.z/sq(ring.half)}));
            // It is a shell as far as the bulkhead, with a floor in it.
            if(q.x>12)meets(best,r-off,n,h.speed(q),4);
            else {meets(best,.8f+r-fabsf(off+.8f),off>-.8f?n:n*-1,h.speed(q),4);
                if(off<0){meets(best,.4f+r-fabsf(q.y+6),h.world({0,q.y>-6?1.f:-1.f,0}),h.speed(q),4);meets(best,q.x+r-11,h.world({-1,0,0}),h.speed(q),4);}}
        }
        return best;
    }
    // How far a place is inside another piece, with the nearest way out.
    static Touch within(const Body& b,V p,float r){
        Touch t;const V near=p-b.at;if(dot(near,near)>sq(b.size+b.r+r))return t;
        const V q=b.turn.conj().rotate(near);
        if(b.kind==GLASS||b.kind==SLAB){
            const V d=b.half*.94f+V{r,r,r}-V{fabsf(q.x),fabsf(q.y),fabsf(q.z)};if(min({d.x,d.y,d.z})<=0)return t;
            const V n=d.y<=d.x&&d.y<=d.z?V{0,q.y>0?1.f:-1.f,0}:d.x<d.z?V{q.x>0?1.f:-1.f,0,0}:V{0,0,q.z>0?1.f:-1.f};
            t.deep=min({d.x,d.y,d.z});t.n=b.turn.rotate(n);return t;
        }
        for(size_t i=1;i<b.points.size();i++){
            const V a=b.points[i-1],c=b.points[i]-a,o=q-a;const V off=o-c*clamp(dot(o,c)/dot(c,c));const float far=sqrtf(dot(off,off))+1e-6f;
            if(b.r+r-far>t.deep){t.deep=b.r+r-far;t.n=b.turn.rotate(off/far);}
        }
        return t;
    }
    // How the water goes there: up with the air, in through the middle of it.
    static V stream(V p,float t){
        V v;
        for(const Gulp& g:GULP){
            const float age=t-g.at;if(age<=0||age>8)continue;
            const float high=Bubble::lift(g.volume,age),r=Bubble::reach(g.volume,age),up=(Bubble::lift(g.volume,age+.02f)-high)*50;
            const V o=p-Flight::HIT-V{0,6+high,0};const float near=expf(-dot(o,o)/(r*r));v+=V{-.5f*o.x/r,1.2f,-.5f*o.z/r}*(up*near);
        }
        return v;
    }

    // ---- the steps -------------------------------------------------------
    static V heavy(const Body& b,V n){const V l=b.turn.conj().rotate(n);return b.turn.rotate({l.x*b.inertia.x,l.y*b.inertia.y,l.z*b.inertia.z});}
    static void push(Body& b,V r,V p){b.at+=p*b.inverse;const V w=heavy(b,cross(r,p));b.turn=(b.turn+Quat{0,w}*b.turn*.5f).unit();}
    static float ease(const Body& b,V r,V n){const V c=cross(r,n);return b.loose?b.inverse+dot(c,heavy(b,c)):0;}
    void fall(Body& b,float t,float dt)const{
        // Weight less what it displaces, and the water against each of its sides.
        V v=b.move;v.y-=Bubble::G*(b.density-SEA)/(b.density+ADDED)*dt;
        const V flow=stream(b.at,t);V u=b.turn.conj().rotate(v-flow);const V h=b.half;
        const float fill=b.kind==RIB||b.kind==RAIL?.35f:.9f,k=.5f*SEA/((b.density+ADDED)*2*fill);
        const float cd=b.kind==GLASS||b.kind==SLAB?1.2f:.9f;
        const V was=u,drag{k*cd/h.x,k*cd/h.y,k*cd/h.z};
        const float skin=k*.012f/max(.1f,min({h.x,h.y,h.z}));
        u={u.x/(1+(drag.x*fabsf(u.x)+skin*fabsf(was.x))*dt),u.y/(1+drag.y*fabsf(u.y)*dt),u.z/(1+(drag.z*fabsf(u.z)+skin*fabsf(was.z))*dt)};
        b.move=b.turn.rotate(u)+flow;
        V w=b.turn.conj().rotate(b.spin);
        // A plate that slides through the water is pressed ahead of its middle. That is what makes it flutter and turn over.
        if(b.kind==GLASS||b.kind==SLAB){
            const float fast=sqrtf(dot(was,was))+1e-4f,press=(u.y-was.y)/dt;const V ahead{was.x/fast*h.x*.40f,0,was.z/fast*h.z*.40f};
            const V turn=cross(ahead,V{0,press,0})/b.inverse;w+=V{turn.x*b.inertia.x,0,turn.z*b.inertia.z}*dt;
        }
        const float wide=max(h.x,h.z);
        w={w.x/(1+(.5f+.35f*drag.y*wide*fabsf(w.x))*dt),w.y/(1+(.4f+.03f*fabsf(w.y))*dt),w.z/(1+(.5f+.35f*drag.y*wide*fabsf(w.z))*dt)};
        const float most=9;const float s=sqrtf(dot(w,w));if(s>most)w=w*(most/s);
        b.spin=b.turn.rotate(w);
    }
    void run(){
        breaks();const int n=bodies.size(),pictures=int((ENDS-BEGINS)/FRAME+.5f)+1;const float dt=FRAME/STEPS;
        track.resize(size_t(pictures)*n);freed.assign(n,1e9f);
        vector<Pose> was(n);vector<std::pair<int,int>> pairs;
        vector<float> lately(n,-9);
        struct Knock {int a,b;V r,q,n,move;float speed;};vector<Knock> hits;
        const vector<Body> placed=bodies;
        for(int k=0;k<pictures;k++){
            for(int i=0;i<n;i++)track[size_t(k)*n+i]={bodies[i].at,bodies[i].turn};
            // Which of them can meet before the next picture.
            pairs.clear();
            for(int i=0;i<n;i++)for(int j=i+1;j<n;j++){const V d=bodies[i].at-bodies[j].at;const float far=bodies[i].size+bodies[j].size+5;if(dot(d,d)<far*far)pairs.push_back({i,j});}
            for(int s=0;s<STEPS;s++){
                const float t=BEGINS+(k+float(s)/STEPS)*FRAME;const Hull h=hull(t,dt);
                for(int i=0;i<n;i++){
                    Body& b=bodies[i];
                    if(!b.loose){
                        bool go=t>=b.free;V kick;
                        for(V p:b.points){if(go)break;const Touch c=around(b.out(p),b.r,h);if(c.what==4&&c.deep>.25f){go=true;kick=c.move*.5f;}}
                        if(!go)continue;
                        b.loose=true;freed[i]=t;b.move=kick;
                        const uint32_t id=hash32(i*7+61);b.spin=V{rnd(id)-.5f,rnd(id+1)-.5f,rnd(id+2)-.5f}*(b.kind==GLASS?3.f:.6f);
                        clanks.push_back({t,b.kind,b.kind==GLASS?.6f:1.f,b.at});
                    }
                    was[i]={b.at,b.turn};
                    if(b.rest>.6f)continue;
                    fall(b,t,dt);b.at+=b.move*dt;b.turn=(b.turn+Quat{0,b.spin}*b.turn*(.5f*dt)).unit();
                }
                // Two sweeps over all that touches.
                hits.clear();
                auto solve=[&](Body& a,Body* o,V r,V q,V n,float deep,V slip){
                    const float ea=ease(a,r,n),eo=o?ease(*o,q,n):0;if(ea+eo<=0)return;
                    const float c=min(deep,HARD*dt);const V p=n*(c/(ea+eo));if(a.loose)push(a,r,p);if(o&&o->loose)push(*o,q,p*-1);
                    // What rubs holds, up to a part of what presses.
                    V side=slip-n*dot(slip,n);const float far=sqrtf(dot(side,side));if(far<1e-6f)return;
                    const V e=side/far;const float fa=ease(a,r,e),fo=o?ease(*o,q,e):0;if(fa+fo<=0)return;
                    const V f=e*(-min(far,.45f*c)/(fa+fo));if(a.loose)push(a,r,f);if(o&&o->loose)push(*o,q,f*-1);
                };
                for(int sweep=0;sweep<3;sweep++){
                    for(int i=0;i<n;i++){
                        Body& b=bodies[i];if(!b.loose||b.rest>.6f)continue;
                        if(!b.pins.empty())for(V p:b.pins){const V r=b.turn.rotate(p),off=placed[i].out(p)-(b.at+r);const float far=sqrtf(dot(off,off));if(far>1e-4f){const V m=off/far;push(b,r,m*(far/ease(b,r,m)));}}
                        for(V p:b.points){
                            const V r=b.turn.rotate(p),x=b.at+r;const Touch c=around(x,b.r,h);if(c.deep<=(c.what==2&&!b.pins.empty()?.5f:0))continue;    // a hinge has some play
                            const V before=was[i].at+was[i].turn.rotate(p);
                            if(!sweep){const V v=b.move+cross(b.spin,r)-c.move;hits.push_back({i,-1,r,{},c.n,c.move,-dot(v,c.n)});}
                            solve(b,nullptr,r,{},c.n,c.deep,x-before-c.move*dt);
                        }
                    }
                    if(sweep==2)break;                                 // what cannot give way has the last word
                    for(auto [i,j]:pairs){
                        Body &a=bodies[i],&b=bodies[j];if((!a.loose&&!b.loose)||(a.rest>.6f&&b.rest>.6f))continue;
                        // What has only just come out of its place has its neighbours round it.
                        if(t-min(freed[i],t)<.12f&&t-min(freed[j],t)<.12f)continue;
                        const V d=a.at-b.at;if(dot(d,d)>sq(a.size+b.size+2))continue;
                        for(int turn=0;turn<2;turn++){
                            Body &p=turn?b:a,&q=turn?a:b;const int pi=turn?j:i,qi=turn?i:j;
                            for(V at:p.points){
                                const V r=p.turn.rotate(at),x=p.at+r;const Touch c=within(q,x,p.r);if(c.deep<=0)continue;
                                const V s=x-q.at,own=q.in(x);
                                const V slip=x-(p.loose?was[pi].at+was[pi].turn.rotate(at):x)-(q.loose?x-(was[qi].at+was[qi].turn.rotate(own)):V{});
                                if(!sweep)hits.push_back({pi,qi,r,s,c.n,{},-dot(p.move+cross(p.spin,r)-q.move-cross(q.spin,s),c.n)});
                                if(c.deep>.08f)for(Body* d:{&p,&q})if(d->rest>.6f)d->rest=0;
                                solve(p,&q,r,s,c.n,min(c.deep,.6f),slip);
                            }
                        }
                    }
                }
                for(int i=0;i<n;i++){
                    Body& b=bodies[i];if(!b.loose||b.rest>.6f)continue;
                    const float swam=sqrtf(dot(b.move,b.move));b.move=(b.at-was[i].at)/dt;Quat q=b.turn*was[i].turn.conj();if(q.w<0)q=q*-1;b.spin=q.v*(2/dt);
                    // However many things press on it, it leaves them no faster than the hull came.
                    const float far=sqrtf(dot(b.move,b.move)),most=max(swam,HARD);if(far>most){b.move=b.move*(most/far);b.at=was[i].at+b.move*dt;}
                    const float fast=dot(b.move,b.move)+sq(b.size)*dot(b.spin,b.spin);b.rest=fast<1.2f?b.rest+dt:0;
                }
                // Being pushed out of something is not a throw: of a blow only a little comes back.
                for(const Knock& c:hits){
                    Body& p=bodies[c.a];Body* q=c.b<0?nullptr:&bodies[c.b];
                    V v=p.move+cross(p.spin,c.r)-c.move;if(q)v=v-q->move-cross(q->spin,c.q);
                    const float much=dot(v,c.n)-.15f*max(0.f,c.speed),all=ease(p,c.r,c.n)+(q?ease(*q,c.q,c.n):0);if(much<=0||all<=0)continue;
                    const V hit=c.n*(-much/all);
                    if(p.loose){p.move+=hit*p.inverse;p.spin+=heavy(p,cross(c.r,hit));}
                    if(q&&q->loose){q->move+=hit*-q->inverse;q->spin+=heavy(*q,cross(c.q,hit*-1));}
                }
                for(const Knock& c:hits){                               // what is heard of it
                    const float hard=c.speed*(bodies[c.a].kind==GLASS?.35f:1.f);if(hard<9)continue;
                    if(t-lately[c.a]<.25f)continue;
                    lately[c.a]=t;clanks.push_back({t,bodies[c.a].kind,hard/20,bodies[c.a].at});
                }
                // The hull moves on: what lies asleep in its way wakes.
                if(s==0)for(Body& b:bodies)if(b.rest>.6f)for(V p:b.points){const Touch c=around(b.out(p),b.r,h);if(c.what==4&&dot(c.move,c.move)>1){b.rest=0;break;}}
            }
        }
    }
    Breach(float sinks,float gap):sinks(sinks),gap(gap){run();}
    // The pieces as they are then.
    void draw(Mesh& m,float after)const{
        const int n=bodies.size(),last=int(track.size()/n)-1;const float f=clamp((after-BEGINS)/FRAME,0.f,float(last));const int k=min(last-1,int(f));const float u=f-k;
        for(int i=0;i<n;i++){
            const Pose &a=track[size_t(k)*n+i],&b=track[size_t(k+1)*n+i];const V at=mix(a.at,b.at,u);
            Quat q=b.turn;if(q.inner(a.turn)<0)q=q*-1;q=(a.turn*(1-u)+q*u).unit();
            const Mesh& s=after<freed[i]?bodies[i].whole:bodies[i].skin;
            for(size_t j=0;j<s.face.size();j++){
                auto f=s.face[j];f.a=at+q.rotate(f.a);f.e=q.rotate(f.e);f.f=q.rotate(f.f);m.face.push_back(f);
                auto t=s.skin[j];for(V& v:t.n)v=q.rotate(v);m.skin.push_back(t);
            }
        }
        for(size_t j=0;j<stays.face.size();j++){m.face.push_back(stays.face[j]);m.skin.push_back(stays.skin[j]);}
        m.build();
    }
};
inline const Breach& breach(float sinks,float gap){static const Breach s(sinks,gap);return s;}
// Everything of it that the city shows `t` seconds after the tail went under. `touches` counts from when it reaches the
// rocks, once Jack has gone by. Every camera is shown the same.
inline void Flight::put(vector<Instance>& all,Mesh& pieces,float t,float strikes,bool passed,float touches)const{
    for(const Mesh* m:{&stone,&ends,&north_,&walk})all.push_back(Instance::turned(*m));
    const float after=t-strikes;
    const bool lamps=after<.35f||(after>.75f&&after<1.5f);                                    // the flooded end fails once, then for good: Jack stands in it, so no strobe
    all.push_back(Instance::turned(lamps?south_:southDark));
    if(after<Breach::BEGINS)all.push_back(Instance::turned(middle));
    else{pieces={};                                                                           // to the millisecond, so that no frame has a collapse of its own
        breach(strikes,roundf((after-touches)*1e3f)/1e3f).draw(pieces,passed?after+GLIDE:after);all.push_back(Instance::turned(pieces));}
    if(t>0)all.push_back(placed(fallen,passed?sliding(touches):falling(t,strikes)));
}
