#pragma once
#include "bodies.h"
#include "flight.h"
#include "jack.h"
// What goes down with Jack: torn sheets of the hull, a panel, the ribs of a frame, an engine, seats, cases and splinters
// of DF-0301, after the owner's clip (5feaa0e6, 2026-12-30). They are bodies: they strike him, the cabin section and one
// another. In decimetres, from the lens that is outside, and worked out once for every camera.
namespace Crash {
// Under water he bends his neck to see what is below him.
constexpr Jack::Look BELOW{{0,-.9925f,.122f},.85f};
// Where the lens is over the city, and which way it looks: from just under the surface and near where he floats in the
// wide view, at a slant.
constexpr V OVER{-130,790,1290},AIM{-320,0,-30};
// How he turns there, seen from outside. He is inside the wide crop until he clears the view of the city.
inline void adrift(Builder& b,float t){
    const float exit=ss(3.25f,5.35f,t);t*=.78f;
    const float a=.67f+.67f*ss(0,2.3f,t)-.56f*ss(2.3f,4,t),roll=.26f+.91f*sinf(t*1.44f);
    b.Y={sinf(a),cosf(a),0};
    b.X={cosf(a)*cosf(roll),-sinf(a)*cosf(roll),sinf(roll)};
    b.Z=cross(b.X,b.Y);
    b.O={-4+1.55f*t+28*exit,-.85f+.48f*sinf(t*1.7f)-5*exit,-27+7*ss(0,2,t)-4*exit};
}
inline Jack::Rig::Eyes sees(float t){return Jack::gaze(Jack::rig(),Jack::Motion::Recovery,t,BELOW,.80f);}
// His eyes, seen from that lens. His own is there and turned as the other is.
inline V eyes(float t){Mesh none;Builder b(none);adrift(b,t);return b.to(sees(t).at);}
// Where he is for the lens at the water line, and how he turns: src/split_swimmer.h. The surface stands at `lap(x)`, in rows of the picture.
template<class Lap> void surfacing(Builder& b,float t,float lens,Lap lap){
    const float rise=ss(.65f,5.92f,t),turn=ss(2.25f,5.86f,t),x=1450-107*t-55*turn,depth=88+7*t+137*turn,scale=lens/depth;
    const float y=mix(549+70*ss(0,1.1f,t),lap(x)+5.1f*scale,rise);
    const V up=norm(V{-.88f+.47f*turn,.16f+.82f*ss(.58f,3.9f,t),-.13f-.59f*turn}),side=norm(cross(up,{0,0,-1}));
    const float roll=.62f*sinf(1.82f*t)-.27f;
    b.Y=up;b.X=side*cosf(roll)+cross(up,side)*sinf(roll);b.Z=cross(b.X,b.Y);
    b.O={(x-960)/scale,(408-y)/scale,-depth};
}
// From what the other two lenses see, at a slant, to this one, which is level: he is in the same place when the film begins.
struct Level {
    V right,up,fwd,at;
    explicit Level(float lens){
        fwd=norm(AIM-OVER);right=norm(cross(fwd,V{0,1,0}));up=cross(right,fwd);
        Mesh none;Builder here(none),there(none);surfacing(here,0,lens,[](float){return 0.f;});adrift(there,0);at=here.O-turn(there.O);
    }
    V turn(V q)const{return right*q.x+up*q.y-fwd*q.z;}
    V back(V p)const{p=p-at;return{dot(p,right),dot(p,up),-dot(p,fwd)};}
};
// The open cabin section, as it falls past him: its middle, and which way it lies.
struct Section {V at,x,y;};
inline Section section(float t){const float a=-.45f-.18f*t;return{{-25-27*t,13-23*t,-66-7*t},{cosf(a),sinf(a),0},{-sinf(a),cosf(a),0}};}

struct Debris : Bodies {
    static constexpr float BEGINS=-.6f,ENDS=6.2f,ROUND=19.6f,X0=-95,X1=12.8f;
    size_t limbs=0,pistol=0;                                           // the first of his three sets of limbs, and what he lost
    struct Limb {unsigned joint;V a,b;float r;};vector<Limb> limb;Level level{1500};

