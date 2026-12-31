#pragma once
#include "model.h"
// The piece of DF-0301's cabin that Jack is in: 9.8 metres of a 707, 3.76 metres through, torn off at both ends. x runs to the
// end that is up, y is up in it and z to the right. The middle of the round is 0, the upper end at 0.
namespace Crash {
// What the things of the passengers are made of. Over 4 a number means its colour, whatever the material.
enum Paint:uint32_t {BARE=600,LINING,CLOTH,COVER,CARPET,STEEL,GREEN,BLUE,STRAP,LEATHER,PEARL,PAPER,GLASSY,TWEED,SOCKET,NAVY,BROWN,ASH,ROSE,WHITE,DARK,FAIR,YELLOW,LIVERY,PALE,LINE,POLISH,PAINTS};
inline V ink(uint32_t id,Mat mat){
    static constexpr V INK[]={{.36f,.38f,.40f},{.42f,.39f,.32f},{.44f,.055f,.040f},{.62f,.56f,.40f},{.10f,.075f,.06f},{.62f,.66f,.68f},{.20f,.23f,.115f},{.045f,.12f,.34f},{.17f,.045f,.03f},{.14f,.075f,.04f},{.82f,.76f,.62f},{.66f,.62f,.50f},{.05f,.16f,.15f},{.26f,.25f,.19f},{.05f,.05f,.05f},{.040f,.050f,.085f},{.12f,.075f,.045f},{.17f,.17f,.16f},{.34f,.10f,.11f},{.58f,.56f,.52f},{.035f,.026f,.020f},{.30f,.20f,.09f},{.46f,.31f,.045f},{.035f,.11f,.31f},{.40f,.43f,.43f},{.50f,.34f,.045f},{.30f,.31f,.32f}};
    if(id>=BARE&&id<PAINTS)return INK[id-BARE];
    return mat==STONE?V{.30f,.31f,.32f}:mat==IRON?V{.085f,.09f,.095f}:mat==BRASS?V{.30f,.21f,.09f}:mat==BRONZE?V{.17f,.10f,.055f}:V{.20f,.20f,.21f};
}
// Cloth that has taken up water is dark and does not shine.
inline float soaked(uint32_t id){return id==CLOTH||id==COVER||id==TWEED||id==PAPER||(id>=NAVY&&id<=DARK)?.62f:1.f;}
namespace Hull {
constexpr float R=18.8f,LONG=98,FLOOR=-7.5f,PITCH=8.6f,STEP=2.55f;constexpr int ROWS=11,NX=38,NQ=48;
inline float torn(int i){const float up=(NX-1-i)*STEP,low=i*STEP;return .95f*ss(13,0,up)+.8f*ss(8,0,low);}
// One row on one side: three seats that look towards the open end.
struct Row {V at;float lean,turn;bool there;};
inline Row row(int k,int side){
    const uint32_t id=hash32(k*2+(side>0)+71);const bool loose=k<2;
    return {{-7.5f-PITCH*k,FLOOR,side*9.7f},loose?.30f*(rnd(id)-.3f):0.f,loose?.35f*(rnd(id+5)-.5f):0.f,!(k==0&&side>0)};
}
// Stuffed, with round edges: `half` is its size from the middle.
inline void cushion(Builder& b,V o,V half){
    constexpr int N=20;constexpr float END[][2]={{-1,.35f},{-.97f,.72f},{-.86f,.93f},{-.6f,1},{.6f,1},{.86f,.93f},{.97f,.72f},{1,.35f}};
    const auto at=[&](int i,int k){const float a=k*TAU/N,c=cosf(a),s=sinf(a);return V{o.x+half.x*END[i][1]*std::copysign(powf(fabsf(c),.5f),c),o.y+half.y*mix(1.f,END[i][1],.35f)*std::copysign(powf(fabsf(s),.5f),s),o.z+half.z*END[i][0]};};
    const auto out=[&](V p){const V q{(p.x-o.x)/half.x,(p.y-o.y)/half.y,(p.z-o.z)/half.z};return norm(V{q.x*q.x*q.x/half.x,q.y*q.y*q.y/half.y,q.z*q.z*q.z*q.z*q.z/half.z});};
    for(int i=0;i<7;i++)for(int k=0;k<N;k++){const V a=at(i,k),c=at(i+1,k),d=at(i+1,k+1),e=at(i,k+1);b.smoothTri(a,c,d,out(a),out(c),out(d));b.smoothTri(a,d,e,out(a),out(d),out(e));}
    for(int i:{0,7})for(int k=1;k+1<N;k++)b.tri(at(i,0),at(i,k),at(i,k+1));
}
inline Builder stands(const Builder& b,const Row& r){
    Builder w=b;w.O=b.to(r.at);w.yaw(r.turn);w.X=norm(V{cosf(r.lean)*cosf(r.turn),sinf(r.lean),-sinf(r.turn)});w.Z=norm(cross(w.X,{0,1,0}));w.Y=cross(w.Z,w.X);
    for(V* v:{&w.X,&w.Y,&w.Z})*v=b.dir(*v);
    return w;
}
inline void seats(Builder& b,const Row& r){
    Builder w=stands(b,r);
    for(int s=-1;s<=1;s++){
        const float z=4.75f*s;w.mat=STONE;w.id=CLOTH;
        cushion(w,{0,3.6f,z},{2.3f,.75f,2.1f});
        Builder back=w;back.O=w.to({-2.0f,4.1f,z});const V up=norm(w.Y-w.X*.24f);back.Y=up;back.X=norm(cross(up,w.Z));
        cushion(back,{0,2.6f,0},{.62f,2.8f,2.1f});cushion(back,{0,5.9f,0},{.52f,1.35f,1.75f});back.id=COVER;cushion(back,{0,6.05f,0},{.60f,1.28f,1.5f});
        w.mat=IRON;w.id=STEEL;for(int e:{-1,1})w.box(-1.9f,1.9f,5.8f,6.2f,z+e*2.37f-.18f,z+e*2.37f+.18f,.1f);
    }
    w.mat=IRON;w.id=0;for(float z:{-5.f,0.f,5.f}){w.tube({{1.6f,3,z},{1.8f,0,z}},.2f);w.tube({{-1.7f,3,z},{-1.9f,0,z}},.2f);}
}
inline const Mesh& cabin(){static const Mesh all=[]{
    Mesh m;Builder b(m);RNG r{3010};
    const auto at=[&](float x,float q,float R_){return V{x,R_*cosf(q),R_*sinf(q)};};
    // The skin and the lining inside it, in panels. Both lack the windows, and at the ends the storm has had the rest.
    vector<char> skin(NX*NQ),lining(NX*NQ);
    for(int i=0;i<NX;i++)for(int k=0;k<NQ;k++){
        const float q=(k+.5f)*TAU/NQ,y=R*cosf(q);const bool window=fabsf(y-3.2f)<1.35f&&i%2;const float ragged=torn(i)*(.75f+.5f*sinf(3*q+1)*sinf(5*q));
        skin[i*NQ+k]=!window&&r()>ragged*.9f;lining[i*NQ+k]=!window&&y>FLOOR-1&&r()>ragged*1.25f+.035f;
    }
    const auto shell=[&](const vector<char>& has,float out,float in,Mat mat,uint32_t id){
        b.mat=mat;b.id=id;const auto is=[&](int i,int k){return i>=0&&i<NX&&has[i*NQ+(k+NQ)%NQ];};
        for(int i=0;i<NX;i++)for(int k=0;k<NQ;k++){
            if(!is(i,k))continue;
            const float x0=i*STEP-LONG,x1=x0+STEP,q0=k*TAU/NQ,q1=(k+1)*TAU/NQ;
            const V n0{0,cosf(q0),sinf(q0)},n1{0,cosf(q1),sinf(q1)};
            for(float s:{out,in}){const V a=at(x0,q0,s),c=at(x1,q0,s),d=at(x1,q1,s),e=at(x0,q1,s);const float w=s==out?1.f:-1.f;b.smoothTri(a,c,d,n0*w,n0*w,n1*w);b.smoothTri(a,d,e,n0*w,n1*w,n1*w);}
            if(!is(i-1,k))b.quad(at(x0,q0,out),at(x0,q1,out),at(x0,q1,in),at(x0,q0,in));
            if(!is(i+1,k))b.quad(at(x1,q0,out),at(x1,q1,out),at(x1,q1,in),at(x1,q0,in));
            if(!is(i,k-1))b.quad(at(x0,q0,out),at(x1,q0,out),at(x1,q0,in),at(x0,q0,in));
            if(!is(i,k+1))b.quad(at(x0,q1,out),at(x1,q1,out),at(x1,q1,in),at(x0,q1,in));
        }
    };
    shell(skin,R,R-.16f,PLATE,BARE);shell(lining,R-1.0f,R-1.1f,STONE,LINING);
    // Frames every 51 cm. At the open end they stand out of the skin, bent.
    b.mat=IRON;b.id=0;
    for(int i=0;i<=NX+2;i+=2){
        const float x=i*STEP-LONG,past=ss(-12,4,x);float from=0,to=TAU;if(i>=NX-4){from=r(.2f,1.2f);to=from+r(2.6f,4.9f);}
        vector<V> hoop;for(int k=0;k<=30;k++){const float q=mix(from,to,k/30.f),off=past*(1.6f*sinf(2*q+i)+.8f*sinf(5*q));hoop.push_back(at(x+off,q,R-.62f+past*.9f*sinf(3*q+i)));}
        b.tube(hoop,.34f,i>=NX-4?.16f:.34f,5);
    }
    for(int k=0;k<16;k++){const float q=(k+.3f)*TAU/16;b.tube({at(-LONG+r(-3,4),q,R-.40f),at(-20,q,R-.40f),at(r(-8,5),q+r(-.05f,.05f),R-.4f+r(-1,1.2f))},.16f,.12f,4);}
    // The floor, its carpet and the beams under it, gone where the end is torn.
    for(int i=0;i<19;i++){const float x=-LONG+5.1f*i;for(int k=-3;k<3;k++){if(r()<ss(-13,0,x+5)*.95f)continue;b.mat=STONE;b.id=k==-1||k==0?CARPET:uint32_t(CARPET);b.box(x,x+5.06f,FLOOR-.35f,FLOOR,k*5.5f,k*5.5f+5.46f,.04f);}b.mat=IRON;b.id=0;if(x<-9)b.box(x-.2f,x+.2f,FLOOR-1.9f,FLOOR-.36f,-16.4f,16.4f,.05f);}
    // The racks for the hats over the windows, and the band of the ceiling between them.
    for(int e:{-1,1})for(int i=0;i<18;i++){const float x=-LONG+5.1f*i;if(r()<ss(-22,-6,x+5)*.9f)continue;const float a=e*10.2f,c=e*15.6f;b.mat=STONE;b.id=LINING;b.box(x,x+5.0f,7.6f,8.2f,min(a,c),max(a,c),.15f);b.mat=IRON;b.id=STEEL;b.tube({{x,8.9f,a},{x+5,8.9f,a}},.14f,.14f,5);}
    for(int k=0;k<ROWS;k++)for(int e:{-1,1}){const Row w=row(k,e);if(w.there)seats(b,w);}
    // Wires and strips that hang out of the open end.
    b.mat=IRON;b.id=SOCKET;for(int i=0;i<13;i++){const float q=r(-1.9f,1.9f),x=r(-14,-3);vector<V> p;V o=at(x,q,R-1.4f);for(int k=0;k<7;k++){p.push_back(o);o+=V{r(.3f,1.6f),-cosf(q)*r(.4f,1.5f),-sinf(q)*r(.2f,1.0f)+r(-.5f,.5f)};}b.tube(p,.10f,.06f,4);}
    return m;
}();return all;}
}
}
