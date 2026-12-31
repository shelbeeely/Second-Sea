#pragma once
#include "bodies.h"
#include "flight.h"
#include "luggage.h"
#include "passengers.h"
#include "plunge.h"
// What sinks and drifts round Jack: torn sheets of the hull, a panel, the ribs of a frame, an engine, seats, cases and
// splinters of DF-0301, after the owner's clip (5feaa0e6, 2026-12-30), and what the passengers had with them, after the
// next (37243). They are bodies: they strike him, the cabin and its seats, and one another. Worked out once for every camera,
// where he is (plunge.h).
namespace Crash {
struct Debris : Bodies {
    static constexpr float BEGINS=-1.2f,ENDS=6.2f,LIES=40;                // the opening; and until each only goes on falling as it falls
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
        Builder c(none);c.O=next.at;c.X=next.x;c.Y=next.y;c.Z=next.z;
        for(const auto& m:passengers().all){const Builder o=Passengers::sits(c,m);const auto his=Passengers::bones(m,max(0.f,now));for(const Limb& l:limb)if(l.r>HAND)goes(bodies[i++],l,his[l.joint],o);}
    }
    Section hull{};V sweeps,turns;
    // Its wall, from inside and from outside, and its floor. Both ends are open.
    Touch around(V p,float r)const override{
        Touch t;
        if(p.y<-700){const V c=placed(p)+Dive::CITY;const float in=Rapture::ground({c.x,c.z})+r-c.y;if(in>0){t.deep=in;t.n={0,1,0};t.what=1;}}      // the sea bed
        const V q=hull.in(p);if(q.x>r||q.x<-Hull::LONG-r)return t;
        const float out=sqrtf(q.y*q.y+q.z*q.z);const V off=(hull.y*q.y+hull.z*q.z)*(1/max(out,1e-3f));
        const auto meet=[&](float deep,V n){if(deep>t.deep){t.deep=deep;t.n=n;t.what=4;t.move=sweeps+cross(turns,p-hull.at);}};
        if(out<Hull::R-.6f){meet(out+r-(Hull::R-1.1f),off*-1);if(q.y>Hull::FLOOR-.2f)meet(Hull::FLOOR+r-q.y,hull.y);else meet(r+q.y-Hull::FLOOR+1.9f,hull.y*-1);}
        else if(out<Hull::R+r)meet(Hull::R+r-out,off);
        return t;
    }
    // The cabin takes part of the water in it along, and the rest is not still either.
    V stream(V p,float)const override{
        const V q=hull.in(p);const float past=max(0.f,max(q.x,-Hull::LONG-q.x)),out=max(0.f,sqrtf(q.y*q.y+q.z*q.z)-Hull::R);
        const V eddy{sinf(.11f*p.y+1.3f)+sinf(.07f*p.z),.6f*sinf(.09f*p.x+.05f*p.z),sinf(.08f*p.x-.10f*p.y)};
        return eddy*1.4f+sweeps*(.30f*expf(-(past*past+out*out)/120));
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
    // Something a passenger had, where it is for Jack: so far up the cabin from his eyes, over them and to the right.
    static V aboard(V p){const Sight c({},HEAD,TILT,0);return HANGS+c.ahead*p.x+c.up*p.y+c.right*p.z;}
    void thing(V(*shape)(Builder&),float density,V at,Quat turn,V spin){Body b;b.kind=SLAB;b.density=density;b.r=.06f;Builder w(b.skin);const V h=shape(w);vector<V> p;for(int i:{-1,1})for(int k:{-1,1})for(int e:{-1,1})p.push_back({h.x*i,h.y*e,h.z*k});piece(std::move(b),p,aboard(at),turn,spin);}
    void rod(void(*shape)(Builder&),float half,float r,float density,V at,Quat turn,V spin){Body b;b.kind=RIB;b.density=density;b.r=r;Builder w(b.skin);shape(w);piece(std::move(b),{{-half,0,0},{0,0,0},{half,0,0}},aboard(at),turn,spin);}
    bool clear(V p,float size)const{                                    // nothing else is there yet
        if(around(p,size).deep>0)return false;
        for(const Body& b:bodies){const V d=p-b.at;if(sqrtf(dot(d,d))<size+.8f*(b.size+b.r))return false;}return true;
    }
    template<class Gun> explicit Debris(Gun&& gun,float ends=ENDS){
        low=[](V p){const V c=placed(p)+Dive::CITY;return p.y+Rapture::ground({c.x,c.z})-c.y;};
        sleeps=false;loud=2.5f;fit();furnish();lead(BEGINS-FRAME/STEPS,FRAME/STEPS);
        // In the cabin, on their way past him.
        own=bodies.size();
        thing(Luggage::handbag,1.03f,{18,4.9f,8.6f},euler(.5f,1.1f,.2f),{.18f,.12f,-.10f});
        {Body b;b.kind=RIB;b.density=1.5f;b.r=Luggage::ROUND_PEARL;Builder w(b.skin);Luggage::pearls(w);vector<V> p;for(int i=0;i<24;i+=2)p.push_back(Luggage::pearl(i));piece(std::move(b),p,aboard({12.5f,3.9f,-1.6f}),euler(.35f,.2f,1.0f),{.15f,.1f,.2f});}
        for(int i=0;i<16;i++){Body b;b.kind=RIB;b.density=1.6f;b.r=Luggage::ROUND_PEARL;Builder w(b.skin);w.mat=BRASS;w.id=PEARL;w.ball({},b.r,10);piece(std::move(b),{{-.01f,0,0},{.01f,0,0}},aboard({12+r(-3,3),3.9f+r(-1.8f,1.4f),-1.6f+r(-2.4f,2.6f)}),{1,{}},{});}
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
        // Round it, over the city: the torn hull, a panel, the ribs, the heavy piece.
        sheet(23,17,{-46,-30,-88},euler(.5f,1.05f,.45f),{.15f,.10f,-.12f});
        panel(6.4f,4.6f,{22,-34,-46},euler(.4f,.9f,.3f),{.5f,.2f,.4f});
        sheet(13,10,{34,-24,-58},euler(-.6f,1.2f,.2f),{-.1f,.15f,.12f});
        ribs({38,-38,-40},euler(.9f,.3f,-.4f),{.12f,-.2f,.1f});
        engine({64,-14,-112},euler(.7f,.35f,.5f),{.12f,.2f,-.25f});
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
        run(BEGINS,ends);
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
