#pragma once
#include "bodies.h"
#include "engine.h"
#include "flight.h"
#include "luggage.h"
#include "necklace.h"
#include "passengers.h"
#include "plunge.h"
// What sinks and drifts round Jack: torn sheets of the hull, a panel, the ribs of a frame, an engine, seats, cases and
// splinters of DF-0301, after the owner's clip (5feaa0e6, 2026-12-30), and what the passengers had with them, after the
// next (37243), with the string of pearls (necklace.h) and the engine that cuts down past him (engine.h). They are bodies: they strike him, the cabin and its seats, and one another. Worked out once for every camera,
// where he is (plunge.h).
namespace Crash {
struct Debris : Bodies {
    static constexpr float BEGINS=-1.2f,ENDS=6.2f;
    size_t seats_=0,limbs=0,pistol=0,own=0;                            // the rows of the cabin, his limbs, what he lost, the passengers' things
    struct Limb {unsigned joint;V a,b;float r;};vector<Limb> limb;

    // ---- him and the cabin ------------------------------------------------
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
        limbs=bodies.size();
        for(const Limb& l:limb)bone(l);
    }
    void bone(const Limb& l){Body b{};b.kind=RIB;b.density=1;b.r=l.r;b.led=true;const V d=(l.b-l.a)*.5f;const float h=max(.05f,sqrtf(dot(d,d)));b.points={{-h,0,0},{h,0,0}};b.half={h+l.r,l.r,l.r};b.size=h;bodies.push_back(b);}
    // The backs of the seats, three to a side, and who sits there, but for their hands.
    static constexpr float HAND=.40f;
    void furnish(){
        seats_=bodies.size();
        for(int k=0;k<Hull::ROWS;k++)for(int e:{-1,1}){if(!Hull::row(k,e).there)continue;for(bool back:{false,true}){Body b{};b.kind=SLAB;b.density=1;b.r=.1f;b.led=true;b.half=back?V{1.0f,3.6f,7.1f}:V{2.2f,1.9f,7.1f};b.size=sqrtf(dot(b.half,b.half));bodies.push_back(b);}}
        for(size_t m=0;m<passengers().all.size();m++)for(const Limb& l:limb)if(l.r>HAND)bone(l);
    }
    void lead(float t,float dt)override{
        const float now=t+dt;const auto pose=Jack::rig().transforms(Jack::Motion::Recovery,max(0.f,now),BELOW);
        Mesh none;Builder w(none);body(w,max(0.f,now));
        const auto goes=[&](Body& b,const Limb& l,const Jack::Transform& j,const Builder& w){
            const V a=w.to(j.q.rotate(l.a)+j.t),d=w.to(j.q.rotate(l.b)+j.t)-a,at=a+d*.5f;b.move=(at-b.at)/dt;b.at=at;b.turn=facing(dot(d,d)>1e-6f?d:w.X,w.Z);};
        for(size_t i=0;i<limb.size();i++)goes(bodies[limbs+i],limb[i],pose[limb[i].joint],w);
        hull=section(t);const Section next=section(now);sweeps=(next.at-hull.at)/dt;
        const V turned=(cross(hull.x,next.x)+cross(hull.y,next.y)+cross(hull.z,next.z))*(.5f/dt);turns=turned;size_t i=seats_;
        for(int k=0;k<Hull::ROWS;k++)for(int e:{-1,1}){const auto r=Hull::row(k,e);if(!r.there)continue;for(bool back:{false,true}){Body& b=bodies[i++];const V at=next.out(r.at+(back?V{-2.7f,7.5f,0}:V{0,2.3f,0}));b.move=(at-b.at)/dt;b.at=at;b.turn=facing(next.x,next.y);}}
        if(engine_){Body& b=bodies[engine_-1];const Section w=wing(now);const V at=w.out({0,Engine::WING.y,0});b.move=(at-b.at)/dt;b.at=at;b.turn=facing(w.x,w.y);
            Body& e=bodies[engine_];if(!e.loose){e.at=w.out({3,-Engine::UNDER,0});e.turn=b.turn;e.move=b.move;}}
        Builder c(none);c.O=next.at;c.X=next.x;c.Y=next.y;c.Z=next.z;
        for(const auto& m:passengers().all){const Builder o=Passengers::sits(c,m);const auto his=Passengers::at(m,max(0.f,now));for(const Limb& l:limb)if(l.r>HAND)goes(bodies[i++],l,his[l.joint],o);}
    }
    Section hull{};V sweeps,turns;
    // Its wall, from inside and from outside, and its floor. Both ends are open.
    Touch around(V p,float r)const override{
        const V q=hull.in(p);Touch t;if(q.x>r||q.x<-Hull::LONG-r)return t;
        const float out=sqrtf(q.y*q.y+q.z*q.z);const V off=(hull.y*q.y+hull.z*q.z)*(1/max(out,1e-3f));
        const auto meet=[&](float deep,V n){if(deep>t.deep){t.deep=deep;t.n=n;}};
        if(out<Hull::R-.6f){meet(out+r-(Hull::R-1.1f),off*-1);if(q.y>Hull::FLOOR-.2f)meet(Hull::FLOOR+r-q.y,hull.y);else meet(r+q.y-Hull::FLOOR+1.9f,hull.y*-1);}
        else if(out<Hull::R+r)meet(Hull::R+r-out,off);
        t.what=4;t.move=sweeps+cross(turns,p-hull.at);return t;
    }
    // The cabin takes part of the water in it along, and the rest is not still either.
    V stream(V p,float)const override{
        const V q=hull.in(p);const float past=max(0.f,max(q.x,-Hull::LONG-q.x)),out=max(0.f,sqrtf(q.y*q.y+q.z*q.z)-Hull::R);
        const V eddy{sinf(.11f*p.y+1.3f)+sinf(.07f*p.z),.6f*sinf(.09f*p.x+.05f*p.z),sinf(.08f*p.x-.10f*p.y)};
        V all=eddy*1.4f+sweeps*(.30f*expf(-(past*past+out*out)/120));
        if(engine_&&bodies.size()>engine_){const Body& b=bodies[engine_];const V d=p-b.at;const float far=dot(d,d);if(far>1)all+=b.move*(.45f*expf(-far/260));}      // so does the engine
        return all;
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
    // 2.8 tonnes, and the water runs through it, so it comes to 7.7 m/s. The engine (engine.h) still hangs on a piece of
    // the wing, which the swell carries towards him at a metre a second, burning. Its nose faces him. The front mount goes first,
    // the nose drops, and then it tears off, comes at him and cuts down past him as he turns over. The place is looked for with
    // the owner's table of the clip, so that he sees all of that. Nose to tail is its x.
    static constexpr float SWINGS=1.97f,TEARS=2.63f,FACES=.40f;static constexpr V OVER{-4.8f,0,-61.3f},DRIFTS{5.2f,0,8.6f};
    static Section wing(float t){Section s=Sight({},FACES,.05f+.012f*sinf(.9f*t),.03f+.015f*sinf(1.3f*t+1)).axes();s.at=OVER+DRIFTS*t+V{.5f*sinf(.5f*t),-4.6f+.35f*sinf(1.1f*t),0};return s;}
    V hung(const Body& placed,int i,V p,float t)const override{return i==int(engine_)?wing(t).out(V{3,-Engine::UNDER,0}+p):placed.out(p);}
    size_t engine_=0;
    void engine(){
        {Body b{};b.kind=SLAB;b.density=1;b.r=.1f;b.led=true;b.half=Engine::WING;b.size=sqrtf(dot(b.half,b.half));{const Section w=wing(BEGINS-FRAME/STEPS);b.at=w.out({0,Engine::WING.y,0});b.turn=facing(w.x,w.y);}engine_=bodies.size()+1;bodies.push_back(b);}
        Body b;b.kind=RIB;b.density=2.8f;b.r=6.2f;b.free=SWINGS;b.lets=TEARS;b.sharp=.6f;{Builder w(b.skin);Engine::shape(w);b.whole=b.skin;}b.turn={1,{}};b.half={b.r,b.r,b.r};
        add(std::move(b),{{-10,0,0},{-2,0,0},{6,0,0},{16,0,0}});Body& c=bodies.back();const Section s=wing(BEGINS);c.turn=facing(s.x,s.y);c.at=s.out({3,-Engine::UNDER,0});c.pins={{Engine::REAR-3,Engine::UNDER-3.5f,0}};c.spin={1e-4f,0,0};
    }
    void falls(Mesh& m,float t)const{                                   // what of it the solver does not draw
        Builder w(m);const Section s=wing(t);w.O=s.at;w.X=s.x;w.Y=s.y;w.Z=s.z;Engine::wing(w);
        const Pose p=pose(engine_,t);Builder f(m);const V middle=p.turn.rotate({-3,0,0});f.O=p.at+middle;f.X=p.turn.rotate({1,0,0});f.Y=p.turn.rotate({0,1,0});f.Z=p.turn.rotate({0,0,1});
        Engine::fan(f,.185f*max(0.f,pose(engine_,TEARS).at.y-p.at.y));
    }
    void draw(Mesh& m,float t)const{Bodies::draw(m,t);falls(m,t);string.draw(m,t);}
    Necklace string;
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
    void suitcase(float k,V at,Quat turn,V spin,uint32_t dyed=0){
        Body b;b.kind=SLAB;b.density=r(1.01f,1.05f);b.r=.1f;Builder w(b.skin);w.k=k;w.mat=BRONZE;w.id=dyed;w.box(-3,3,-.95f,.95f,-2,2,.32f);
        w.mat=IRON;w.id=0;for(float x:{-2.f,2.f})w.box(x-.16f,x+.16f,-.99f,1.0f,-2.04f,2.04f,.02f);w.tube({{-.65f,0,2},{-.65f,0,2.6f},{.65f,0,2.6f},{.65f,0,2}},.12f);
        piece(std::move(b),board(V{3,.95f,2}*k),at,turn,spin);
    }
    // Something a passenger had, where it is for Jack: so far up the cabin from his eyes, over them and to the right.
    static V aboard(V p){const Sight c({},HEAD,TILT,0);return HANGS+c.ahead*p.x+c.up*p.y+c.right*p.z;}
    void thing(V(*shape)(Builder&),float density,V at,Quat turn,V spin){Body b;b.kind=SLAB;b.density=density;b.r=.06f;Builder w(b.skin);const V h=shape(w);vector<V> p;for(int i:{-1,1})for(int k:{-1,1})for(int e:{-1,1})p.push_back({h.x*i,h.y*e,h.z*k});piece(std::move(b),p,aboard(at),turn,spin);}
    void rod(void(*shape)(Builder&),float half,float r,float density,V at,Quat turn,V spin){Body b;b.kind=RIB;b.density=density;b.r=r;Builder w(b.skin);shape(w);piece(std::move(b),{{-half,0,0},{0,0,0},{half,0,0}},aboard(at),turn,spin);}
    bool clear(V p,float size)const{                                    // nothing else is there yet
        if(around(p,size).deep>0)return false;
        for(const Body& b:bodies){const V d=p-b.at;if(sqrtf(dot(d,d))<size+.8f*(b.size+b.r))return false;}return true;
    }
    template<class Gun> explicit Debris(Gun&& gun){
        sleeps=false;loud=2.5f;fit();furnish();lead(BEGINS-FRAME/STEPS,FRAME/STEPS);
        // In the cabin, on their way past him.
        own=bodies.size();
        thing(Luggage::handbag,1.03f,{18,4.9f,8.6f},euler(.5f,1.1f,.2f),{.18f,.12f,-.10f});
        thing(Luggage::bag,1.02f,{20,3.6f,-5.6f},euler(.4f,.9f,-.5f),{-.1f,.2f,.2f});
        rod(Luggage::flask,1.0f,.40f,1.3f,{15,-1.2f,-3.0f},euler(.6f,.3f,.5f),{.2f,.4f,.3f});
        thing(Luggage::shoe,1.08f,{9.5f,-1.0f,-4.6f},euler(1.2f,1.0f,.3f),{.3f,-.2f,.3f});
        thing(Luggage::shoe,1.08f,{27,1.4f,4.4f},euler(.2f,.4f,1.3f),{-.3f,.2f,.1f});
        rod(Luggage::spoon,.95f,.07f,2.2f,{7.2f,2.6f,2.0f},euler(.5f,.2f,.5f),{.3f,.3f,-.4f});
        rod(Luggage::fork,.95f,.07f,2.2f,{12,3.5f,-4.2f},euler(-.6f,.5f,.9f),{-.3f,.2f,.5f});
        thing(Luggage::cap,1.02f,{30,2.6f,8.5f},euler(.8f,.7f,-.2f),{.2f,.2f,.2f});
        thing(Luggage::book,1.06f,{19,3.6f,-1.0f},euler(.3f,1.2f,.6f),{.3f,-.4f,.2f});
        rod(Luggage::bottle,1.1f,.38f,1.25f,{31,2.0f,-2.4f},euler(1.0f,.6f,.2f),{.3f,.2f,-.3f});
        for(int i=0;i<4;i++){Body b;b.kind=SLAB;b.density=1.10f;b.r=.05f;Builder w(b.skin);const float bend=r(-.45f,.45f);const V h=Luggage::paper(w,bend);V at;for(int k=0;k<30;k++){at=aboard({r(16,44),r(1,6),(i%2?1:-1)*r(9,13)});if(clear(at,1.2f))break;}piece(std::move(b),board(h),at,any(),{r(-.5f,.5f),r(-.5f,.5f),r(-.5f,.5f)});}
        for(V at:{V{39,3.4f,5.5f},V{46,-1.0f,-3.0f},V{-6,3.4f,8.0f}})suitcase(r(.62f,.85f),aboard(at),any(),{r(-.3f,.3f),r(-.3f,.3f),r(-.3f,.3f)});
        thing(Luggage::pipe,1.12f,{15,1.4f,-7.0f},euler(.4f,1.2f,.3f),{.3f,.2f,-.3f});
        thing([](Builder& b){return Luggage::hat(b);},1.02f,{37,.9f,1.0f},euler(.6f,.5f,.4f),{.2f,.3f,.1f});
        thing(Luggage::camera,1.35f,{33,5.6f,-6.0f},euler(.9f,.6f,-.4f),{.2f,-.2f,.3f});
        suitcase(.52f,aboard({24,-.8f,5.6f}),euler(.5f,.9f,.3f),{.1f,.2f,-.2f},YELLOW);
        thing(Luggage::vest,1.02f,{42,-.6f,6.2f},euler(.3f,1.1f,.5f),{-.2f,.1f,.2f});
        // Round it, over the city: the torn hull, a panel, the ribs, the heavy piece.
        sheet(23,17,{-46,-30,-88},euler(.5f,1.05f,.45f),{.15f,.10f,-.12f});
        panel(6.4f,4.6f,{22,-34,-46},euler(.4f,.9f,.3f),{.5f,.2f,.4f});
        sheet(13,10,{34,-24,-58},euler(-.6f,1.2f,.2f),{-.1f,.15f,.12f});
        ribs({38,-38,-40},euler(.9f,.3f,-.4f),{.12f,-.2f,.1f});
        engine();
        sheet(20,14,{-74,-44,-120},euler(.2f,.5f,-.6f),{.2f,.1f,.1f});
        sheet(16,20,{72,-30,-150},euler(1.1f,.8f,.2f),{-.1f,.2f,.1f});
        sheet(26,12,{8,-16,-170},euler(-.4f,1.3f,.5f),{.1f,.1f,.2f});
        seats({-34,-22,-52},euler(.8f,.5f,-.3f),{.2f,.15f,.1f});
        seats({30,-52,-92},euler(-.7f,-.4f,.6f),{-.15f,.1f,.2f});
        seats({-8,-30,-104},euler(2.1f,.7f,.2f),{.1f,-.2f,.1f});
        for(V at:{V{-22,-30,-60},V{12,-26,-74},V{-30,-56,-70},V{46,-40,-66},V{56,-26,-88},V{-58,-20,-76},V{16,-48,-120},V{-20,-36,-138}})suitcase(r(.7f,1.05f),at,any(),{r(-.4f,.4f),r(-.4f,.4f),r(-.4f,.4f)});
        // What he was given to carry goes down between him and the city.
        pistol=bodies.size();{Body b;b.kind=SLAB;b.density=1.25f;b.r=.03f;Builder w(b.skin);gun(w);piece(std::move(b),board({1.15f,.55f,.2f}),{7,-36,-24},euler(.3f,.4f,.7f),{.3f,.5f,1.1f});}
        for(int i=0;i<130;i++){
            Body b;b.kind=SLAB;b.density=r(1.05f,1.6f);b.r=.05f;const float w=.12f+.98f*sq(r());Builder m(b.skin);m.mat=i%3?IRON:BRASS;const float thin=.05f+.06f*r();
            m.slab({{-w,-w*r(.3f,.5f)},{w*r(.6f,1),-w*.45f},{w,w*r(.2f,.5f)},{-w*r(.2f,.9f),w*.5f}},-thin,thin);for(auto& f:b.skin.face)for(V* v:{&f.a,&f.e,&f.f})*v={v->x,v->z,-v->y};for(auto& s:b.skin.skin)for(V& n:s.n)n={n.x,n.z,-n.y};
            V at;for(int k=0;k<20;k++){at=i<34?aboard({r(-14,46),r(-6,6),r(-14,14)}):V{r(-90,90),r(-70,-8),r(-150,-8)};if(clear(at,w))break;}
            piece(std::move(b),board({w,thin,w*.48f}),at,any(),{r(-1.5f,1.5f),r(-1.5f,1.5f),r(-1.5f,1.5f)});
        }
        run(BEGINS,ENDS);
        tears();
    }
    // The string goes among all that, too light to move any of it. Where it tears and how hard it was shaken are looked for, so
    // that he sees it as in the clip, by the owner's table of its tracks: an open loop close by, as large, that lasts.
    void tears(V place={19.5f,1.2f,8.3f},Quat turn=euler(-.11f,1.13f,.92f),float shaken=.33f){
        string.begin(aboard(place),turn,shaken);const vector<Body> kept=bodies;
        for(float t=Necklace::BEGINS;t<ENDS;t+=FRAME){
            string.keep();V mid;for(auto& b:string.beads)mid+=b.at/float(Necklace::BEADS);
            const float dt=FRAME/Necklace::STEPS;
            for(int s=0;s<Necklace::STEPS;s++){
                const float now=t+s*dt;if(s%5==0){lead(now,5*dt);for(size_t i=0;i<bodies.size();i++)if(!bodies[i].led){const Pose p=pose(i,now+5*dt);bodies[i].move=(p.at-bodies[i].at)/(5*dt);bodies[i].at=p.at;bodies[i].turn=p.turn;}}
                string.step(now,dt,[&](V p,float t){return stream(p,t);},[&](V p,float r){V out;const Touch h=around(p,r);if(h.deep>0)out+=h.n*h.deep;for(const Body& b:bodies){const Touch c=within(b,p+out,r);if(c.deep>0)out+=c.n*c.deep;}return out;});
            }
        }
        bodies=kept;
    }
};

}
