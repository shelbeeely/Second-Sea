#pragma once
#include "bodies.h"
#include "flight.h"
// The bay of the tunnel that the tail strikes, as bodies: panes, ribs, rails and slabs of the deck, broken where the bay
// is broken and in their places until something reaches them. The hull breaks what it touches, the shock and the sea
// the rest. They sink as such things sink in water, broad side on, tumbling, and strike the hull, what is left of the
// tunnel, the ground and one another. It is worked out once, in fixed steps from a second before the strike, and is the
// same in every process and for every camera.
struct Breach : Bodies {
    static constexpr float BEGINS=-1.25f,ENDS=19.6f,LIES=40;    // seconds from the strike: as far as the film goes, and until all of it lies still
    // The bay lets its air go in gulps, each smaller than the one before: when, and how much of it in cubic units.
    struct Gulp {float at,volume;};
    static constexpr Gulp GULP[]={{0,6000},{.40f,3400},{.90f,2100},{1.55f,1300},{2.4f,800},{3.5f,500}};
    Mesh stays;float sinks,gap;                                                   // how long the tail was on its way, and from the strike to the rocks

    // ---- the pieces ------------------------------------------------------
    static constexpr float K=Flight::WIDE,X0=Flight::FROM.x,Y0=Flight::FROM.y,Z0=Flight::BAY0,Z1=Flight::BAY1,W=Flight::DEEP*K,HALL=9*K,TOP=(Flight::HIGH-9)*K;
    static V arch(float r,float z,float grow=1){return{X0-W*grow*cosf(r),Y0+HALL+TOP*grow*sinf(r),z};}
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
    // The hull now and a step later.
    struct Hull {Flight::Pose now,next;V z,far;float dt;V local(V p)const{p=p-now.at;return{dot(p,now.x),dot(p,now.y),dot(p,z)};}
        V world(V d)const{return now.x*d.x+now.y*d.y+z*d.z;}
        V speed(V q)const{return (next.at+next.x*q.x+next.y*q.y+far*q.z-(now.at+now.x*q.x+now.y*q.y+z*q.z))/dt;}
    };
    Hull hull(float t,float dt)const{Hull h;h.now=tail(t);h.next=tail(t+dt);h.z=cross(h.now.x,h.now.y);h.far=cross(h.next.x,h.next.y);h.dt=dt;return h;}
    Hull h;
    void lead(float t,float dt)override{h=hull(t,dt);}
    Touch around(V p,float r)const override{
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
    // How the water goes there: up with the air, in through the middle of it.
    V stream(V p,float t)const override{
        V v;
        for(const Gulp& g:GULP){
            const float age=t-g.at;if(age<=0||age>8)continue;
            const float high=Bubble::lift(g.volume,age),r=Bubble::reach(g.volume,age),up=(Bubble::lift(g.volume,age+.02f)-high)*50;
            const V o=p-Flight::HIT-V{0,6+high,0};const float near=expf(-dot(o,o)/(r*r));v+=V{-.5f*o.x/r,1.2f,-.5f*o.z/r}*(up*near);
        }
        return v;
    }

    Breach(float sinks,float gap,float ends=ENDS):sinks(sinks),gap(gap){breaks();run(BEGINS,ends);}
    void draw(Mesh& m,float after)const{Bodies::draw(m,after);for(size_t j=0;j<stays.face.size();j++){m.face.push_back(stays.face[j]);m.skin.push_back(stays.skin[j]);}m.build();}
};
// The first is all that the film needs. Whoever looks later pays for the rest of it.
inline const Breach& breach(float sinks,float gap,float when){
    if(when>Breach::ENDS){static const Breach s(sinks,gap,Breach::LIES);return s;}
    static const Breach s(sinks,gap);return s;
}
// Everything of it that the city shows `t` seconds after the tail went under. `touches` counts from when it reaches the
// rocks. It slides off the tunnel off camera, while Jack goes by: at `off` the film goes on `GLIDE` later. After that it is
// where it is for good, whoever looks and however long the film is (owner, 2026-12-31).
inline void Flight::put(vector<Instance>& all,Mesh& pieces,float t,float strikes,float off,float touches)const{
    const bool passed=t>=off;
    for(const Mesh* m:{&stone,&ends,&north_,&walk,&panes[0],&panes[3]})all.push_back(Instance::turned(*m));
    const float after=t-strikes;
    const bool lamps=after<.35f||(after>.75f&&after<1.5f);                                    // the flooded end fails once, then for good: Jack stands in it, so no strobe
    all.push_back(Instance::turned(lamps?south_:southDark));all.push_back(Instance::turned(panes[lamps?1:2]));
    if(after<Breach::BEGINS)all.push_back(Instance::turned(middle));
    else{pieces={};                                                                           // to the millisecond, so that no frame has a collapse of its own
        const float when=passed?after+GLIDE:after;
        breach(strikes,roundf((after-touches)*1e3f)/1e3f,when).draw(pieces,when);all.push_back(Instance::turned(pieces));}
    if(t>0)all.push_back(placed(fallen,passed?sliding(touches):falling(t,strikes)));
}
