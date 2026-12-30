#pragma once
#include "plate.h"
#include "slick.h"
#include "flight.h"
#include "bubble.h"
#include "bolt.h"
#include "jack.h"
#include "title.h"

// The first two clock pieces share a cut at 4.5 s. Camera space is in
// decimetres, looking down -Z. The city below Jack has a lens of its own: see city().
namespace Crash {
// Under water he bends his neck to see what is below him.
constexpr Jack::Look BELOW{{0,-.9925f,.122f},.85f};
inline void passenger(Builder& b,float t){
    // Keep the swimmer inside the wide crop until he clears the view of the city.
    const float exit=ss(3.25f,5.35f,t);
    const float seconds=t;
    t*=.78f;
    float a=.67f+.67f*ss(0,2.3f,t)-.56f*ss(2.3f,4,t), roll=.26f+.91f*sinf(t*1.44f);
    b.Y={sinf(a),cosf(a),0};
    b.X={cosf(a)*cosf(roll),-sinf(a)*cosf(roll),sinf(roll)};
    b.Z=cross(b.X,b.Y);
    b.O={-4+1.55f*t+28*exit,-.85f+.48f*sinf(t*1.7f)-5*exit,-27+7*ss(0,2,t)-4*exit};
    Jack::rig().draw(b,Jack::Motion::Recovery,seconds,Jack::View::Body,BELOW);
}
// The tail stays at the surface while the open cabin section falls past Jack.
// At 02:03 in the gameplay the lettering reads from the tip towards the water.
// What Jack was given to carry, with a note: the box, its ribbon undone, and what was in it. Nobody says so here.
inline void gift(Builder& b){
    b.mat=PLATE;b.id=4*Flight::NAVY;
    b.quad({-3,0,-2},{-3,0,2},{3,0,2},{3,0,-2});
    for(int e:{-1,1}){b.quad({-3.f*e,0,2.f*e},{3.f*e,0,2.f*e},{3.f*e,1.7f,2.f*e},{-3.f*e,1.7f,2.f*e});b.quad({3.f*e,0,2.f*e},{3.f*e,0,-2.f*e},{3.f*e,1.7f,-2.f*e},{3.f*e,1.7f,2.f*e});}
    b.id=4*Flight::YELLOW;                                             // the ribbon, trailing in the water
    b.tube({{-3.1f,.8f,2.1f},{0,.9f,2.15f},{3.1f,.8f,2.1f},{4.6f,.3f,2.8f},{6.0f,.2f,2.2f}},.22f,.10f);
    b.tube({{0,1.8f,2.1f},{-.8f,2.4f,2.4f},{-2.0f,1.9f,3.0f},{-3.2f,.6f,3.8f}},.20f,.08f);
    b.id=0;b.quad({3.8f,.35f,-1.4f},{3.8f,.35f,.2f},{6.2f,.35f,.4f},{6.2f,.35f,-1.2f});       // the card
}
inline void pistol(Builder& b){                                        // 22 cm long
    b.mat=IRON;
    b.tube({{0,0,0},{1.35f,0,0}},.085f,.075f,10);b.tube({{.1f,-.13f,0},{.95f,-.13f,0}},.05f,.05f,8);
    b.tube({{-.42f,-.02f,0},{.02f,-.02f,0}},.19f,.19f,12);
    b.tube({{-.80f,.02f,0},{.05f,.05f,0}},.09f,.09f,8);b.tube({{-.80f,.10f,0},{-.92f,.24f,0}},.05f,.04f,6);
    b.tube({{-.12f,-.18f,0},{-.20f,-.42f,0},{-.46f,-.44f,0},{-.58f,-.18f,0}},.03f,.03f,6);
    b.mat=BRASS;b.tube({{-.68f,-.02f,0},{-.86f,-.45f,0},{-1.02f,-.92f,0}},.12f,.15f,10);
}
constexpr float TAIL=262;                          // how far off it is, in decimetres
template<class Sea> void surfaceDebris(Mesh& m,Sea sea,float t){          // `sea` is how high the water stands there, seen from the lens
    // The tail of a 707 to scale: flight.h. Broken end down, its fin in profile, its number still above the water.
    Builder tail(m);
    const float a=1.14f+.035f*t+.022f*sinf(2*t),turn=.38f+.05f*sinf(1.3f*t);
    const V along={cosf(a),sinf(a),0},fin={-sinf(a),cosf(a),0},deep={0,0,-1};
    tail.X=along;tail.Y=norm(fin*cosf(turn)-deep*sinf(turn));tail.Z=cross(tail.X,tail.Y);
    tail.O=V{-112,0,-TAIL}-along*(16+4.5f*t)+V{0,sea(-112,-TAIL,60),0};
    Flight::tail(tail,Flight::AFLOAT);

    Builder wing(m);
    wing.O={150,-2+1.2f*sinf(t*3)+sea(150,-207,50),-207};
    wing.X=norm({-1,.46f+.04f*sinf(2*t),-.42f});
    wing.Y=norm(cross(wing.Z,wing.X));wing.Z=cross(wing.X,wing.Y);
    wing.mat=IRON;
    // The outer ten metres of the port wing, by the plan of the same 707: 5.5 m deep where it broke, 2.7 m at the tip.
    auto rib=[](float x){const float u=(x+43)/104;return P{mix(-27.f,28.f,u)-3*u,mix(28.f,55.f,u)-1*u};};
    for(int e:{-1,1}){
        const float h=2.1f*e;
        wing.quad({-43,h,rib(-43).x+16},{-43,h,rib(-43).y-22},{61,h*.4f+6,rib(61).y-11},{61,h*.4f+6,rib(61).x+8});
    }
    wing.tube({{-43,0,rib(-43).x+16},{61,6,rib(61).x+8}},2.6f,1.f);
    wing.tube({{-43,0,rib(-43).y-22},{61,6,rib(61).y-11}},2.2f,.7f);
    for(int i=0;i<14;i++){
        const float x=-42+7.8f*i,y=6*(x+43)/104;
        wing.tube({{x,y,rib(x).x+15},{x,y-1.5f,rib(x).y}},.51f);
    }
    wing.mat=BEACON;wing.ball({61,6,rib(61).x+10},1);
    // A few cases, broken panels and papers ride the ocean displacement.
    RNG r{301};
    for(int i=0;i<40;i++){
        Builder b(m);
        float z=r(41,165),x=z*r(-.85f,.85f)+t*r(-1,1);
        b.O={x,sea(x,-z,3)+.6f,-z};
        b.yaw(r(-PI,PI)+.11f*t);
        float tilt=.22f*sinf(t*3+i);
        b.X=norm(b.X+b.Y*tilt);b.Y=cross(b.Z,b.X);
        if(i%9==0){
            b.mat=BRONZE;b.box(-3,3,-1,1,-2,2,.32f);
            b.mat=IRON;
            for(float k:{-2.f,2.f})b.box(k-.16f,k+.16f,.98f,1.06f,-2,2,.02f);
            b.tube({{-.65f,1,0},{-.65f,1.6f,0},{.65f,1.6f,0},{.65f,1,0}},.12f);
        }else{
            b.mat=i%3?IRON:STONE;
            b.box(-1.4f,1.4f,-.09f,.09f,-.95f,.95f,.04f);
        }
    }
}
// With his own eyes: the lens is on his head, and all of him but his head is there to be seen.
inline void own(Builder& b,float t){
    const auto& rig=Jack::rig();
    Jack::behind(b,Jack::gaze(rig,Jack::Motion::Recovery,t,BELOW,.80f));
    rig.draw(b,Jack::Motion::Recovery,t,Jack::View::Own,BELOW);
}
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
inline void fuselage(Builder& b,float t){
    b.O={-25-27*t,13-23*t,-66-7*t};
    float a=-.45f-.18f*t;
    b.X={cosf(a),sinf(a),0};b.Y={-sinf(a),cosf(a),0};
    b.mat=STONE;
    b.tube({{-86,0,0},{12,0,0}},18.9f,18.9f,40);b.tube({{-86,3,0},{12,3,0}},18.8f,18.8f,40);     // the two arcs of a 707's cabin
    b.mat=IRON;
    for(float x:{-84.f,10.f}){
        vector<V> rim;
        for(int i=0;i<=32;i++)rim.push_back({x,1.5f+19.4f*cosf(i*TAU/32),17.9f*sinf(i*TAU/32)});
        b.tube(rim,1.15f);
    }
    for(int i=0;i<18;i++){                                               // windows 51 cm apart
        b.mat=IRON;b.ball({-80+5.1f*i,6,17.6f},1.5f,10);
    }
    b.mat=IRON;
    for(int j=0;j<32;j++){
        float u=TAU*j/32;
        b.tube({{-85,1.5f+19*cosf(u),18*sinf(u)},{-87-8*rnd(j),1.5f+18*cosf(u),17*sinf(u)}},.6f,.24f);
    }
}
// What he looks down on is the city itself, with its own lamps, windows and water, as every other shot has it. Light
// stands in the streets, so the roofs are black before it.
inline vector<V> city(Plate& p,float t){
    Plate deep(39.65f*FPS,p.w,p.cache,p.oy!=0,-1,true,60+t);
    if(p.bindSplit)p.bindSplit(deep);
    deep.citySamples=p.citySamples;deep.c.whales.clear();deep.c.line=-100;
    auto& v=deep.c.town;
    // From just under the surface and near where he floats in the wide view, at a slant: the small houses stand up in the
    // light of the streets, the fire of Hephaestus among them.
    const V eye{-130-7*t,790,1290-9*t},aim{-320,0,-30};
    v.eye=eye;v.fwd=norm(aim-eye);v.right=norm(cross(v.fwd,V{0,1,0}));v.up=cross(v.right,v.fwd);v.F=1500;v.center={960,394};
    deep.skyline();
    return deep.img;
}
// A loose school between the falling debris and the distant roofs.
inline void school(Mesh& mesh,float t){
    Builder b(mesh);b.mat=IRON;
    RNG r{904};
    for(int i=0;i<48;i++){
        float z=r(90,215),phase=r(0,TAU),beat=phase+7*t;
        b.O={z*(r(-.66f,.56f)+.13f*(t-3)),z*(r(-.23f,.22f)+.04f*sinf(t+phase)),-z};
        b.k=r(.61f,1.64f);
        b.yaw(.4f*sinf(phase+t));
        float wag=.95f*sinf(beat);
        b.tube({{-3,0,0},{0,0,0}},.20f,.88f,6);
        b.tube({{0,0,0},{2,0,0}},.88f,.18f,6);
        b.tri({-2.7f,0,0},{-4,1,wag},{-4,-1,wag});
        b.tri({-1.6f,.38f,0},{-.9f,1.35f,0},{.38f,.60f,0});
        b.tri({-.85f,0,.58f},{-1.4f,-.94f,1.35f},{.35f,0,.7f});
    }
}
// The night round it, after the owner's painting (37192): low in a high sea, the black tower over us on the right with its
// entrance alight, pale violet haze and bolts behind it, rain on the slant, and the tail burning on the left.
constexpr float LEVEL=596;                         // the row of the horizon: one looks up out of the trough
// The bolts of the painting.
constexpr Fork FORKS[]={{.80f,.55f,{1690,500},{1545,185},3.4f,6,.05f,31},{1.85f,1.f,{1190,330},{1085,20},4.2f,8,-.05f,23},{1.85f,.8f,{1265,410},{1205,60},2.4f,6,.06f,41},{3.05f,.85f,{1745,560},{1590,120},4.4f,7,-.05f,17}};
struct Storm {
    static constexpr float CLOCK=31.8f,FAR=730,SIZE=1120/FAR;
    Plate night;float ride=0,flash=0;              // the lens rides the swell: how high just now
    Storm(Plate& p,float t,float level):night((CLOCK+t)*FPS,p.w,p.cache,p.oy!=0){
        Cut& c=night.c;
        c.lens=1120;c.size=SIZE;c.horizon=level;c.line=1500;c.yaw=.62f;c.lamp={1335,level};
        c.skyX+=700;c.gale=c.rain=1;c.cover=1;c.clear=.12f;c.sun={800,86};c.radius=27;           // the moon is behind the cloud
        c.wind=1;c.power=.5f;c.turn=-1.2f+.45f*t;c.beat=3;                                       // no bolts but ours
        for(const Fork& f:FORKS)flash=max(flash,f.power*burns(f,t));
        night.squall=.42f*flash;
        night.moon=night.cam=c.view();night.toss(2.f);night.ocean.calm=1;
        ride=night.ocean.height({night.cam.eye.x,night.cam.eye.z},30);
        c.lamp.y=level-(368-10-ride)*SIZE;
        night.moon=night.cam=c.view();night.set=Scene{};night.rig=Rig{};night.stage();
        night.sky();
        // Backlight the spray behind the tower before tracing the coast.
        night.box(0,0,WIDTH,HEIGHT,[&](V& o,float x,float y){
            float veil=bell((x-1330)/480)*bell((y-460)/280);
            o+=V{.82f,.68f,1.f}*(veil*(.035f+.28f*flash));
        });
        for(const Fork& f:FORKS)night.fork(f,t,level);
        // The pools of fuel, as they stand in slick.h: their light comes through the crests before them.
        for(const P q:{P{-.82f,.9f},P{-.19f,.5f},P{.08f,1.f},P{.28f,.5f},P{.74f,1.2f}}){V at=night.cam.eye-night.cam.right*(q.x*385)+night.cam.fwd*385;at.y=SEA+26+night.ocean.height({at.x,at.z},30);
            night.embers.push_back({at,V{1.f,.42f,.10f}*(9.f*q.y*(1+.2f*field.n(t*6,q.x*9)))});}
        night.mirror();night.shaft(false);night.water();night.lighthouse();foot(t,level);night.spray();night.shaft(true);night.glare();
        p.img=night.img;
    }
    // Spray and haze round its foot only: over that it stands clear and black.
    void foot(float t,float level){
        night.box(850,level-260,WIDTH,level+30,[&](V& o,float x,float y){
            const float bank=.5f+.6f*field.f(x*.7f-t*30,y*1.4f+t*18)+.3f*field.f(x*2.1f-t*60,y*3.3f);
            o=mix(o,V{.21f,.195f,.225f}*(.8f+1.3f*flash),clamp(.80f*ss(.15f,.95f,bank)*expf(-max(0.f,level-y)/85)*ss(850,1050,x)*ss(level+30,level-12,y)));
        });
    }
    // The sea at a place given from the lens, as high as it looks from there.
    float height(float x,float z,float foot)const{const V w=night.cam.eye+night.cam.right*x-night.cam.fwd*z;return night.ocean.height({w.x,w.z},foot)-ride;}
};
// SECOND SEA comes up out of the same swell, behind Jack and the tail and before the fires.
inline void title(Plate& p,const Storm& storm,const vector<unsigned char>& front,float bob,float t){
    typedef Hoist G;const vector<V> was=p.img;
    const auto row=[&](float x){                          // where the sea stands at that distance
        return LEVEL+bob-1120*(storm.height((x-960)/1120*G::AWAY,-G::AWAY,8)-10)/G::AWAY;
    };
    vector<float> line(p.w);for(int i=0;i<p.w;i++)line[i]=row((i+.5f)*p.px);
    p.air.build(p.img,p.w,p.h,p.s,8);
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
    if(!O::sign()){p.tagline(line,(t-O::BEGINS)*O::PACE,1,{O::TOWER.x+(O::PAGE.x/2-O::GAP.x)*O::SIZE,O::TOWER.y+bob},O::PAGE.x*O::SIZE);return;}
    p.tagline(line,(G::OPENS+t-G::STILL)*G::BRUSH,1,{G::X,G::WORDS+bob},G::WIDE);
}
inline void draw(Plate& p,bool below,float t){
    Mesh m;
    const float bob=below?0:7*sinf(2.2f*t)+3*sinf(4.7f*t);
    std::optional<Storm> storm;
    if(!below){storm.emplace(p,t,LEVEL+bob);surfaceDebris(m,[&](float x,float z,float foot){return storm->height(x,z,foot);},t);}
    if(!below){                                                          // adrift between the tail and the tower
        Builder b(m);const float a=.5f+.10f*t+.08f*sinf(1.7f*t),x=6+1.f*t,z=-36+1.2f*t;
        b.X={cosf(a),.10f*sinf(2.1f*t),-sinf(a)};b.X=norm(b.X);b.Z=norm(cross(b.X,{0,1,0}));b.Y=cross(b.Z,b.X);b.O={x,storm->height(x,z,5)+.2f,z};b.X=b.X*.6f;b.Y=b.Y*.6f;b.Z=b.Z*.6f;gift(b);
    }
    constexpr uint32_t swimmerId=30001;
    float waterline=0;
    if(!below&&p.pov!=Plate::JACK){
        Builder jack(m);
        jack.id=swimmerId;
        const auto look=afloat(jack,t);
        const float x=-3+.87f*t,z=-29-1.4f*t;
        // Follow a foreground crest with a limited heave relative to the bobbing lens.
        waterline=6.9f+1.18f*tanhf(storm->height(x,z,5)*.24f);
        jack.O={x,waterline-4.4f+.6f*sinf(4*t),z};
        Jack::rig().draw(jack,Jack::Motion::Surface,t,Jack::View::Body,look);
    }
    if(below){
        school(m,t);
        Builder cabin(m);fuselage(cabin,t);
        Builder jack(m);if(p.pov==Plate::JACK)own(jack,t);else passenger(jack,t);
        Builder gun(m);const float roll=.7f+1.1f*t;gun.X=norm({cosf(roll),sinf(roll),.35f});gun.Z=norm(cross(gun.X,{.2f,-.3f,1}));gun.Y=cross(gun.Z,gun.X);
        gun.O={4.1f-.25f*t,2.6f-1.35f*t,-9.5f};pistol(gun);
        RNG r{385};
        for(int j=0;j<85;j++){
            Builder chip(m);
            float z=12+65*r(),a=t*(r()-.5f)*3+j;
            chip.O={(r()-.5f)*z*1.9f,(r()-.5f)*z+12-t*(3+5*r()),-z};
            chip.X={cosf(a),sinf(a),0};chip.Y={-sinf(a),cosf(a),0};
            chip.mat=j%3?IRON:BRASS;
            float w=.12f+.98f*sq(r());
            chip.box(-w,w,-w*.45f,w*.45f,-.08f,.08f,.03f);
        }
    }
    m.build();
    const vector<V> deep=below?city(p,t):vector<V>{};
    vector<unsigned char> front(below?0:p.img.size());    // what stands before the sign
    p.box(0,0,WIDTH,HEIGHT,[&](V& out,float x,float y){
        float u=(x-960)/1120,v=((below?394:LEVEL)+bob-y)/1120;
        V d=norm({u,v,-1}),o={0,below?0.f:10.f,0};
        Hit h;
        bool solid=m.cast<false>(o,d,h);
        V col,licks;
        if(below){
            col=solid?V{}:deep[size_t(clamp((y+p.oy)*p.s,0,p.h-1))*p.w+size_t(clamp(x*p.s,0,p.w-1))];
            float firelight=bell((u+.41f)*6)*bell((v-.31f)*8)*ss(2,0,t);
            col+=V{.042f,.017f,.006f}*firelight;
        }else{
            // Mirror the burning slick in the moving swell. Near crests
            // obscure the base of the tail and break up the fire trails.
            float wave=field.f(x*.74f+t*68,y*4-t*102);
            float horizon=(storm->height(u*385,-385,30)-10)/385+.012f*wave;
            const bool hidden=v>horizon&&storm->night.drowned(385,x,y);              // by a nearer crest
            bool sea=v<horizon;
            float height=sea?fabsf((horizon-v)*.52f+.135f*wave):v-horizon;
            const float mirrored=-u;                                  // the tail stands on the left, clear of the tower
            float q=mirrored+(sea?.092f*wave:0);
            float f=field.f(q*590-t*42,height*510-t*178);
            float eddy=field.f(q*285+37,height*300-t*122);
            float curl=field.f(q*2300-t*117,height*1720-t*612);
            float warp=.049f*ss(0,.065f,height);
            P gas=slick().sample(q+warp*(eddy+.17f*curl),height+warp*(f+.32f*curl),t);
            float heat=gas.x*max(0.f,1+.51f*f+.34f*eddy+.45f*curl);
            float smoke=1-expf(-7.5f*gas.y*max(0.f,1+.95f*eddy+.55f*f+.27f*curl));
            col=out;
            if(solid&&m.skin[h.tri].id==swimmerId){
                if(o.y+d.y*h.t<waterline+.32f*wave)solid=false;
            }else if(solid&&storm->night.drowned(25-h.t*d.z,x,y))solid=false;
            if(hidden){smoke=0;heat=0;}
            if((solid&&-h.t*d.z<Hoist::AWAY)||storm->night.drowned(Hoist::AWAY,x,y))front[size_t(clamp(y*p.s+(p.oy?p.oy*p.s:0),0,p.h-1))*p.w+size_t(clamp(x*p.s,0,p.w-1))]=1;
            const float clear=1-ss(.13f,.24f,u)*ss(.62f,.54f,u);heat*=clear;smoke*=.35f+.65f*clear;            // none before the tower
            const float lick=solid?heat*ss(.17f,.03f,height+.05f*f)*ss(-.1f,.35f,curl+eddy):0;                 // it burns round the foot of the tail, on both sides
            smoke*=.62f+.38f*ss(.30f,.05f,height);
            V flame=V{2.05f,.27f,.014f}*ss(.18f,.44f,heat)+V{4,2.6f,.42f}*ss(.44f,.92f,heat);
            if(solid){col={};licks=(V{2.05f,.27f,.014f}*ss(.18f,.44f,lick)+V{4,2.6f,.42f}*ss(.44f,.92f,lick));heat=0;smoke=0;}
            V soot=V{.006f,.005f,.007f}+V{.43f,.084f,.019f}*(heat*(.85f+.45f*f));
            V lit=mix(col,soot,smoke)+flame;
            col=sea?mix(col,lit,.36f*ss(-.23f,.53f,wave)):lit;
        }
        if(solid){
            auto& k=m.skin[h.tri];
            V n=norm(k.n[0]*(1-h.u-h.v)+k.n[1]*h.u+k.n[2]*h.v);
            float rim=sq(1-fabsf(dot(n,d))),lit=max(0.f,dot(n,{-.7f,.55f,.4f}));
            float albedo=k.mat==STONE?1.f:k.mat==IRON?.22f:.55f;
            if(below)col+=V{.014f,.028f,.025f}*(albedo*(.11f+.49f*lit+rim*3))
                     +V{.16f,.65f,.52f}*(rim*sq(max(0.f,-n.y+.18f*n.x))*(.06f+.23f*ss(0,2,t)));
            else if(k.id==swimmerId){
                col=V{.018f,.034f,.042f}*((k.mat==SKIN?.28f:1.f)*(.4f+lit+storm->flash))
                    +V{1,.31f,.09f}*(rim*.68f*max(0.f,-n.x)) + V{.32f,.52f,.64f}*(rim*(.15f+storm->flash));
                licks={};
            }
            else if(k.mat==BEACON)col+=V{9,.035f,.006f}*(.34f+.66f*sq(cosf(t*3.5f)));
            else if(k.mat==PILOT)col+=V{.04f,3,.95f};
            else if(k.mat==PLATE || k.mat==DOOR){
                float metal=.38f+.48f*fabsf(n.z)+.14f*field.n(x*.3f,y*.25f);
                float seam=ss(.46f,.497f,fabsf(fract((o.y+d.y*h.t)*.115f)-.5f));
                static const V ink[]={{.19f,.23f,.32f},{.020f,.065f,.25f},{.40f,.25f,.035f},{.004f,.008f,.03f},{.10f,.20f,.38f},{.10f,.13f,.21f}};
                V tint=ink[min(k.id/4,5u)]*(metal*(1-.42f*seam)*(.25f+.75f*ss(95,15,o.y+d.y*h.t)));
                col=k.mat==DOOR?V{.004f,.006f,.009f}:tint*(.075f+.33f*storm->flash)+V{1.f,.30f,.055f}*((.05f*max(0.f,dot(n,{.62f,-.45f,.3f}))+.10f*rim)*(.8f+.4f*field.n(t*7,3))*ss(150,10,o.y+d.y*h.t));
            }else col+=V{.52f,.18f,.061f}*(albedo*(.09f+lit+rim*.26f)*(below?1.f:.30f));
            if(!below)col+=licks;
        }
        if(!below){
            const float horizon_=(storm->height(-.43f*TAIL,-TAIL,60)-10)/TAIL;
            float chop=field.f(x*1.5f+t*70,y*4-t*121);
            float spray=bell((u+.43f)/.125f)*bell((v-horizon_+.020f-.024f*chop)/.022f);
            col+=V{.51f,.58f,.77f}*(spray*ss(-.31f,.45f,chop+.2f));
        }
        out=col;
    });
    if(!below&&Opening::sign())title(p,*storm,front,bob,t);
    if(!below){
        // Short-lived sparks rise with the hot cores and drift downwind.
        RNG r{412};
        for(int i=0;i<440;i++){
            float u=r(-.87f,.87f),life=r(.36f,1.55f),age=fract(t/life+r());
            float energy=slick().sample(u,.024f,max(0.f,t-age*life)).x;
            float rise=r(45,315)*energy;
            P at={960-1120*u+age*age*89+14*sinf(7*age+i),LEVEL+bob-1120*(storm->height(-u*385,-385,30)-10)/385-rise*age*(1.5f-.5f*age)};
            float light=energy*energy*ss(0,.15f,age)*ss(1,.55f,age);
            p.line(at,at+P{-1,2.5f},1.65f,V{4,1,.15f},light,true);
        }
    }
    if(!below&&p.pov==Plate::JACK){                                                   // close to the eye and out of focus
        Mesh mine;{Builder b(mine);hand(b,t);}mine.build();
        const float flash=storm->flash;constexpr int N=28;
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
        for(int i=0;i<70;i++){const float life=r(.35f,.8f),k=fract(t/life+r()),x=r(330,800)+k*r(-60,60),y=LEVEL+bob+r(-150,170)+230*k*k;const float w=r(1.2f,4.2f);p.disc({x,y},w,w*1.15f,r()>.6f?V{.55f,.30f,.18f}:V{.26f,.27f,.32f},.50f*up*ss(0,.15f,k)*ss(1,.6f,k),true);}
    }
    if(!below){
        p.box(0,0,WIDTH,HEIGHT,[&](V& c,float,float){
            float cold=(1-ss(.02f,.42f,luma(c)))*(1-ss(.01f,.12f,c.x-c.z));
            c=c*mix(V{1,1,1},V{.58f,1.16f,1.21f},cold);
        });
        p.driven(t,storm->flash,storm->night.c.lamp,HEIGHT);
        words(p,bob,t);
    }
    if(below){
        // The light of the streets hangs in the water round them. What stands before it stays black, and the picture
        // falls off into the dark on every side.
        Pyramid scatter;
        scatter.build(p.img,p.w,p.h,p.s,6);
        p.box(0,0,WIDTH,HEIGHT,[&](V& col,float x,float y){
            float reveal=.05f+ss(.12f,3.15f,t);
            float edge=mix(1.f,.10f,ss(.10f,1.05f,sq((x-1010)/960)+sq((y-440)/470)));
            V c=col*.74f+scatter.at(x,y+p.oy,9)*.15f+scatter.at(x,y+p.oy,37)*.11f;
            c=c*powf(luma(c)/(luma(c)+.16f),.75f)*1.85f;
            col=V{.002f,.005f,.006f}+c*V{.82f,1,1.02f}*(reveal*edge);
        });
        p.snow(1450,1);
        RNG air{116};
        for(int i=0;i<210;i++){
            float z=air(.45f,2),wide=air(.02f,.10f),r=50*wide/z;                 // two to ten millimetres, a hundred pixels to the unit at a metre
            P at={960+air(-860,860)/z+18*sinf(i+t),fract(air()-t*.1f*Bubble::speed(wide)/z)*1000-90};
            p.disc(at,r,r,{.02f,.08f,.07f},.43f);
            p.disc(at+P{-.28f*r,.52f*r},r*.48f,r*.21f,{.31f,.64f,.55f},.36f,true);
        }
    }
}
}