    // ---- him -------------------------------------------------------------
    // A round for each bone, from the skin that hangs on it.
    void fit(){
        const auto& rig=Jack::rig();vector<vector<V>> skin(rig.joints);
        for(const auto& v:rig.vertices){int most=0;for(int i=1;i<5;i++)if(v.w[i]>v.w[most])most=i;skin[v.joint[most]].push_back({v.p[0]*.001f,v.p[1]*.001f,v.p[2]*.001f});}
        for(unsigned j=0;j<rig.joints;j++){
            const auto& s=skin[j];if(s.size()<40)continue;
            V mid;for(V p:s)mid+=p/float(s.size());
            V axis{.3f,1,.2f};for(int k=0;k<12;k++){V next;for(V p:s)next+=(p-mid)*dot(p-mid,axis);axis=norm(next);}
            float lo=0,hi=0,r=0;for(V p:s){const V d=p-mid;const float u=dot(d,axis);lo=min(lo,u);hi=max(hi,u);const V o=d-axis*u;r+=sqrtf(dot(o,o))/s.size();}
            r*=1.1f;limb.push_back({j,mid+axis*min(0.f,lo+r),mid+axis*max(0.f,hi-r),r});
        }
        // Followed he is seen on his side, his own lens hangs upright over the city from where his eyes are, and from the water
        // line he swims a longer way. So what floats there keeps clear of him in all three.
        limbs=bodies.size();
        for(int k=0;k<3;k++)for(const Limb& l:limb){Body b{};b.kind=RIB;b.density=1;b.r=l.r;b.led=true;const V d=(l.b-l.a)*.5f;const float h=max(.05f,sqrtf(dot(d,d)));b.points={{-h,0,0},{h,0,0}};b.half={h+l.r,l.r,l.r};b.size=h;bodies.push_back(b);}
        lead(BEGINS-FRAME/STEPS,FRAME/STEPS);
    }
    void lead(float t,float dt)override{
        const float now=t+dt;const auto pose=Jack::rig().transforms(Jack::Motion::Recovery,max(0.f,now),BELOW);
        Mesh none;Builder out(none),own(none),far(none);adrift(out,now);Jack::behind(own,sees(max(0.f,now)));own.O+=eyes(now);surfacing(far,max(0.f,now),1500,[](float){return 352.f;});
        for(size_t i=0;i<3*limb.size();i++){
            const Limb& l=limb[i%limb.size()];const size_t who=i/limb.size();const Builder& w=who==0?out:who==1?own:far;Body& b=bodies[limbs+i];
            const auto& j=pose[l.joint];V a=w.to(j.q.rotate(l.a)+j.t),c=w.to(j.q.rotate(l.b)+j.t);if(who==2){a=level.back(a);c=level.back(c);}
            const V at=(a+c)*.5f,d=c-a;
            b.move=(at-b.at)/dt;b.at=at;b.turn=facing(dot(d,d)>1e-6f?d:w.X,w.Z);
        }
        cabin=section(t);const Section next=section(now);sweeps=(next.at-cabin.at)/dt;
    }
    // ---- the cabin section -----------------------------------------------
    Section cabin{};V sweeps;
    Touch around(V p,float r)const override{
        const V d=p-cabin.at;const float x=dot(d,cabin.x),y=dot(d,cabin.y)-1.5f,z=d.z,out=sqrtf(y*y+z*z);
        const float aside=ROUND+r-out,along=min(X1+r-x,x-X0+r);Touch t;if(aside<=0||along<=0)return t;
        t.what=4;t.move=sweeps+cross({0,0,-.18f},d);t.deep=min(aside,along);
        t.n=aside<along?(cabin.y*y+V{0,0,1}*z)*(1/max(out,1e-3f)):cabin.x*(X1+r-x<x-X0+r?1.f:-1.f);return t;
    }
    // The cabin drags water after it, and the rest of the water is not still either.
    V stream(V p,float)const override{
        const V d=p-cabin.at;const float x=dot(d,cabin.x),off=max(0.f,max(x-X1,X0-x)),y=dot(d,cabin.y),out=max(0.f,sqrtf(y*y+d.z*d.z)-ROUND);
        const V turns{sinf(.11f*p.y+1.3f)+sinf(.07f*p.z),.6f*sinf(.09f*p.x+.05f*p.z),sinf(.08f*p.x-.10f*p.y)};
        return turns*1.4f+sweeps*(.32f*expf(-(off*off+out*out)/120));
    }

