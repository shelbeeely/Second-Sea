#pragma once
#include "plate.h"
#include "wreck.h"
#include "flight.h"
#include "bubble.h"
#include "bolt.h"
#include "jack.h"
#include "title.h"
#include "bolex.h"
#include "flotsam.h"

namespace Crash {
// Up in the storm: 0:06 to 0:10.5. Camera space is in decimetres, looking down -Z. What was under water before is in under.h.
// The tail stays at the surface while the piece of the cabin goes down.
// At 02:03 in the gameplay the lettering reads from the tip towards the water.
// What Jack was given to carry, with a note: the box, its ribbon undone, and what was in it. Nobody says so here.
// A sheet of wet paper from `o` along `u` and `v`, creased, with its far edge torn. `loose` is how far it stands off.
inline void sheet(Builder& b,V o,V u,V v,float loose,float torn,int nx,int ny,float seed){
    const V out=norm(cross(u,v));const float lu=sqrtf(dot(u,u)),lv=sqrtf(dot(v,v));
    const auto at=[&](float x,float y){
        const float X=x*lu+seed,Y=y*lv,edge=1+torn*(.6f*field.f(X*1.7f,seed)+.4f*field.f(X*6,seed+4)),crease=1-2*fabsf(field.n(X*1.1f+.5f*Y,Y*1.3f+seed)),fine=field.f(X*5,Y*5+seed),held=clamp(12*min(x,1-x));      // its sides stay where they are, so that two sheets meet
        return o+u*x+v*(y*edge)+out*(loose*(.6f*sinf(PI*clamp(x))*sinf(PI*min(1.f,y))+held*(.55f*crease+.16f*fine)));};
    const auto n=[&](float x,float y){const float e=.25f/nx,g=.25f/ny;return norm(cross(at(x+e,y)-at(x-e,y),at(x,y+g)-at(x,y-g)));};
    for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){const float x0=i/float(nx),x1=(i+1)/float(nx),y0=j/float(ny),y1=(j+1)/float(ny);const V p=at(x0,y0),q=at(x1,y0),r=at(x1,y1),t=at(x0,y1);
        b.smoothTri(p,q,r,n(x0,y0),n(x1,y0),n(x1,y1));b.smoothTri(p,r,t,n(x0,y0),n(x1,y1),n(x0,y1));}
}
// A flat ribbon through some places, `wide` to each side there, a little hollow as satin is.
inline void ribbon(Builder& b,const vector<V>& path,const vector<V>& wide){
    const int last=int(path.size())-1,fine=8,across=4;
    const auto curve=[&](const vector<V>& p,float t){const int i=min(last-1,int(t));const float f=t-i;const V &p1=p[i],&p2=p[i+1],p0=i?p[i-1]:p1*2-p2,p3=i+2<=last?p[i+2]:p2*2-p1;
        return (p1*2+(p2-p0)*f+(p0*2-p1*5+p2*4-p3)*(f*f)+(p1*3-p0-p2*3+p3)*(f*f*f))*.5f;};
    const auto at=[&](float t,float u){const V way=curve(path,min(last-.001f,t+.02f))-curve(path,max(0.f,t-.02f)),s=curve(wide,t);return curve(path,t)+s*u+norm(cross(s,way))*(.22f*sqrtf(dot(s,s))*(u*u-.5f)*(1+.5f*sinf(9*t)));};
    const auto n=[&](float t,float u){return norm(cross(at(min(last-.001f,t+.03f),u)-at(max(0.f,t-.03f),u),at(t,u+.1f)-at(t,u-.1f)));};
    for(int i=0;i<last*fine;i++)for(int k=0;k<across;k++){const float t0=float(i)/fine,t1=min(last-.001f,float(i+1)/fine),u0=2.f*k/across-1,u1=2.f*(k+1)/across-1;const V p=at(t0,u0),q=at(t1,u0),r=at(t1,u1),e=at(t0,u1);
        b.smoothTri(p,q,r,n(t0,u0),n(t1,u0),n(t1,u1));b.smoothTri(p,r,e,n(t0,u0),n(t1,u1),n(t0,u1));}
}
inline void gift(Builder& b){
    b.mat=PLATE;constexpr float T=.10f;                                 // the board is a centimetre thick where it is folded over
    for(int e:{-1,1}){
        const float E=float(e);
        b.id=4*Flight::NAVY;sheet(b,{-3*E,0,2*E},{6*E,0,0},{0,1.78f,0},.055f,.10f,40,12,3+2*E);sheet(b,{3*E,0,2*E},{0,0,-4*E},{0,1.78f,0},.055f,.10f,28,12,11+2*E);
        b.id=PAPER;sheet(b,{3*E,.02f,(2-T)*E},{-6*E,0,0},{0,1.66f,0},.03f,.03f,20,6,23+2*E);sheet(b,{(3-T)*E,.02f,-2*E},{0,0,4*E},{0,1.66f,0},.03f,.03f,14,6,31+2*E);
        b.quad({-3*E,1.66f,2*E},{3*E,1.66f,2*E},{(3-T)*E,1.66f,(2-T)*E},{-(3-T)*E,1.66f,(2-T)*E});b.quad({3*E,1.66f,2*E},{3*E,1.66f,-2*E},{(3-T)*E,1.66f,-(2-T)*E},{(3-T)*E,1.66f,(2-T)*E});
    }
    b.id=4*Flight::NAVY;b.quad({-3,0,-2},{-3,0,2},{3,0,2},{3,0,-2});
    b.id=COVER;for(int i=0;i<5;i++){const float x=-2.4f+1.0f*i;sheet(b,{x,.5f,-1.5f+.2f*i},{1.3f,.15f,.5f*(i%2?1:-1)},{.2f*(i%3-1),1.35f+.12f*(i%2),.6f},.16f,.25f,12,10,41+7.f*i);}      // tissue, that what was in it lay in
    b.id=4*Flight::YELLOW;                                             // the ribbon, trailing in the water
    ribbon(b,{{-3.16f,.78f,1.2f},{-3.10f,.80f,2.0f},{-2.6f,.82f,2.12f},{0,.88f,2.14f},{2.6f,.84f,2.12f},{3.3f,.74f,2.25f},{4.4f,.34f,2.8f},{5.3f,.22f,2.5f},{6.3f,.16f,1.9f},{7.0f,.12f,2.1f}},
        {{0,.2f,0},{0,.2f,0},{0,.2f,0},{0,.2f,0},{0,.2f,0},{.02f,.2f,.03f},{.05f,.15f,.13f},{.02f,.04f,.2f},{.05f,.05f,.19f},{.1f,.02f,.17f}});
    ribbon(b,{{.05f,.05f,2.13f},{.02f,1.0f,2.17f},{-.05f,1.72f,2.14f},{-.35f,2.25f,2.25f},{-1.0f,2.42f,2.55f},{-1.55f,2.0f,2.85f},{-1.45f,1.5f,2.95f},{-1.9f,1.05f,3.1f},{-2.7f,.55f,3.5f},{-3.4f,.15f,3.9f}},
        {{.2f,0,0},{.2f,0,0},{.2f,0,0},{.18f,.06f,.05f},{.05f,.12f,.16f},{.02f,.05f,.2f},{.08f,.02f,.18f},{.06f,.1f,.16f},{.05f,.06f,.18f},{.08f,.02f,.18f}});
    b.id=COVER;b.tube({{2.5f,.84f,2.16f},{3.2f,.62f,1.6f},{3.75f,.42f,-.3f},{3.95f,.38f,-.6f}},.022f,.022f,5);      // the card on its string
    sheet(b,{3.8f,.35f,-1.4f},{2.4f,0,.15f},{0,.02f,1.6f},.05f,.01f,10,8,77);
}
inline void pistol(Builder& b){                                        // 22 cm long
    b.mat=IRON;
    b.tube({{0,0,0},{1.35f,0,0}},.085f,.075f,10);b.tube({{.1f,-.13f,0},{.95f,-.13f,0}},.05f,.05f,8);
    b.tube({{-.42f,-.02f,0},{.02f,-.02f,0}},.19f,.19f,12);
    b.tube({{-.80f,.02f,0},{.05f,.05f,0}},.09f,.09f,8);b.tube({{-.80f,.10f,0},{-.92f,.24f,0}},.05f,.04f,6);
    b.tube({{-.12f,-.18f,0},{-.20f,-.42f,0},{-.46f,-.44f,0},{-.58f,-.18f,0}},.03f,.03f,6);
    b.mat=BRASS;b.tube({{-.68f,-.02f,0},{-.86f,-.45f,0},{-1.02f,-.92f,0}},.12f,.15f,10);
}
constexpr float TAIL=Slick::TAIL.y,ROUND_HIM=400;  // how far off it is, in decimetres, and how far what floats is drawn here
struct Lies {V x,y,z,at;float k;V in(V p)const{p=p-at;return V{dot(p,x),dot(p,y),dot(p,z)}/k;}V out(V d)const{return x*d.x+y*d.y+z*d.z;}};      // how a near piece lies before the lens
constexpr float OWN=-7;                            // in uv[0].y: uv[0].x is which of them it is
template<class Sea> vector<Lies> surfaceDebris(Mesh& m,Sea sea,float t){          // `sea` is how high the water stands there, seen from the lens
    // The tail of a 707 to scale: flight.h. Broken end down, its fin in profile, its number still above the water.
    Builder tail(m);
    const V right{1,0,0},ahead{0,0,-1};
    const auto pose=Wreck::tail(t,right,ahead);tail.X=pose.x;tail.Y=pose.y;tail.Z=pose.z;
    tail.O=V{Slick::TAIL.x,sea(Slick::TAIL.x,-TAIL,60),-TAIL}-pose.x*Slick::tail(t).under;
    Flight::tail(tail,Flight::AFLOAT);

    Builder wing(m);
    const auto lies=Wreck::wing(t,right,ahead);wing.X=lies.x;wing.Y=lies.y;wing.Z=lies.z;
    wing.O={Slick::WING.x,-2+1.2f*sinf(t*3)+sea(Slick::WING.x,-Slick::WING.y,50),-Slick::WING.y};Wreck::wing(wing);
    // What floats round him: flotsam.h. What is farther off is drawn with the lighthouse.
    const Afloat& all=floating();vector<Lies> lie;
    for(int i=0;i<Afloat::N;i++)if(len(all.at(i,t).at)<ROUND_HIM){
        Builder b(m);all.lies(b,i,t,[&](P p,float foot){return sea(p.x,p.y,foot);});const size_t first=m.skin.size();Afloat::shape(b,all.things[i].kind,all.things[i].one%Afloat::VARIANTS);
        for(size_t j=first;j<m.skin.size();j++)m.skin[j].uv[0]={float(lie.size()),OWN};
        lie.push_back({b.X,b.Y,b.Z,b.O,b.k});}
    return lie;
}
// With his own eyes: the lens is on his head, and all of him but his head is there to be seen.
// In the swell he treads water half turned from the tower, looks over his left shoulder at it and lifts that hand to it.
// It is the same pose for every camera. His own lens is where his eyes are, so his hand hangs on his arm.
inline Jack::Look afloat(Builder& b,float t){
    b.yaw(2.43f+.16f*sinf(2.3f*t));
    const V to{0,.02f,-1};return {{dot(to,b.X),dot(to,b.Y),dot(to,b.Z)},.85f};
}
inline void hand(Builder& b,float t){
    const auto& rig=Jack::rig();const auto look=afloat(b,t);
    b.O=b.dir(Jack::gaze(rig,Jack::Motion::Surface,t,look,.8f).at)*-1+V{0,10,0};
    rig.draw(b,Jack::Motion::Surface,t,Jack::View::Own,look);
}
// What sinks round him before: see under.h for how that is drawn.
inline const Debris& sinking(){static const Debris d{[](Builder& b){pistol(b);}};return d;}
// The night round it, after the owner's painting (37192): low in a high sea, the black tower over us on the right with its
// entrance alight, pale violet haze and bolts behind it, rain on the slant, and the tail burning on the left.
constexpr float LEVEL=596;                         // the row of the horizon: one looks up out of the trough
// The bolts of the painting.
constexpr Fork FORKS[]={{.80f,.55f,{1690,500},{1545,185},3.4f,6,.05f,31},{1.85f,1.f,{1190,330},{1085,20},4.2f,8,-.05f,23},{1.85f,.8f,{1265,410},{1205,60},2.4f,6,.06f,41},{3.05f,.85f,{1745,560},{1590,120},4.4f,7,-.05f,17}};
constexpr uint32_t SWIMMER=30001;
struct Storm {
    static constexpr float CLOCK=31.8f,FAR=730,SIZE=1120/FAR;
    static constexpr float BACK=52,UP=5;           // from outside: 5 m behind the lens that is with him, and half a metre higher (owner, 2026-12-30)
    Mesh man;                                      // Jack as the other two see him, as he lies there
    Plate night;float ride=0,flash=0;              // the lens rides the swell: how high just now
    View home;V o{0,10,0};                         // the lens of the two that are with him; and this one, from there
    Storm(Plate& p,float t,float level):night((CLOCK+t)*FPS,p.w,p.cache,p.shape()){
        Cut& c=night.c;
        c.lens=1120;c.size=SIZE;c.horizon=level;c.line=1500;c.yaw=.62f;c.lamp={1335,level};
        c.skyX+=700;c.gale=c.rain=1;c.cover=1;c.clear=.12f;c.moonrise();           // the moon is behind the cloud
        c.wind=1;c.power=.5f;c.turn=-1.2f+.45f*t;c.beat=3;                                       // no bolts but ours
        for(const Fork& f:FORKS)flash=max(flash,f.power*burns(f,t));
        night.squall=.42f*flash;
        night.moon=night.cam=c.view();night.toss(2.f);night.ocean.calm=1;
        ride=night.ocean.height({night.cam.eye.x,night.cam.eye.z},30);
        c.lamp.y=level-(368-10-ride)*SIZE;
        home=c.view();
        if(p.pov==Plate::WIDE&&!Opening::sign()){              // straight back from the tower, so that it stays in the gap of the words
            c.size=1120/(FAR+BACK);c.lamp.y=level-(368-10-UP-ride)*c.size;
            const V d=c.view().eye-home.eye;o={dot(d,home.right),10+d.y,-dot(d,home.fwd)};
        }
        night.moon=night.cam=c.view();night.set=Scene{};night.rig=Rig{};night.stage();
        for(const Fork& f:FORKS)if(const float on=f.power*burns(f,t);on>.004f)night.strikes({f.top.x,level-f.top.y},{f.foot.x,level-f.foot.y},on);
        night.sky();
        // Backlight the spray behind the tower before tracing the coast.
        night.box(0,0,WIDTH,HEIGHT,[&](V& o,float x,float y){
            float veil=bell((x-1330)/480)*bell((y-460)/280);
            o+=V{.82f,.68f,1.f}*(veil*(.020f+.08f*flash));
        });
        for(const Fork& f:FORKS)night.fork(f,t,level);
        night.lent=ROUND_HIM;night.kindle(t);
        night.mirror();night.shaft(false);swims(p,t);night.water();night.patter();for(size_t i=night.blazes.size();i-->1;)night.burn(night.blazes[i]);night.lighthouse();      // the near one comes last, with the wreck in it
        foot(t,level);night.spray();night.aglow(true);night.shaft(true);night.glare();
        p.img=night.img;p.dazzle=night.dazzle;
    }
    // He floats a few metres before the lens of the follow film, and the same swell lifts him that lifts the lens: a crest of it runs under him.
    void swims(const Plate& p,float t){
        const P h=Afloat::him(t);const V w=home.eye+home.right*h.x-home.fwd*h.y;const float water=height(h.x,h.y,5),line=6.9f+1.18f*tanhf(water*.24f);
        night.ocean.heave={{w.x,w.z},{home.fwd.x,home.fwd.z},line-water};night.ocean.crest+=max(0.f,line-water)+.8f;night.ocean.lap={{w.x,w.z},.55f,night.c.now};
        if(p.pov==Plate::JACK)return;                          // he sees himself in his own place: hand()
        Builder b(man);b.id=SWIMMER;const auto look=afloat(b,t);b.O={h.x,line-4.4f+.6f*sinf(4*t),h.y};
        Jack::rig().draw(b,Jack::Motion::Surface,t,Jack::View::Body,look);
        night.skirt.add(man,night.ocean,[&](V q){return V{0,home.eye.y-10,0}+V{home.eye.x,0,home.eye.z}+out(q);});
    }
    V out(V q)const{return home.right*q.x+V{0,q.y,0}-home.fwd*q.z;}          // a direction, from the lens to the world
    // Spray and haze round its foot only: over that it stands clear and black.
    void foot(float t,float level){
        night.box(850,level-260,WIDTH,level+30,[&](V& o,float x,float y){
            const float bank=.5f+.6f*field.f(x*.7f-t*30,y*1.4f+t*18)+.3f*field.f(x*2.1f-t*60,y*3.3f);
            o=mix(o,V{.21f,.195f,.225f}*(.8f+1.3f*flash),clamp(.80f*ss(.15f,.95f,bank)*expf(-max(0.f,level-y)/85)*ss(850,1050,x)*ss(level+30,level-12,y)));
        });
    }
    // The sea at a place given from the lens, as high as it looks from there.
    float height(float x,float z,float foot)const{const V w=home.eye+home.right*x-home.fwd*z;return night.ocean.height({w.x,w.z},foot)-ride;}
};
// SECOND SEA comes up out of the same swell, behind Jack and the tail and before the fires.
inline void title(Plate& p,const Storm& storm,const vector<unsigned char>& front,float bob,float t){
    typedef Hoist G;const vector<V> was=p.img;
    const auto row=[&](float x){                          // where the sea stands at that distance
        return LEVEL+bob-1120*(storm.height((x-960)/1120*G::AWAY,-G::AWAY,8)-10)/G::AWAY;
    };
    vector<float> line(p.w);for(int i=0;i<p.w;i++)line[i]=row((i+.5f)*p.px-p.ox);
    p.stack(p.air,p.img,8);
    const Cut kept=p.c;
    p.c.sun=storm.night.c.sun;p.c.cover=.75f;p.c.city=0;p.c.horizon=LEVEL+bob;p.c.lens=1120;p.c.lamp=storm.night.c.lamp;
    p.hoist(G::OPENS+t,LEVEL+bob+11200/G::AWAY,line,         // it hangs over still water, however the swell runs under it
            V{.30f,.105f,.022f}*(.9f+.2f*field.n(t*7,3)));
    p.c=kept;
    for(size_t i=0;i<was.size();i++)if(front[i])p.img[i]=was[i];
}
// The owner's words, painted on the glass of the lens. If there is a sign, once it is out of the water and still.
inline void words(Plate& p,float bob,float t){
    typedef Hoist G;typedef Opening O;static const Tagline line(O::sign()?"shots/tagline.bin":"shots/stacked.bin");
    if(!O::sign()){
        const float small=Gate::open?min(1.f,.90f*Gate::open->across(p.cam.F)/860):1,SIZE=O::SIZE*small;          // a 16 mm lens on 16 mm film sees less: there they are written closer about the tower
        p.tagline(line,(t-O::BEGINS)*O::PACE,1,{O::TOWER.x+(O::PAGE.x/2-O::GAP.x)*SIZE,O::TOWER.y+bob},O::PAGE.x*SIZE);return;}
    p.tagline(line,(G::OPENS+t-G::STILL)*G::BRUSH,1,{G::X,G::WORDS+bob},G::WIDE);
}
inline void draw(Plate& p,float t){
    Mesh m;
    const float bob=7*sinf(2.2f*t)+3*sinf(4.7f*t);
    const Storm storm(p,t,LEVEL+bob);const auto lie=surfaceDebris(m,[&](float x,float z,float foot){return storm.height(x,z,foot);},t);
    {                                                          // adrift between the tail and the tower
        Builder b(m);const float a=.5f+.10f*t+.08f*sinf(1.7f*t),x=Afloat::box(t).x,z=Afloat::box(t).y;
        b.X={cosf(a),.10f*sinf(2.1f*t),-sinf(a)};b.X=norm(b.X);b.Z=norm(cross(b.X,{0,1,0}));b.Y=cross(b.Z,b.X);b.O={x,storm.height(x,z,5)+.2f,z};b.X=b.X*.6f;b.Y=b.Y*.6f;b.Z=b.Z*.6f;gift(b);
    }
    for(size_t i=0;i<storm.man.face.size();i++){m.face.push_back(storm.man.face[i]);m.skin.push_back(storm.man.skin[i]);}
    m.build();
    vector<unsigned char> front(p.img.size());    // what stands before the sign
    // From where the lens is that is with him to the world, and back.
    const V root=V{storm.home.eye.x,storm.home.eye.y-10,storm.home.eye.z};
    const auto world=[&](V q){return root+storm.out(q);};const auto local=[&](V q){q=q-root;return V{dot(q,storm.home.right),q.y,-dot(q,storm.home.fwd)};};
    p.box(0,0,WIDTH,HEIGHT,[&](V& out,float x,float y){
        float u=(x-960)/1120,v=(LEVEL+bob-y)/1120;
        const V d=norm({u,v,-1}),o=storm.o;const Plate& night=storm.night;
        // The light of what a look meets.
        RNG dice{hash32(uint32_t(x*8)*73856093u^uint32_t(y*8)*19349663u^uint32_t(t*24)*83492791u)};
        const auto light=[&](V from,V d,const Hit& h){
            auto& k=m.skin[h.tri];V col;
            V n=norm(k.n[0]*(1-h.u-h.v)+k.n[1]*h.u+k.n[2]*h.v);const V q=from+d*h.t;
            Patina made;const bool own=k.uv[0].y==OWN&&k.id>=BARE&&k.id<PAINTS;
            if(own){const Lies& l=lie[size_t(k.uv[0].x)];const V e=dot(n,d)>0?n*-1:n;made=patina(k.id,k.mat,l.in(q),{dot(e,l.x),dot(e,l.y),dot(e,l.z)},.6f*apart(q,o)*p.px/1120/l.k);n=norm(e+l.out(made.tilt));}
            float rim=sq(1-fabsf(dot(n,d)));
            float albedo=k.mat==STONE?1.f:k.mat==IRON?.22f:.55f;
            const V face=dot(n,d)>0?n*-1:n,here=world(q);V burns=night.fires.on(here,storm.out(face));
            // Unless something stands between: a look at a few places in the flames.
            if(luma(burns)>.01f){int seen=0;for(int i=0;i<6;i++){const V to=local(night.fires.one(here,(i+dice())/6,dice(),dice()))-q;const float far=sqrtf(dot(to,to));Hit s;s.t=far;seen+=!m.cast<true>(q+face*.4f,to/far,s);}burns*=seen/6.f;}
            // What is wet mirrors the sky and the flames, most of all at its edges.
            const V back=d-face*(2*dot(d,face));const float fres=.04f+.96f*powf(1-fabsf(dot(n,d)),5);
            const auto wet=[&]{
                V sum;const int LOOKS=p.close()?12:4;
                for(int i=0;i<LOOKS;i++){const V mirror=norm(back+(V{dice(),dice(),dice()}-V{.5f,.5f,.5f})*.06f);Hit s;s.t=200;if(m.cast<true>(q+face*.4f,mirror,s))continue;
                    const V fire=night.fires.flames(here,storm.out(mirror));sum+=night.haze*clamp(.6f+mirror.y)+fire*min(1.f,2/(luma(fire)+1e-4f));}
                return sum*(fres/float(LOOKS));};
            if(k.id==SWIMMER){
                // The storm from above, the burning fuel, the lamp before him; and what is wet shines at its edges.
                const V paint=Jack::Rig::dress(k,h.u,h.v,apart(q,o)/1700).ink;const float fire=.7f*luma(burns),lamp=max(0.f,dot(n,norm(V{.30f,.30f,-.90f})));
                col=paint*(V{.10f,.165f,.20f}*((.55f+.45f*n.y)*(1+5*storm.flash))+burns+V{1,.72f,.38f}*(.25f*lamp))
                    +(night.haze*clamp(.6f+back.y)+night.fires.gleam(here,storm.out(back),12))*fres+V{.32f,.46f,.55f}*(rim*.45f*storm.flash*(.6f+.4f*n.y));
                // Where the water has just run off him he is darker, and shines.
                const V at=world(q);const float film=ss(1.8f,.1f,at.y-SEA-night.ocean.height({at.x,at.z},3));
                col=col*(1-.45f*film)+(V{.32f,.46f,.55f}*(.03f+.4f*storm.flash)+V{1,.33f,.08f}*(.5f*fire))*(film*(.25f+rim)*(.5f+field.f(at.x*6,at.z*6)));
            }
            else if(k.mat==BEACON)col+=V{9,.035f,.006f}*(.34f+.66f*sq(cosf(t*3.5f)));
            else if(k.mat==PILOT)col+=V{.04f,3,.95f};
            else if(k.id>=BARE&&k.id<PAINTS){
                const V tint=own?made.ink:ink(k.id,k.mat)*(.74f*soaked(k.id)*(1+.4f*field.f(q.x*1.7f+3*q.y,q.z*1.7f)));col=tint*(night.haze*(.30f+.30f*face.y)+V{.30f,.31f,.36f}*storm.flash)+burns*tint+wet();
            }
            else if(k.mat==PLATE || k.mat==DOOR){
                float seam=ss(.46f,.497f,fabsf(fract(q.y*.115f)-.5f));
                const V tint=Flight::INK[min(k.id/4,5u)]*((1+.22f*field.f(q.x*.5f,q.y*.5f))*(1-.35f*seam));
                col=k.mat==DOOR?V{.004f,.006f,.009f}:tint*(night.haze*(.30f+.30f*face.y)+V{.30f,.31f,.36f}*storm.flash)+burns*tint+wet();
            }else col=burns*(albedo*.5f)+V{.30f,.42f,.50f}*(albedo*(.14f+.3f*storm.flash)*(.6f+.4f*n.y));
            return col;
        };
        V col,sum,under;float cover=0,near=1e9f;constexpr int N=4;
        for(int k=0;k<N;k++){
            const float jx=(k&1?.25f:-.25f)*p.px,jy=(k&2?.25f:-.25f)*p.px;const V e=norm({u+(jx+.4f*jy)/1120,v-(jy-.4f*jx)/1120,-1});
            Hit h;Plate::Dip w;const bool hit=m.cast<false>(o,e,h);
            // What is nearer than the water is dry. Into the water the look goes on as the wave bends it.
            if(night.dip(night.cam.eye,storm.out(e),p.px/1120,w)&&(!hit||h.t>w.t+.004f*h.t)){
                if(!Scatter::on)continue;
                const V a=local(w.at),b=V{dot(w.way,storm.home.right),w.way.y,-dot(w.way,storm.home.fwd)};Hit g;g.t=90;
                if(m.cast<false>(a,b,g))under+=night.lift(w,light(a,b,g),world(a+b*g.t));
            }else if(hit){cover++;near=min(near,h.t);sum+=light(o,e,h);}
        }
        const bool solid=cover>0;
        if((solid&&-near*d.z<Hoist::AWAY)||night.drowned(Hoist::AWAY,x,y))front[p.spot(x,y)]=1;
        col=out+under/N;col={max(0.f,col.x),max(0.f,col.y),max(0.f,col.z)};if(solid)col=mix(col,sum/cover,cover/N);
        {
            const float horizon_=(storm.height(-.43f*TAIL,-TAIL,60)-10)/TAIL;
            float chop=field.f(x*1.5f+t*70,y*4-t*121);
            float spray=bell((u+.43f)/.125f)*bell((v-horizon_+.020f-.024f*chop)/.022f);
            if(storm.o.z<1)col+=V{.51f,.58f,.77f}*(spray*ss(-.31f,.45f,chop+.2f));
            // The fuel burns before, round and behind what floats there.
            const float level=night.deep[p.spot(x,y)]/-d.z;
            if(!night.blazes.empty())night.blazes[0].over(col,night.cam.eye,night.cam.right*d.x+V{0,d.y,0}-night.cam.fwd*d.z,solid?min(near,level):level,.13f,p.px/1120);
        }
        out=col;
    });
    if(Opening::sign())title(p,storm,front,bob,t);
    {
        // Short-lived sparks rise with the hot cores and drift downwind.
        RNG r{412};
        for(int i=0;i<440&&!storm.night.blazes.empty();i++){
            const Blaze& b=storm.night.blazes[0];const float x=r(-28,28),z=r(12,42),life=r(.5f,1.9f),age=fract(t/life+r()),since=age*life,up=r(3.5f,8);
            const float energy=b.fuel.at(x,z,t-since).lit;if(energy<.1f)continue;
            V w=b.world({x-(2.2f+.35f*up)*since+.5f*sinf(7*age+i),b.wave(x,z)+up*since*(1.3f-.4f*age),z});
            const float far=dot(w-storm.night.cam.eye,storm.night.cam.fwd);const P at=storm.night.cam.project(w);if(storm.night.drowned(far,at.x,at.y))continue;
            const float light=energy*ss(0,.10f,age)*ss(1,.55f,age)*clamp(200/far);
            p.line(at,at+P{-1,2.5f},1.65f,V{4,1,.15f},light,true);
        }
    }
    if(p.pov==Plate::JACK){                                                   // close to the eye and out of focus
        Mesh mine;{Builder b(mine);hand(b,t);}mine.build();
        const float flash=storm.flash;constexpr int N=28;
        p.box(0,0,WIDTH,HEIGHT,[&](V& out,float x,float y){              // all of it: he lifts that hand as high as he likes
            V sum;float cover=0;const float turn=TAU*rnd(hash32(int(x*7)+int(y*7)*7919));
            const V far=V{(x-960)/1120,(LEVEL+bob-y)/1120,-1}*400;
            for(int k=0;k<N;k++){
                const float a=turn+k*2.39996f,q=.042f*sqrtf((k+.5f)/N);const V at={q*cosf(a),q*sinf(a),0},d=norm(far-at);Hit h;
                if(!mine.cast<false>(V{0,10,0}+at,d,h))continue;
                const Mesh::Skin& s=mine.skin[h.tri];const V n=norm(s.n[0]*(1-h.u-h.v)+s.n[1]*h.u+s.n[2]*h.v),w=V{0,10,0}+at+d*h.t;
                const float rim=sq(1-fabsf(dot(n,d))),wet=ss(.25f,.55f,field.f(w.x*150,w.y*150));
                const float fire=max(0.f,dot(n,norm(V{.55f,.25f,-.78f})))+.10f*max(0.f,n.x);
                cover++;sum+=V{.0035f,.0050f,.0070f}*(s.mat==SKIN?1.4f:.8f)+V{1.f,.27f,.055f}*(1.5f*fire*rim+.10f*wet*max(0.f,.15f+n.x)+.028f*max(0.f,n.x))+V{.30f,.24f,.34f}*((.10f+1.2f*flash)*rim*max(0.f,.2f+n.y+.4f*n.x));
                // Lit from behind, the thin parts of it glow red.
                if(!Scatter::on||s.mat!=SKIN)continue;
                float thick=0;                                         // through all of its rounds, to the last way out
                for(int m=0;m<64;m++){Hit next;if(!mine.cast<false>(V{0,10,0}+at+d*(h.t+thick+.002f),d,next))break;thick+=next.t+.002f;}
                sum+=Scatter::flesh(thick)*(V{1.5f,.62f,.20f}*(.20f*ss(810,520,y))+V{1.f,.80f,1.f}*(.28f*flash));
            }
            if(cover>0)out=out*(1-cover/N)+sum*V{.14f,.24f,.32f}/N;
        });
        RNG r{77};                                                        // what runs and flies off it
        const float up=ss(.25f,1.25f,t);
        for(int i=0;i<70;i++){
            const float life=r(.35f,.8f),k=fract(t/life+r()),from=r(330,800),side=r(-60,60),top=r(-150,170),w=r(1.2f,4.2f);const auto at=[&](float k){return P{from+k*side,LEVEL+bob+top+230*k*k};};
            const V ink=r()>.6f?V{.55f,.30f,.18f}:V{.26f,.27f,.32f};p.streak(at(k),at(k+1/(48*life)),1.5f*w,ink*(.45f*up*ss(0,.15f,k)*ss(1,.6f,k)),9.f*i);}      // each falls while the shutter is open
    }
    {
        p.box(0,0,WIDTH,HEIGHT,[&](V& c,float,float){
            float cold=(1-ss(.02f,.42f,luma(c)))*(1-ss(.01f,.12f,c.x-c.z));
            c=c*mix(V{1,1,1},V{.58f,1.16f,1.21f},cold);
        });
        p.cam=storm.night.cam;p.fires=storm.night.fires;p.driven(t,storm.flash,storm.night.c.lamp,HEIGHT);
        if(p.eyes())p.take();                                                   // the words are not a thing that he looks at
        words(p,bob,t);
    }
}
}
