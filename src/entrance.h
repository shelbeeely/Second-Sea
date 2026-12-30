#pragma once
#include "landmarks.h"
// Where the line from the lighthouse ends: the bathysphere station of the Welcome
// Pavilion, the way into Rapture. Four open arches stand one behind the other, each with a part of one
// sentence on it, and each lights as the bathysphere comes to it. Behind them is a
// stone rim in a horseshoe of lamps, and through it the station under its vault of green
// glass. After the owner's reference video and pictures, but seen from outside.
//
// The last stretch of the line lies along the lens's own line of sight. So from
// there, and only from there, the arches are true circles about one point.
struct Entrance : Landmarks {
    static constexpr V RIM={400,-881,257};                  // the middle of the rim, in the lighthouse's frame
    static constexpr V LENS={141,-356,2725};                // where the farewell is seen from as the ball goes in
    static constexpr float AD_OFFSET=35.f;
    static constexpr int ARCHES=4;
    static constexpr const char* WORDS[ARCHES]={"ALL GOOD THINGS","OF THIS EARTH","FLOW","INTO THE CITY"};
    // How far before the rim each stands; the radius its letters stand on; their height.
    // They close in like a funnel, or the near ones would hide the far ones.
    static constexpr float AHEAD[ARCHES]={242,184.5f,127,69.5f},ROUND[ARCHES]={119,101,83,65},CAP[ARCHES]={13.4f,13.5f,13.6f,13.7f};      // no wider than the front of the hall behind them
    // Passenger approach, in decimetres. The last ring carries the original OBJ.
    // Keep the optical compensations of the legacy distant lens separate.
    static constexpr float RIDE_RADIUS[ARCHES]={65,61,58,ROUND[3]};
    static constexpr float RIDE_CAP[ARCHES]={8.8f,9.f,10.f,CAP[3]};
    static constexpr float EXPORT_DEPTH=46; // final sign plane relative to the lamp drum
    static constexpr float EDGE=.66f;                       // half the height of the plate they stand on, by theirs
    static constexpr float HOLE=36,LAMPS=53;                // the radius of the way in, and of the ring of lamps
    static constexpr int BULBS=11;
    enum Part {LETTER=0,STEEL=10,DARK=14,CARVED=15,SEAL_LIGHT=17,DOOR=18,TRIM=19,STONE_=20,GRILLE=21,DISC=22,RELIEF=23,LOUNGE=25,LIFT=26,CHAMBER=30,POSTER=31,STRING=34,LAMP=40};
    static V ahead(){return norm(LENS-RIM);}
    static V side(){return norm(cross(V{0,1,0},ahead()));}
    static V top(){return cross(ahead(),side());}
    static V place(float x,float y,float z){return RIM+side()*x+top()*y+ahead()*z;}
    static void sloped(Builder& b){b.O=RIM;b.k=1;b.X=side();b.Z=ahead();b.Y=top();}
    static void plumb(Builder& b){b.O=RIM;b.k=1;b.X=side();b.Y={0,1,0};b.Z=cross(b.X,b.Y);}
    static void inward(Builder& b){b.O=RIM;b.k=1;b.X=side();b.Y=ahead();b.Z=cross(b.X,b.Y);}   // for what is turned about the line of sight
    // The moving panel is a separate rigid instance. Its print, type and
    // metal edging all use the same station-local coordinates.
    static void coffeePanel(Builder& b,bool printed=false){
        sloped(b);
        b.mat=ARCH;b.id=POSTER+1;
        const float h=printed?11.f*4/3:12.f;
        b.quad({-11,-29-h,-155},{11,-29-h,-155},{11,-29+h,-155},{-11,-29+h,-155});
        b.id=TRIM;
        for(int e:{-1,1}){
            float x=e*11.4f,y=-29+e*(h+.4f);
            b.box(x-.45f,x+.45f,-30-h,-28+h,-157,-154.8f,.12f);
            b.box(-11.5f,11.5f,y-.45f,y+.45f,-157,-154.8f,.12f);
        }
        if(!printed)write(b,"DEEP ROAST",{0,-37,-154.8f},1.52f,.105f,35,0);
    }
    static void dockDoor(Builder& b){
        // Backlit glass leaves, stepped bronze jambs and a central fan.
        for(int e:{-1,1}){
            b.id=DOOR;
            b.box(e<0?-13.f:0.f,e<0?0.f:13.f,-57,-19,-167,-165);
            b.id=TRIM;
            for(int j=0;j<3;j++){
                float x=e*(13.f+1.55f*j);
                b.box(x-.53f,x+.53f,-58,-3-j*4,-166,-161+j,.18f);
            }
            for(int j=0;j<4;j++){
                float y=-44+3.4f*j;
                b.tube({{e*1.3f,y,-163},{e*10.8f,y+8,-163},{e*10.8f,-22,-163}},.32f,.32f,7);
            }
            b.box(e*1.1f-.35f,e*1.1f+.35f,-56,-22,-164,-161,.12f);
            b.box(e*9.f-.36f,e*9.f+.36f,-55,-41,-164,-162,.12f);
            b.id=STRING;
            for(int i=0;i<21;i++)b.ball({e*18.5f,-55.f+2.9f*i,-160},.85f,18);
        }
        b.id=TRIM;
        b.box(-17,17,-59,-56,-167,-157,.35f);
        b.ball({0,-42,-161},2.6f,24);
        b.id=DOOR;b.ball({0,-42,-159},1.35f,18);
    }
    static void build(Builder& b,bool replaceFinal=false,bool proceduralLetters=false){
        const auto &radii = replaceFinal ? RIDE_RADIUS : ROUND;
        const auto &caps = replaceFinal ? RIDE_CAP : CAP;
        b.mat=ARCH;
        auto round_=[&](float R,float a0,float a1,float z,float r,int n){vector<V> p;for(int i=0;i<=n;i++){const float a=mix(a0,a1,float(i)/n);p.push_back({R*sinf(a),R*cosf(a),z});}b.tube(p,r,-1,8);};
        sloped(b);
        for(int k=0;k<ARCHES;k++){
            const float R=radii[k],cap=caps[k],z=(replaceFinal&&k==3?EXPORT_DEPTH:AHEAD[k]),low=R-EDGE*cap,high=R+EDGE*cap,gap=.30f,wide=replaceFinal&&k==3?.815f:width(WORDS[k],cap,gap)/R*.5f+.13f,open=2.42f;
            // The plate the letters stand on, and the open hoops under it.
            b.id=DARK;const int n=40;for(int i=0;i<n;i++){const float p=mix(-wide,wide,float(i)/n),q=mix(-wide,wide,float(i+1)/n);auto at=[&](float r,float a,float d){return V{r*sinf(a),r*cosf(a),z+d};};
                b.quad(at(low,p,-3),at(low,q,-3),at(high,q,-3),at(high,p,-3));b.quad(at(low,q,-7),at(low,p,-7),at(high,p,-7),at(high,q,-7));b.quad(at(high,p,-3),at(high,q,-3),at(high,q,-7),at(high,p,-7));b.quad(at(low,q,-3),at(low,p,-3),at(low,p,-7),at(low,q,-7));}
            b.id=STEEL+k;round_(high,-open,open,z-4,1.5f,64);round_(low,-open,open,z-4,1.5f,64);
            for(int e:{-1,1})b.tube({{low*sinf(e*wide),low*cosf(e*wide),z-4},{high*sinf(e*wide),high*cosf(e*wide),z-4}},1.9f,1.9f,7);
            for(int e:{-1,1})for(int i=0;i<=6;i++){const float a=e*mix(open,wide+.16f,i/6.f);b.tube({{low*sinf(a),low*cosf(a),z-4},{high*sinf(a),high*cosf(a),z-4}},1.5f,1.5f,6);}
            if(replaceFinal&&!proceduralLetters&&k==ARCHES-1)continue;
            b.id=LETTER+k;round(b,WORDS[k],{0,0,z+1},{1,0,0},{0,1,0},R,cap,cap*.082f,0,gap);
        }
        // Great curved arms come down from the towers on either side and hold them, with a lamp here and there.
        for(int e:{-1,1})for(int k=0;k<ARCHES;k++){
            const float R=radii[k]-EDGE*caps[k],z=(replaceFinal&&k==3?EXPORT_DEPTH:AHEAD[k])-4,far=R+15-2.5f*k,r=4.f-.7f*k;const V knee={e*far,4,z};
            const float shoulder=replaceFinal ? far+14.f : 124.f-12*k+.14f*z;
            const V a={e*(104.f-9*k),262.f-16*k,-26},c={e*shoulder,238.f-20*k,z*.62f},d={e*(far+30.f-8*k),104.f-12*k,z+6};vector<V> p;
            for(int i=0;i<=20;i++){const float u=i/20.f,v=1-u;p.push_back(a*(v*v*v)+c*(3*v*v*u)+d*(3*v*u*u)+knee*(u*u*u));}
            b.id=DARK;b.tube(p,r,r*.82f,9);b.ball(knee,r*1.9f,12);b.tube({knee,{e*R,-2,z}},r*.72f,r*.6f,8);
            if(k<2)for(int i=3;i<18;i+=4){const V q=p[i]+V{0,0,r+1.2f};b.id=LAMP+1;b.ball(q,2.3f,8);}
        }
        // The rim: a drum of dressed stone round the way in, lettered, in a square housing.
        inward(b);const float H=HOLE;b.id=CARVED;
        b.lathe({{H,-34},{H,0},{H+2.5f,4},{H+5,5},{H+13,5},{H+14,2},{H+14,-6},{LAMPS+9,-7},{LAMPS+10,-12},{LAMPS+10,-34}},72);
        b.id=DARK;b.lathe({{H+.5f,-44},{H+.5f,-30}},48);
        sloped(b);b.id=CARVED+1;const float cap=6.6f,on=H+9;
        round(b,"RAPTVRE",{0,0,6.5f},{1,0,0},{0,1,0},on,cap,1.0f,-1.02f,.34f);round(b,"TRANSIT",{0,0,6.5f},{1,0,0},{0,1,0},on,cap,1.0f,1.02f,.34f);round(b,"AVTHORITY",{0,0,6.5f},{1,0,0},{0,1,0},on,cap,1.0f,PI,.30f,true);
        for(int i=0;i<BULBS;i++){const float a=PI+.50f*(i-BULBS/2);const V o={LAMPS*sinf(a),LAMPS*cosf(a),-3};b.id=DARK;b.ball(o+V{0,0,-3},4.2f,10);b.id=LAMP;b.ball(o+V{0,0,replaceFinal?7.f:1.5f},replaceFinal?3.9f:3.3f,12);}
        if(replaceFinal){
            // Stepped station frontage fills the view behind the lettering.
            for(int e:{-1,1}){
                auto wing=[&](float l,float r,float bottom,float top,float front,uint32_t id){
                    b.id=id;b.box(min(e*l,e*r),max(e*l,e*r),bottom,top,-82,front,1);
                };
                wing(74,380,-340,320,-42,CARVED);
                wing(77,128,-320,290,-25,STONE_);
                wing(130,246,-330,310,-32,CARVED);
                for(int j=0;j<18;j++){
                    float x=80+10*j;
                    wing(x,x+4,-292,278,j<5?-19:-27,GRILLE);
                }
                wing(76,345,-14,-6,-12,DARK);
                wing(123,134,-312,300,-15,STONE_);
            }
            b.id=CARVED;b.box(-76,76,-340,-103,-82,-32,1);
        }
        // It is set in a gate of the same stone: two posts, a sill with the name of the hall, and over
        // it a winged bar of brass with the seal between its two words, a panel in relief and three finials.
        auto gate=[&](float x0,float x1,float y0,float y1,float z1,uint32_t id=CARVED){b.id=id;b.box(x0,x1,y0,y1,-34,z1,1.2f);};
        for(int e:{-1,1}){gate(min(e*50.f,e*76.f),max(e*50.f,e*76.f),-104,122,-16);gate(min(e*58.f,e*74.f),max(e*58.f,e*74.f),-100,-46,-11);gate(min(e*57.f,e*75.f),max(e*57.f,e*75.f),-46,-41,-9);
            gate(min(e*58.f,e*72.f),max(e*58.f,e*72.f),122,146,-18);gate(min(e*61.f,e*69.f),max(e*61.f,e*69.f),146,160,-20);}
        gate(-50,50,-104,-52,-16);gate(-49,49,-95,-77,-12,DARK);gate(-50,50,66,76,-14);gate(-50,50,114,122,-14);gate(-14,14,122,152,-14);gate(-10,10,152,170,-17);gate(-5,5,170,182,-20);
        if(!replaceFinal){b.id=CARVED+1;write(b,"TORRANCE HALL",{0,-86,-10},9.4f,.8f,CARVED+1,0,false,.20f);}
        b.id=RELIEF;b.box(-50,50,76,114,-30,-22,.3f);
        for(int i=-9;i<=9;i++){const float x=i*5.1f,h=8+22*rnd(hash32(i*37u+411));b.box(x-2.1f,x+2.1f,77,77+h,-24,-18-3*rnd(hash32(i*31u+7)),.4f);}
        for(int e:{-1,1})b.slab(e>0?vector<P>{{4,50},{52,50},{61,56},{64,64},{4,64}}:vector<P>{{-4,50},{-4,64},{-64,64},{-61,56},{-52,50}},-12,-4);
        b.id=DISC;b.ball({0,57,-3},9.5f,20);{vector<V> p;for(int i=0;i<=28;i++)p.push_back({10.5f*sinf(TAU*i/28),57+10.5f*cosf(TAU*i/28),2});b.tube(p,1.4f,-1,7);}
        write(b,"R",{0,57,7},10,1.1f,DISC,0);if(!replaceFinal){write(b,"AD",{-30,57,-3},7.5f,.7f,CARVED+1,0);write(b,"IDEM",{32,57,-3},7.5f,.7f,CARVED+1,0);}
        if(replaceFinal){
            // Frosted light guide on the inner bevel, clear of the bore and type.
            b.id=SEAL_LIGHT;
            round_(H+3.5f,0,TAU,5.4f,1.15f,96);
            // Recessed concentric seals, with clamp heads outside the clear bore.
            for(int depth : {-8,-21,-35}){
                b.id=STEEL+3;
                round_(H+.25f,0,TAU,float(depth),1.3f,72);
                b.id=RELIEF;
                for(int j=0;j<24;j++){
                    const float a=j*TAU/24;
                    b.ball({H*sinf(a),H*cosf(a),float(depth)+1},.88f,7);
                }
            }
            dockDoor(b);
        }
        // The station: walls that hold the light, a vault of glass over it, two red hangings and a poster
        // between them, two strings of lamps. The line leaves it to the right.
        b.id=CHAMBER;b.quad({-66,-60,-168},{150,-60,-168},{150,66,-168},{-66,66,-168});b.quad({-66,-60,-40},{-66,-60,-168},{-66,66,-168},{-66,66,-40});b.quad({-66,-60,-40},{150,-60,-40},{150,-60,-168},{-66,-60,-168});b.quad({-66,66,-168},{150,66,-168},{150,66,-40},{-66,66,-40});
        for(int k=-1;k<=1;k++){if(replaceFinal&&!k)continue;const float w=k?6.5f:10.f,h=k?15.f:12.f,x=k*(replaceFinal?AD_OFFSET:30.f),y=k?(replaceFinal?-16.f:-27.f):-29.f,z=-166;b.id=POSTER+k+1;b.quad({x-w,y-h,z},{x+w,y-h,z},{x+w,y+h,z},{x-w,y+h,z});}
        if(replaceFinal){

            for(int e:{-1,1}){
                write(b,"SHAKE",{e*AD_OFFSET,-28,-165.6f},1.48f,.1f,35,0);
                b.id=RELIEF;
                for(int side:{-1,1}){
                    float x=e*AD_OFFSET+side*6.8f;
                    b.box(x-.28f,x+.28f,-31.7f,-.3f,-167,-165,.12f);
                }
            }
        }
        if(!replaceFinal){b.id=STRING;for(int e:{-1,1})for(int i=0;i<13;i++)b.ball({e*18.5f,-44.f+2.9f*i,-163},1.2f,18);}
        // The front of the Welcome Center, plumb, in three steps.
        plumb(b);b.id=STONE_;
        auto block=[&](float x0,float x1,float y0,float y1,float z0,float z1){b.id=STONE_;b.box(x0,x1,y0,y1,z0,z1,1.6f);};
        // Round the way in it is left open, and behind the front on the right, where the ball draws aside to its berth.
        const float Q=LAMPS+7;block(-100,-Q,-300,186,-120,-22);block(Q,100,-300,-95,-120,-22);block(Q,100,75,186,-120,-22);block(Q,100,-95,75,-40,-22);block(-Q,Q,Q,186,-120,-22);// The horizontal plinth used to project through the sloping chamber floor.
        block(-Q,Q,-300,replaceFinal?-98.f:-Q,-120,-22);
        block(-78,78,186,226,-120,-30);block(-52,52,226,256,-120,-38);block(-24,24,256,280,-116,-46);
        for(int e:{-1,1})for(int i=0;i<3;i++){const float x=e*(82.f+7*i);block(x-2.4f,x+2.4f,-300,204.f-16*i,-30,-15.f+2*i);}
        for(int e:{-1}){
            block(min(e*100.f,e*164.f),max(e*100.f,e*164.f),-300,118,-120,-40);block(min(e*108.f,e*150.f),max(e*108.f,e*150.f),118,140,-114,-48);
            for(int i=0;i<4;i++){const float x=e*(108.f+17*i);block(x-1.8f,x+1.8f,-300,126,-44,-35);}
            b.id=GRILLE;for(int i=0;i<3;i++){const float x=e*(116.5f+17*i);for(float q:{-3.6f,0.f,3.6f})b.box(x+q-.8f,x+q+.8f,-120,92,-41,-38.5f,.2f);for(float y=-110;y<92;y+=20)b.box(x-4.6f,x+4.6f,y,y+1.6f,-41,-38.2f,.2f);}
        }
        // The way on for whoever has arrived, along its east side: the lounge beside the station,
        // a tunnel of glass, a small waiting room, and the Atrium, the tallest hall in the city.
        // Its three lifts are never still; solid.h moves them.
        block(84,113,-300,-32,-60,-8);block(81,116,-32,-28,-64,-5);b.id=LOUNGE;b.box(87.5f,109.5f,-62,-38,-10,-7,.2f);
        block(153,174,-300,-30,-104,-40);block(151,176,-30,-26,-106,-38);b.id=LOUNGE;b.box(157,170,-60,-40,-42,-39,.2f);
        block(174,212,-300,296,-110,-44);block(178,208,296,314,-104,-50);block(184,202,314,328,-98,-56);block(189,197,328,342,-92,-62);
        for(int k=0;k<4;k++)block(176.4f+10.9f*k,179.4f+10.9f*k,-300,304,-44,-39);
        for(int k=0;k<3;k++){b.id=LIFT+k;b.box(180.4f+10.9f*k,186.3f+10.9f*k,-70,288,-45,-42.5f,.1f);}
        gallery(b,RIM+side()*112+V{0,-67,0}+b.Z*-62,RIM+side()*154+V{0,-67,0}+b.Z*-62,4711,1.05f);plumb(b);
        // And on its west side another, higher up, from a landing on the rock. The bathysphere passes below it.
        gallery(b,{120,-781,246},RIM+side()*-161+V{0,100,0}+b.Z*-76,4729,1.25f);plumb(b);
        // The name the place goes by, like the others in the city.
        if(!replaceFinal){b.mat=GLOW;write(b,"WELCOME",{0,-121,-14},15.5f,1.35f,8,0,false,.20f);write(b,"PAVILION",{0,-142,-14},15.5f,1.35f,8,0,false,.20f);b.mat=ARCH;}
        // Over it a blind arch, and the seal of the line.
        vector<V> hood;for(int i=0;i<=24;i++){const float a=mix(-PI/2,PI/2,i/24.f);hood.push_back({54*sinf(a),88+42*cosf(a),-19});}b.id=STONE_;b.tube(hood,4.2f,-1,8);
        vector<V> inner;for(int i=0;i<=24;i++){const float a=mix(-PI/2,PI/2,i/24.f);inner.push_back({44*sinf(a),88+33*cosf(a),-20});}b.tube(inner,2.6f,-1,8);
        for(int i=-1;i<=1;i++)block(i*16.f-3.6f,i*16.f+3.6f,88,i?104.f:112.f,-24,-17);
        const V seal={0,163,-18};b.id=DISC;for(float r:{24.f,18.f}){vector<V> p;for(int i=0;i<=36;i++)p.push_back(seal+V{r*sinf(TAU*i/36),r*cosf(TAU*i/36),0});b.tube(p,1.8f,-1,7);}
        for(int i=0;i<20;i++){const float a=TAU*i/20;b.tube({seal+V{12*sinf(a),12*cosf(a),0},seal+V{17*sinf(a),17*cosf(a),0}},.8f,.8f,5);}
        write(b,"R",seal+V{0,0,1},14,1.5f,DISC,0);
        b.O={};b.yaw(0);
    }
    // The stop it starts from. The lock under the lighthouse is one end of the Rapture
    // Metro, and has the sign of the line beside it: a dark disc in a ring of light.
    static constexpr V DOCK={-176,-512,236};
    // The air the tower draws in goes down to the city in three mains, clamped to
    // the front of the shaft, to a valve house on its foot. They keep to the right of the
    // crabs and of the beam that finds them.
    static void mains(Builder& b){
        b.O={};b.yaw(0);b.k=1;const float foot=-1040;
        for(int k=0;k<3;k++){
            auto x=[&](float y){(void)y;return 8.f+17*k;};
            vector<V> p;float last=0;
            for(float y=-452;y>=foot;y-=24){Hit h;h.t=2000;const V o={x(y),y,1000};float z=world().rock.cast<false>(o,{0,0,-1},h)?1000-h.t:last;z=max(z,world().tower.cast<false>(o,{0,0,-1},h)?1000-h.t:-1e9f);z=clamp(z,40,420)+11;
                if(!p.empty())z=max(z,last-9);
                last=z;p.push_back({x(y),y,z});}
            for(int n=0;n<2;n++)for(size_t i=1;i+1<p.size();i++)p[i].z=max(p[i].z,(p[i-1].z+p[i+1].z)*.5f);
            b.mat=IRON;b.id=0;b.tube(p,5.6f,5.6f,10);
            for(size_t i=1;i<p.size();i+=2){const V d=norm(p[i]-p[i-1]);b.mat=BRONZE;b.id=9;b.tube({p[i]-d*2.2f,p[i]+d*2.2f},7.6f,7.6f,10);}
            if(k==1){const V e=p.back();b.mat=CONCRETE;b.id=773;b.box(e.x-38,e.x+38,foot-20,foot+34,e.z-30,e.z+24,2);b.box(e.x-28,e.x+28,foot+34,foot+44,e.z-22,e.z+14,1.5f);b.mat=GLOW;b.id=9;for(int i=-2;i<=2;i++)b.box(e.x+i*13-3.6f,e.x+i*13+3.6f,foot+6,foot+24,e.z+24,e.z+25,.2f);}
        }
        b.O={};
    }
    static void dock(Builder& b){
        mains(b);
        b.O=DOCK;b.yaw(0);b.k=1;b.mat=IRON;b.id=0;const float w=104,h=30;
        b.mat=GAUGE;b.id=6;b.box(-w,w,-h,h,-4,0,.8f);b.mat=BRASS;b.id=0;b.tube({{-w,-h,0},{w,-h,0},{w,h,0},{-w,h,0},{-w,-h,0}},1.7f,1.7f,6);
        b.mat=GAUGE;write(b,"RAPTURE",{28,13,2.2f},21,2.0f,8,0,false,.24f);write(b,"METRO",{28,-13,2.2f},21,2.0f,8,0,false,.24f);
        const V o={-70,0,3};vector<V> ring;for(int k=0;k<=36;k++)ring.push_back(o+V{18*sinf(TAU*k/36),18*cosf(TAU*k/36),0});b.id=8;b.tube(ring,2.2f,-1,8);
        b.tube({o+V{-23,0,1},o+V{23,0,1}},2.2f,2.2f,7);
        b.mat=IRON;b.id=0;for(float x:{-.8f,-.27f,.27f,.8f}){b.tube({{x*w,h*.6f,-3},{x*w*.7f,h*.6f,-130}},2.2f,2.2f,6);b.tube({{x*w,-h*.6f,-3},{x*w*.7f,h*.6f,-120}},1.5f,1.5f,6);}
        b.tube({{-w*.56f,h*.6f,-130},{w*.56f,h*.6f,-130},{76,h*.6f,-186}},2.6f,2.6f,6);
        for(float x:{-.62f,0.f,.62f}){b.mat=IRON;b.id=0;b.tube({{x*w,h,-2},{x*w,h+9,3},{x*w,h+11,10},{x*w,h+7,14}},1.1f,1.1f,6);b.mat=GAUGE;b.id=10;b.ball({x*w,h+5,14.5f},2.5f,8);}
        b.O={};
    }
};