    // ---- the pieces ------------------------------------------------------
    RNG r{385};
    Quat any(){const Quat q{r(-1,1),{r(-1,1),r(-1,1),r(-1,1)}};return q.inner(q)>.05f?q.unit():Quat{1,{}};}
    static Quat euler(float yaw,float pitch,float roll){return Quat{cosf(yaw/2),{0,sinf(yaw/2),0}}*Quat{cosf(pitch/2),{sinf(pitch/2),0,0}}*Quat{cosf(roll/2),{0,0,sinf(roll/2)}};}
    // The densities are those of the whole box round a thing, with the water in it.
    // Shape first, round its own middle; then it is put where it is when the shot begins.
    void piece(Body b,vector<V> points,V at,Quat turn,V spin){
        b.free=-1e9f;b.turn={1,{}};b.spin=spin;if(!b.flat())b.half={b.r,b.r,b.r};add(std::move(b),std::move(points));Body& c=bodies.back();c.at=at;c.turn=turn;
        const float falls=c.flat()?sqrtf(2*Bubble::G*max(0.f,c.density-SEA)*2*c.half.y/1.2f):24;c.move=down*min(24.f,falls);
    }
    // What of a flat piece touches: its corners, and the middle of it if it is large.
    static vector<V> board(V h){vector<V> p;const bool large=max(h.x,h.z)>2;for(int i=-1;i<=1;i++)for(int k=-1;k<=1;k++)if(large||(i&&k))for(int e:{-1,1})p.push_back({h.x*i,h.y*e,h.z*k});return p;}
    // The skin of the hull with its frames and stringers, torn all round. The windows are holes: the city shines through.
    void sheet(float length,float wide,V at,Quat turn,V spin){
        constexpr float R=18.9f,CELL=2.55f;const int nx=max(3,int(length/CELL)),nq=max(3,int(wide/2.4f)),row=nq/2;
        vector<char> has(nx*nq,1);
        for(int i=0;i<nx;i++)for(int k=0;k<nq;k++){const bool rim=i==0||k==0||i==nx-1||k==nq-1;if((rim&&r()<.42f)||(k==row&&i%2==1&&!rim))has[i*nq+k]=0;}
        vector<V> node;for(int i=0;i<=nx;i++)for(int k=0;k<=nq;k++){const bool rim=i==0||k==0||i==nx||k==nq;const float q=((k-.5f*nq)*2.4f+(rim?r(-.8f,.8f):0))/R,x=(i-.5f*nx)*CELL+(rim?r(-.9f,.9f):0),bent=R+(rim?r(-.9f,.7f):0);node.push_back({x,bent*cosf(q)-R,bent*sinf(q)});}
        const auto is=[&](int i,int k){return i>=0&&k>=0&&i<nx&&k<nq&&has[i*nq+k];};
        Body b;b.kind=SLAB;b.density=1.04f;b.r=.15f;Builder w(b.skin);w.mat=STONE;constexpr float T=.16f;
        for(int i=0;i<nx;i++)for(int k=0;k<nq;k++){
            if(!is(i,k))continue;
            const V p[]={node[i*(nq+1)+k],node[i*(nq+1)+k+1],node[(i+1)*(nq+1)+k+1],node[(i+1)*(nq+1)+k]};const V d{0,T,0};
            w.quad(p[0]+d,p[1]+d,p[2]+d,p[3]+d);w.quad(p[3]-d,p[2]-d,p[1]-d,p[0]-d);
            const int side[][4]={{i,k-1,3,0},{i,k+1,1,2},{i-1,k,0,1},{i+1,k,2,3}};for(auto& s:side)if(!is(s[0],s[1])){const V a=p[s[2]],c=p[s[3]];w.quad(a-d,c-d,c+d,a+d);}
        }
        w.mat=IRON;
        for(int i=0;i<=nx;i+=2){vector<V> hoop;const float from=-.5f*wide-r(0,3.2f),to=.5f*wide+r(0,3.2f);for(int k=0;k<=9;k++){const float q=mix(from,to,k/9.f)/R;hoop.push_back({(i-.5f*nx)*CELL+(k==0||k==9?r(-.7f,.7f):0),(R-.75f)*cosf(q)-R,(R-.75f)*sinf(q)});}w.tube(hoop,.34f,.30f,5);}
        for(int k=1;k<nq;k+=2){const float q=(k-.5f*nq)*2.4f/R;w.tube({{-.5f*length-r(0,2),(R-.4f)*cosf(q)-R,(R-.4f)*sinf(q)},{.5f*length+r(0,2),(R-.4f)*cosf(q)-R,(R-.4f)*sinf(q)}},.17f,.13f,4);}
        // What touches is the skin itself, bent as it is.
        vector<V> p;for(int i=0;i<=nx;i+=max(1,nx/3))for(int k=0;k<=nq;k+=max(1,nq/3))p.push_back(node[i*(nq+1)+k]);
        piece(std::move(b),p,at,turn,spin);
    }
    void panel(float x,float z,V at,Quat turn,V spin,Mat mat=PLATE){
        Body b;b.kind=SLAB;b.density=1.12f;b.r=.1f;Builder w(b.skin);w.mat=mat;w.box(-x/2,x/2,-.16f,.16f,-z/2,z/2,.05f);
        w.mat=IRON;for(int e:{-1,1})w.box(-x/2+.2f,x/2-.2f,-.42f,-.16f,e*z*.3f-.12f,e*z*.3f+.12f,.03f);
        piece(std::move(b),board({x/2,.3f,z/2}),at,turn,spin);
    }
    // Four frames out of the roof, bent and still held together at one end.
    void ribs(V at,Quat turn,V spin){
        Body b;b.kind=RIB;b.density=1.12f;b.r=1.5f;Builder w(b.skin);w.mat=IRON;vector<V> p;
        for(int k=0;k<4;k++){vector<V> h;const float R=8.4f+.7f*k,full=2.0f-.16f*k;for(int i=0;i<=14;i++){const float q=full*i/14;h.push_back({R*sinf(q)-5,R*cosf(q)-5+(.35f-.12f*k)*i*.3f,(k-1.5f)*(1.05f+.05f*i)});}w.tube(h,.36f,.16f,6);}
        w.tube({{-5,3.1f,-2.2f},{-5,3.6f,0},{-5,5.6f,2.4f}},.34f,.34f,6);
        for(int i=0;i<=6;i++){const float q=1.75f*i/6;p.push_back({9.4f*sinf(q)-5,9.4f*cosf(q)-5,0});}
        piece(std::move(b),p,at,turn,spin);
    }
    // One of the four JT3D, 1.35 m through and 3.5 m long.
    void engine(V at,Quat turn,V spin){
        Body b;b.kind=RIB;b.density=1.6f;b.r=6.2f;Builder w(b.skin);w.mat=IRON;
        w.tube({{-14,0,0},{-9,0,0},{-8.9f,0,0},{3,0,0},{8,0,0}},6.7f,6.0f,28);w.tube({{8,0,0},{14,0,0},{19,0,0}},4.2f,2.7f,20);
        for(float x:{-14.f,-9.f,3.f,8.f}){vector<V> ring;for(int i=0;i<=24;i++)ring.push_back({x,6.75f*cosf(i*TAU/24),6.75f*sinf(i*TAU/24)});w.tube(ring,.4f,.4f,5);}
        w.mat=BRASS;for(int i=0;i<18;i++){const float a=i*TAU/18;w.tri({-13.6f,1.2f*cosf(a),1.2f*sinf(a)},{-13.9f,6.2f*cosf(a),6.2f*sinf(a)},{-13.2f,6.2f*cosf(a+.22f),6.2f*sinf(a+.22f)});}
        w.mat=IRON;w.tube({{-2,6.3f,0},{1,10,0},{5,12.5f,.6f}},1.1f,.5f,6);w.tube({{3,-5.5f,2},{7,-8,4},{12,-8.6f,4.4f}},.25f,.18f,5);
        piece(std::move(b),{{-8,0,0},{0,0,0},{8,0,0},{17,0,0}},at,turn,spin);
    }
    // Two seats of the cabin on one frame.
    void seats(V at,Quat turn,V spin){
        Body b;b.kind=SLAB;b.density=1.03f;b.r=.2f;Builder w(b.skin);
        for(int e:{-1,1}){w.mat=STONE;w.box(e*2.5f-2.1f,e*2.5f+2.1f,-.7f,.5f,-2.3f,2.3f,.35f);
            Builder back=w;back.O=w.to({e*2.5f,.4f,-2.1f});back.Y=norm({0,1,-.24f});back.Z=norm({0,.24f,1});back.box(-2.1f,2.1f,0,7,-.55f,.55f,.4f);back.box(-1.5f,1.5f,7,8.6f,-.45f,.45f,.4f);
            w.mat=IRON;w.tube({{e*2.6f,-.7f,1.7f},{e*2.6f,-3.6f,1.9f}},.16f);w.tube({{e*2.6f,-.7f,-1.7f},{e*2.6f,-3.6f,-1.9f}},.16f);w.tube({{e*2.6f,-3.6f,2.3f},{e*2.6f,-3.6f,-2.3f}},.16f);}
        w.mat=IRON;for(float x:{-4.9f,0.f,4.9f}){w.box(x-.2f,x+.2f,1.9f,2.3f,-2,2,.08f);w.tube({{x,2,-1.6f},{x,-.4f,-1.6f}},.13f);w.tube({{x,2,1.5f},{x,-.4f,1.5f}},.13f);}
        w.tube({{-5,-.9f,1.4f},{5,-.9f,1.4f}},.2f);w.tube({{-5,-.9f,-1.4f},{5,-.9f,-1.4f}},.2f);
        piece(std::move(b),board({5,5.6f,2.6f}),at,turn,spin);
    }
    void suitcase(float k,V at,Quat turn,V spin){
        Body b;b.kind=SLAB;b.density=r(1.01f,1.05f);b.r=.1f;Builder w(b.skin);w.k=k;w.mat=BRONZE;w.box(-3,3,-.95f,.95f,-2,2,.32f);
        w.mat=IRON;for(float x:{-2.f,2.f})w.box(x-.16f,x+.16f,-.99f,1.0f,-2.04f,2.04f,.02f);w.tube({{-.65f,0,2},{-.65f,0,2.6f},{.65f,0,2.6f},{.65f,0,2}},.12f);
        piece(std::move(b),board(V{3,.95f,2}*k),at,turn,spin);
    }
    bool clear(V p,float size)const{                                    // nothing else is there yet
        if(around(p,size).deep>0)return false;
        for(const Body& b:bodies){const V d=p-b.at;if(sqrtf(dot(d,d))<size+.8f*(b.size+b.r))return false;}return true;
    }
    template<class Gun> explicit Debris(Gun&& gun){
        sleeps=false;loud=2.5f;const V fwd=norm(AIM-OVER),right=norm(cross(fwd,V{0,1,0})),up=cross(right,fwd);down={-right.y,-up.y,fwd.y};
        fit();
        // Those of the clip: the torn hull behind him, a panel by his head, another close to us, the ribs, the heavy piece.
        sheet(23,17,{-24,11,-32},euler(.5f,1.05f,.45f),{.15f,.10f,-.12f});
        panel(6.4f,4.6f,{6.5f,8.5f,-25},euler(.4f,.9f,.3f),{.5f,.2f,.4f});
        sheet(13,10,{-15,17,-19},euler(-.6f,1.2f,.2f),{-.1f,.15f,.12f});
        ribs({17,10,-34},euler(.9f,.3f,-.4f),{.12f,-.2f,.1f});
        engine({29,46,-48},euler(.7f,.35f,.5f),{.12f,.2f,-.25f});
        sheet(20,14,{-52,-14,-74},euler(.2f,.5f,-.6f),{.2f,.1f,.1f});   // the cabin comes down on this one
        sheet(16,20,{30,20,-88},euler(1.1f,.8f,.2f),{-.1f,.2f,.1f});
        sheet(26,12,{-4,31,-104},euler(-.4f,1.3f,.5f),{.1f,.1f,.2f});
        seats({-10,17,-50},euler(.8f,.5f,-.3f),{.2f,.15f,.1f});
        seats({15,-3,-62},euler(-.7f,-.4f,.6f),{-.15f,.1f,.2f});
        seats({41,9,-70},euler(2.1f,.7f,.2f),{.1f,-.2f,.1f});
        for(V at:{V{-8,7,-27},V{3,12,-41},V{-13,-4,-46},V{25,1,-42},V{36,4,-47},V{-26,14,-58},V{7,-8,-72},V{48,14,-60}})suitcase(r(.7f,1.05f),at,any(),{r(-.4f,.4f),r(-.4f,.4f),r(-.4f,.4f)});
        // What he was given to carry goes down between him and the city.
        pistol=bodies.size();{Body b;b.kind=SLAB;b.density=1.25f;b.r=.03f;Builder w(b.skin);gun(w);piece(std::move(b),board({1.15f,.55f,.2f}),{5.6f,7.6f,-33.5f},euler(.3f,.4f,.7f),{.3f,.5f,1.1f});}
        for(int i=0;i<110;i++){
            Body b;b.kind=SLAB;b.density=r(1.05f,1.6f);b.r=.05f;const float w=.12f+.98f*sq(r());Builder m(b.skin);m.mat=i%3?IRON:BRASS;const float thin=.05f+.06f*r();
            m.slab({{-w,-w*r(.3f,.5f)},{w*r(.6f,1),-w*.45f},{w,w*r(.2f,.5f)},{-w*r(.2f,.9f),w*.5f}},-thin,thin);for(auto& f:b.skin.face)for(V* v:{&f.a,&f.e,&f.f})*v={v->x,v->z,-v->y};for(auto& s:b.skin.skin)for(V& n:s.n)n={n.x,n.z,-n.y};
            V at;for(int k=0;k<20;k++){const float z=13+72*r();at={(r()-.42f)*z*1.8f,(r()-.5f)*z*1.1f+9,-z};if(clear(at,w))break;}
            piece(std::move(b),board({w,thin,w*.48f}),at,any(),{r(-1.5f,1.5f),r(-1.5f,1.5f),r(-1.5f,1.5f)});
        }
        run(BEGINS,ENDS);
    }
};

// What still floats round him once he is up. Seen from above each is a round as wide as it is long. The swell carries them
// to and fro, not all alike, so they run up against one another, against him, the wing and the box he was given.
struct Afloat {
    static constexpr int N=72,PACE=48;static constexpr float BEGINS=-4,ENDS=4.75f;
    struct Thing {P at,move;float yaw,spin,r;int kind;};               // 0 a case, 1 a piece of the lining, 2 a sheet of the hull
    struct Post {P a,b;float r;};
    struct Place {P at;float yaw;};
    vector<Thing> things;vector<Place> track;int knocks=0;
    // Where he floats, seen from the lens that is outside, and his box.
    static P him(float t){return{-3+.87f*t,-29-1.4f*t};}
    static P box(float t){return{6+t,-36+1.2f*t};}
    static vector<Post> posts(float t){const P h=him(t),g=box(t);return{{h,h,4.2f},{g,g,2.4f},{{189,-190},{94,-230},25},{{0,0},{0,0},5}};}
    static P swell(P p,float t){                                       // how the water goes there
        const float a=.052f*p.x+.031f*p.y-1.9f*t,b=.021f*p.x-.066f*p.y-1.5f*t;return{8.f*sinf(a)+4.2f*cosf(b),3.4f*cosf(a)+6.4f*sinf(b)};}
    Afloat(){
        RNG r{301};
        for(int i=0;i<N;i++){Thing q{};q.kind=i%8==0?0:i%8==4?2:1;q.r=q.kind==0?3.65f:q.kind==2?5.2f:1.75f;q.yaw=r(-PI,PI);
            for(int k=0;k<200;k++){const float z=r(34,165);q.at={z*r(-.86f,.86f),-z};bool room=true;for(auto& o:things)room&=len(o.at-q.at)>o.r+q.r;for(auto& o:posts(0))room&=apart(q.at,o).x>o.r+q.r;if(room)break;}
            things.push_back(q);}
        const int each=PACE/24,steps=int((ENDS-BEGINS)*PACE);const float dt=1.f/PACE;
        for(int s=0;s<=steps;s++){
            const float t=BEGINS+s*dt;if(s%each==0)for(auto& q:things)track.push_back({q.at,q.yaw});
            for(auto& q:things){const P w=swell(q.at,t);const float hold=(q.kind==1?3.f:1.4f)*dt;q.move=q.move+(w-q.move)*hold;q.spin*=1-.5f*dt;q.at=q.at+q.move*dt;q.yaw+=q.spin*dt;}
            for(int sweep=0;sweep<8;sweep++){
                for(size_t i=0;i<things.size();i++)for(size_t j=i+1;j<things.size();j++)meet(things[i],things[j]);
                for(auto& o:posts(t+dt))for(auto& q:things){const P n=apart(q.at,o,true);const float far=apart(q.at,o).x,in=o.r+q.r-far;if(in<=0)continue;q.at=q.at+n*in;const float v=dot2(q.move,n);if(v<0){q.move=q.move-n*(1.2f*v);knocks+=v<-1;}}
            }
        }
    }
    static float dot2(P a,P b){return a.x*b.x+a.y*b.y;}
    static P apart(P p,const Post& o,bool way=false){const P d=o.b-o.a;const float l=dot2(d,d);const P e=p-(o.a+d*(l>0?clamp(dot2(p-o.a,d)/l):0.f));const float far=len(e)+1e-6f;return way?e/far:P{far,0};}
    void meet(Thing& a,Thing& b){
        const P d=a.at-b.at;const float far=len(d)+1e-6f,in=a.r+b.r-far;if(in<=0)return;
        const P n=d/far,side{-n.y,n.x};const float ma=a.r*a.r,mb=b.r*b.r,sum=ma+mb;a.at=a.at+n*(in*mb/sum);b.at=b.at-n*(in*ma/sum);
        const P v=a.move-b.move;const float into=dot2(v,n);if(into>=0)return;
        knocks+=into<-1;a.move=a.move-n*(1.3f*into*mb/sum);b.move=b.move+n*(1.3f*into*ma/sum);
        const float rub=.25f*dot2(v,side);a.spin-=rub/a.r*mb/sum;b.spin-=rub/b.r*ma/sum;                      // a glancing blow turns them
    }
    Place at(int i,float t)const{const int n=things.size(),last=int(track.size())/n-1;const float f=clamp((t-BEGINS)*24,0.f,last-.001f);const int k=int(f);const Place &a=track[k*n+i],&b=track[(k+1)*n+i];return{mix(a.at,b.at,f-k),mix(a.yaw,b.yaw,f-k)};}
};
inline const Afloat& floating(){static const Afloat a;return a;}
}
