#pragma once
#include "model.h"
// The bedrock under the crater, as far as the bottle shows it: it fills the foot of the glass
// from wall to wall, and here is where it meets the glass. The city goes on inside the rock: halls
// with their windows at the pane, one below the other, shafts between them, and tubes. On the
// right the crevice is cut down through all of it. In units of the city, from its ground.
struct Seamount {
    static constexpr float BED=(FLOOR-Kept::GROUND)/Kept::CITY,GAP=.11f+(Flask::BODY.hi-FLOOR)*Flask::BODY.lean;       // the floor of the glass; what is left free along a wall that comes in on its way down
    static constexpr float WEST=Kept::MIDDLE.x-(Flask::WIDE-WALL-GAP)/Kept::CITY,EAST=Kept::MIDDLE.x+(Flask::WIDE-WALL-GAP)/Kept::CITY,SOUTH=Kept::MIDDLE.y+(Flask::DEEP-WALL-GAP)/Kept::CITY;
    // How far south the rock comes, at a height given by its share of the way down: to the pane, but for its joints.
    static float face(float x,float v){
        const float broad=field.n(x*.0042f+3,v*1.1f),rib=fbm3(V{x*.013f,v*1.3f,2},4),u=v*5+.8f*broad,step=ss(.40f,.97f,fract(u));
        return SOUTH-max(0.f,16+13*rib+9*broad+12*step);
    }
    Mesh mesh,halls;
    // The face at a height, not at a share of the way.
    static float cliff(float x,float y){return face(x,clamp(y/BED));}
    struct Hall {float x,y,half,high;int arches;uint32_t light;};
    static constexpr Hall HALL[]={{36,-96,70,26,9,15},{338,-128,50,24,7,12},{640,-104,62,24,8,15},{-300,-170,44,22,6,15},{196,-262,74,28,9,15},{540,-300,40,22,5,12},{-96,-350,50,24,6,15},{372,-452,54,24,7,15},{120,-610,42,22,5,12}};
    void dig(){
        Builder b(halls);
        for(const Hall& h:HALL){
            float z=-1e9f;for(int i=0;i<=6;i++)for(float y:{h.y-h.high*.6f,h.y+h.high*.6f})z=max(z,cliff(h.x+h.half*(i/3.f-1),y));z+=3;
            // A frame of dressed stone let into the rock, a cornice in two steps, and a ledge with lamps.
            b.mat=CONCRETE;b.id=773;b.box(h.x-h.half-9,h.x+h.half+9,h.y+h.high*.5f,h.y+h.high*.5f+8,z-120,z+9,1.4f);b.box(h.x-h.half*.7f,h.x+h.half*.7f,h.y+h.high*.5f+8,h.y+h.high*.5f+15,z-120,z+5,1.2f);
            b.box(h.x-h.half-12,h.x+h.half+12,h.y-h.high*.5f-9,h.y-h.high*.5f,z-120,z+15,1.4f);b.box(h.x-h.half-4,h.x+h.half+4,h.y-h.high*.5f,h.y+h.high*.5f,z-120,z,1);
            const float w=2*h.half/h.arches;
            for(int i=0;i<=h.arches;i++){const float x=h.x-h.half+w*i;b.box(x-w*.12f,x+w*.12f,h.y-h.high*.5f,h.y+h.high*.5f,z-2,z+7,.8f);}
            for(int i=0;i<h.arches;i++){
                const float x=h.x-h.half+w*(i+.5f),r=w*.33f,low=h.y-h.high*.42f,spring=h.y+h.high*.40f-r;vector<P> arch={{x-r,low},{x+r,low}};for(int k=0;k<=8;k++)arch.push_back({x+r*cosf(PI*k/8),spring+r*sinf(PI*k/8)});
                b.mat=GLOW;b.id=rnd(hash32(uint32_t(i*31+int(h.x))))<.35f?3:h.light;b.slab(arch,z,z+2.2f);b.mat=IRON;b.id=0;b.tube({{x,low,z+3},{x,spring+r,z+3}},.9f,.9f,5);b.tube({{x-r,spring,z+3},{x+r,spring,z+3}},.9f,.9f,5);b.mat=CONCRETE;b.id=773;}
        }
        // Shafts from the streets down to the halls, and tubes from hall to hall.
        auto lift=[&](float x,float y0,float y1){float z=-1e9f;for(int i=0;i<=8;i++)z=max(z,cliff(x,mix(y0,y1,i/8.f)));World::hoist(b,{x,y1,z+9},y0-y1,uint32_t(int(x)+900),8,true);};
        lift(128,-40,-262);lift(420,-40,-300);lift(-182,-40,-350);lift(286,-262,-610);
        auto tube=[&](float x0,float y0,float x1,float y1){float z=-1e9f;for(int i=0;i<=6;i++)z=max(z,cliff(mix(x0,x1,i/6.f),mix(y0,y1,i/6.f)));World::transit(b,{x0,y0,z+13},{x1,y1,z+13},804);};
        tube(106,-98,288,-128);tube(388,-128,578,-106);tube(-46,-350,122,-268);
        halls.build();
    }
    Seamount(){
        dig();
        // It goes round three sides: up the west, along the front and back up the east.
        // `along` is measured along the front, and goes on past both ends of it.
        constexpr int NX=760,NY=90;constexpr float ROUND=1.25f*Flask::BODY.cut/Kept::CITY,BACK=2300,SIDE=ROUND*PI/2+BACK;
        struct Edge {P at,out;};
        auto edge=[&](float along)->Edge{
            const float lo=WEST+ROUND,hi=EAST-ROUND,past=along<lo?lo-along:max(0.f,along-hi),s=along<lo?-1.f:1.f,a=min(past/ROUND,PI/2),on=max(0.f,past-ROUND*PI/2);
            return{{(along<lo?lo:min(along,hi))+s*ROUND*sinf(a),SOUTH-ROUND+ROUND*cosf(a)-on},{s*sinf(a),cosf(a)}};};
        vector<V> at((NX+1)*(NY+1)),lie(at.size());auto of=[](int i,int j){return size_t(j)*(NX+1)+i;};
        for(int j=0;j<=NY;j++)for(int i=0;i<=NX;i++){
            const float v=float(j)/NY,x=mix(WEST+ROUND-SIDE,EAST-ROUND+SIDE,float(i)/NX);const Edge e=edge(x);
            const P p=e.at+e.out*(face(x,v)-SOUTH);at[of(i,j)]={p.x,mix(max(Rapture::ground(p)+1,BED),BED*1.01f,v),p.y};}
        for(int j=0;j<=NY;j++)for(int i=0;i<=NX;i++)lie[of(i,j)]=norm(cross(at[of(i,min(j+1,NY))]-at[of(i,max(j-1,0))],at[of(min(i+1,NX),j)]-at[of(max(i-1,0),j)]));
        auto tri=[&](size_t a,size_t b,size_t c){mesh.tri(at[a],at[b],at[c],lie[a],lie[b],lie[c],SEABED,2);};
        for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){const size_t p=of(i,j+1),q=of(i+1,j+1),u=of(i+1,j),v=of(i,j);tri(p,q,u);tri(p,u,v);}
        mesh.build();
    }
};
inline const Seamount& seamount(){static const Seamount s;return s;}
