#pragma once
#include "plate.h"
#include "slick.h"
#include "letters.h"

// The first two clock pieces share a cut at 4.5 s. Camera space is in
// decimetres, looking down -Z. Rotate that ray into the city below Jack.
namespace Crash {
inline void passenger(Builder& b,float t){
    float a=-.24f+.60f*t, roll=.72f*sinf(t*1.24f);
    b.Y={sinf(a),cosf(a),0};
    b.X={cosf(a)*cosf(roll),-sinf(a)*cosf(roll),sinf(roll)};
    b.Z=cross(b.X,b.Y);
    b.O={-4+1.35f*t,.7f*sinf(t*1.7f),-23+10*ss(1,3.6f,t)-9*ss(3.6f,4.6f,t)};
    auto limb=[&](V p,V q,float r,float end){
        b.tube({p,q},r,end,12);b.ball(p,r,10);b.ball(q,end,10);
    };
    b.mat=STONE;
    limb({0,0,0},{0,4,0},1.52f,1.85f);
    limb({-1.55f,4,0},{1.55f,4,0},1,1);
    b.mat=SKIN;
    limb({0,5,0},{0,6,0},.65f,.75f);
    limb({0,6,0},{0,6.9f,0},.94f,1.03f);
    b.ball({0,6.3f,1},.29f);
    b.mat=IRON;b.ball({0,7,-.23f},1.09f);
    for(float s:{-1.f,1.f}){
        float kick=s*sinf(2.3f*t), reach=sinf(1.7f*t+s);
        V knee={s*(1.45f+.52f*kick),-4,1.5f+kick}, heel=knee+V{s*.7f,-3.7f,-2+kick};
        limb({s*.82f,0,0},knee,1,.71f);
        limb(knee,heel,.72f,.48f);
        limb(heel,heel+V{s*.26f,-.48f,1.45f},.54f,.52f);
        V elbow={s*4,4+2*reach,-.8f}, hand=elbow+V{s*1.45f,2.65f*reach,1.9f};
        b.mat=STONE;
        limb({s*1.75f,4,0},elbow,.82f,.58f);limb(elbow,hand,.6f,.43f);
        b.mat=SKIN;
        V palm=hand+norm(hand-elbow)*.85f;
        limb(hand,palm,.35f,.42f);
        for(int j=-2;j<=2;j++)limb(palm+V{0,j*.14f,0},palm+V{s*.76f,j*.27f+reach*.46f,.26f},.112f,.08f);
        b.mat=IRON;
    }
}
// The tail stays at the surface while the open cabin section falls past Jack.
// At 02:03 in the gameplay the lettering reads from the tip towards the water.
inline void surfaceDebris(Mesh& m,const Ocean& sea,float t){
    Builder tail(m);
    float a=1.43f+.055f*t+.025f*sinf(2*t);
    tail.O={95,-9-5*t,-235};
    tail.X={cosf(a),sinf(a),0};tail.Y={-sinf(a),cosf(a),0};
    tail.mat=PLATE;
    tail.tube({{-38,0,0},{80,0,0}},19,3.6f,36);
    tail.ball({80,0,0},3.6f);
    for(float e:{-1.f,1.f}){
        V p={48,e*5,-2},q={72,e*5,-2},r={105,e*48,-21},s={98,e*48,-21};
        tail.mat=PLATE;
        tail.quad(p,q,r,s);
        tail.mat=IRON;
        tail.tube({p,s},1.5f,.48f);
        tail.tube({q,r},.82f,.32f);
        tail.mat=HULLRED;
        tail.quad(mix(p,s,.77f)+V{0,0,.2f},mix(q,r,.77f)+V{0,0,.2f},r,s);
        tail.mat=e>0?BEACON:PILOT;
        tail.ball(r,1.14f);
    }
    tail.mat=PLATE;
    tail.quad({16,0,0},{56,0,0},{89,18,-56},{82,18,-56});
    tail.mat=BEACON;tail.ball({89,18,-56},1.35f);
    // The lettering follows the slope of the tapered skin.
    Builder paint(m);
    paint.O=tail.to({47,0,8.03f});
    paint.X=tail.X*(-1)+tail.Z*.1305f;paint.Y=tail.Y*(-1);
    paint.mat=DOOR;
    Letters::write(paint,"DF-0301",{},4.8f,.39f,0,0,false,.19f);
    // A provisional winged A on the port stabilizer.
    tail.mat=BRASS;
    tail.tube({{72,24,-10},{84,30,-12},{83,34,-14}},.7f);
    for(int i=0;i<3;i++)tail.tube({{76.f-i,27.f-i,-10},{84.f-i,34.f-i,-13}},.49f);

    Builder wing(m);
    wing.O={-130,-2+1.2f*sinf(t*3),-207};
    wing.X=norm({1,.46f+.04f*sinf(2*t),-.42f});
    wing.Y=norm(cross(wing.Z,wing.X));wing.Z=cross(wing.X,wing.Y);
    wing.mat=IRON;
    wing.quad({-43,0,-22},{-43,0,22},{69,0,7},{69,0,-7});
    wing.tube({{-43,0,-22},{69,0,-7}},3.1f,.61f);
    wing.tube({{-43,0,22},{69,0,7}},3.3f,.68f);
    for(int i=0;i<14;i++){
        float x=-35+i*7;
        wing.tube({{x,0,17-x*.14f},{x,-2,-16+x*.14f}},.51f);
    }
    wing.mat=BEACON;wing.ball({69,0,7},1);
    // A few cases, broken panels and papers ride the ocean displacement.
    RNG r{301};
    for(int i=0;i<40;i++){
        Builder b(m);
        float z=r(41,165),x=z*r(-.85f,.85f)+t*r(-1,1);
        b.O={x,.28f*sea.height({x,-z},3),-z};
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
inline void fuselage(Builder& b,float t){
    b.O={-25-27*t,13-23*t,-66-7*t};
    float a=-.45f-.18f*t;
    b.X={cosf(a),sinf(a),0};b.Y={-sinf(a),cosf(a),0};
    b.mat=STONE;
    b.tube({{-86,0,0},{12,0,0}},18,17,32);
    b.mat=IRON;
    for(float x:{-84.f,10.f}){
        vector<V> rim;
        for(int i=0;i<=32;i++)rim.push_back({x,16*cosf(i*TAU/32),16*sinf(i*TAU/32)});
        b.tube(rim,1.15f);
    }
    for(int i=0;i<13;i++){
        b.mat=IRON;b.ball({-80+6.f*i,4,17-.08f*i},1.85f,10);
    }
    b.mat=IRON;
    for(int j=0;j<32;j++){
        float u=TAU*j/32;
        b.tube({{-85,17*cosf(u),17*sinf(u)},{-87-8*rnd(j),16*cosf(u),16*sinf(u)}},.6f,.24f);
    }
}
inline V skyline(V d,float t){
    V o={-320+18*t,790-5*t,-360};
    V ray=norm({d.x,d.z-.52f*d.y,d.y+.52f*d.z});
    Hit h;
    const Mesh& m=town().city;
    bool hit=m.cast<false>(o,ray,h);
    float pool=expf(-6*sq(d.x)-5*sq(d.y));
    V fog=V{.041f,.28f,.21f}*pool;
    if(!hit)return fog*.38f;
    V p=o+ray*h.t,n=m.skin[h.tri].n[0];
    float u=(p.x+p.z)/6,v=p.y/8;
    float windows=ss(.34f,.12f,fabsf(fract(u)-.5f))*ss(.38f,.19f,fabsf(fract(v)-.5f))
                 *ss(.1f,.6f,field.n(floorf(u),floorf(v)))*(1-fabsf(n.y));
    V lamp=rnd(m.skin[h.tri].id)>.84f?V{2,.62f,.12f}:V{.5f,1.6f,1.25f};
    return fog*(.1f+.46f*fabsf(n.x)+.8f*max(0.f,n.y)+.34f*ss(100,540,p.y))+lamp*(windows*expf(-h.t/770)*pool);
}
inline void draw(Plate& p,bool below,float t){
    Mesh m;
    if(!below)surfaceDebris(m,p.ocean,t);
    if(below){
        Builder cabin(m);fuselage(cabin,t);
        Builder jack(m);passenger(jack,t);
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
    const float bob=below?0:9*sinf(3*t)+3*sinf(6*t);
    p.box(0,0,WIDTH,HEIGHT,[&](V& out,float x,float y){
        float u=(x-960)/1120,v=(394+bob-y)/1120;
        V d=norm({u,v,-1}),o={0,below?0.f:10.f,0};
        Hit h;
        bool solid=m.cast<false>(o,d,h);
        V col;
        if(below){
            float mist=field.f(x*.8f+t*16,y*.9f-t*33);
            col=solid?V{}:skyline(d,t)*(.84f+.68f*mist);
            float firelight=bell((u+.41f)*6)*bell((v-.31f)*8)*ss(2,0,t);
            col+=V{2,.36f,.045f}*firelight*(1+mist);
        }else{
            // Mirror the burning slick in the moving swell. Near crests
            // obscure the base of the tail and break up the fire trails.
            float swell=p.ocean.height({u*390,v*510},4);
            float wave=.82f*field.f(x*.74f+t*68,y*4-t*102)+.18f*tanhf(swell*.26f);
            float horizon=.028f*wave+.008f*sinf(11*u+t);
            bool sea=v<horizon;
            float height=sea?fabsf((horizon-v)*.52f+.135f*wave):v-horizon;
            float q=u+(sea?.092f*wave:0);
            float f=field.f(q*590-t*42,height*510-t*178);
            float eddy=field.f(q*285+37,height*300-t*122);
            float curl=field.f(q*2300-t*117,height*1720-t*612);
            float warp=.049f*ss(0,.065f,height);
            P gas=slick().sample(q+warp*(eddy+.17f*curl),height+warp*(f+.32f*curl),t);
            float heat=gas.x*max(0.f,1+.51f*f+.34f*eddy+.45f*curl);
            float smoke=1-expf(-5*gas.y*max(0.f,1+.95f*eddy+.55f*f+.27f*curl));
            V sky=V{.046f,.065f,.103f}*(.88f+.48f*eddy)*(.44f+bell((q+.44f)*6));
            col=sea?sky*(.36f+.35f*wave):sky;
            if(solid && o.y+d.y*h.t<1.5f*wave-.45f)solid=false;
            if(solid)col={};
            V flame=V{2.05f,.27f,.014f}*ss(.18f,.44f,heat)+V{4,2.6f,.42f}*ss(.44f,.92f,heat);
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
                     +V{.28f,.092f,.031f}*(rim*lit*ss(3,0,t));
            else if(k.mat==BEACON)col+=V{9,.035f,.006f}*(.34f+.66f*sq(cosf(t*3.5f)));
            else if(k.mat==PILOT)col+=V{.04f,3,.95f};
            else if(k.mat==PLATE || k.mat==DOOR){
                float metal=.38f+.48f*fabsf(n.z)+.14f*field.n(x*.3f,y*.25f);
                float seam=ss(.46f,.497f,fabsf(fract((o.y+d.y*h.t)*.115f)-.5f));
                V tint=V{.13f,.17f,.27f}*(metal*(1-.42f*seam)*(.25f+.75f*ss(95,15,o.y+d.y*h.t)));
                col=k.mat==DOOR?V{.004f,.006f,.009f}:tint+fire*(rim*.08f)+V{.034f,.012f,.004f}*lit;
            }else col+=V{.52f,.18f,.061f}*(albedo*(.09f+lit+rim*.26f));
        }
        if(!below){
            float chop=field.f(x*1.5f+t*70,y*4-t*121);
            float spray=bell((u-.43f)/.125f)*bell((v+.046f-.024f*chop)/.022f);
            col+=V{.51f,.58f,.77f}*(spray*ss(-.31f,.45f,chop+.2f));
        }
        out=col;
    });
    if(!below){
        // Short-lived sparks rise with the hot cores and drift downwind.
        RNG r{412};
        for(int i=0;i<440;i++){
            float u=r(-.87f,.87f),life=r(.36f,1.55f),age=fract(t/life+r());
            float energy=slick().sample(u,.024f,max(0.f,t-age*life)).x;
            float rise=r(45,315)*energy;
            P at={960+1120*u+age*age*89+14*sinf(7*age+i),394+bob-rise*age*(1.5f-.5f*age)};
            float light=energy*energy*ss(0,.15f,age)*ss(1,.55f,age);
            p.line(at,at+P{-1,2.5f},1.65f,V{4,1,.15f},light,true);
        }
    }
    if(below){
        // Scatter bright distant windows into their surroundings before adding bubbles.
        Pyramid scatter;
        scatter.build(p.img,p.w,p.h,p.s,6);
        p.box(0,0,WIDTH,HEIGHT,[&](V& col,float x,float y){
            col=col*.54f+scatter.at(x,y+p.oy,9)*.32f+scatter.at(x,y+p.oy,30)*.21f;
        });
        p.snow(1450,1);
        RNG air{116};
        for(int i=0;i<210;i++){
            float z=air(.45f,2),r=air(1,5)/z;
            P at={960+air(-860,860)/z+18*sinf(i+t),fract(air()-t*.21f/z)*1000-90};
            p.disc(at,r,r,{.02f,.08f,.07f},.43f);
            p.disc(at+P{-.28f*r,.52f*r},r*.48f,r*.21f,{.31f,.64f,.55f},.36f,true);
        }
    }
}
}
