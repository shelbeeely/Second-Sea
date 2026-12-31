#pragma once
#include "fuselage.h"
// What the passengers had with them, as it drifts through the cabin in the trailer: a green handbag, pearls off their
// string, a blue bag with its strap, a flask, a shoe, a spoon and a fork, a cap, a book, a bottle, sheets of paper.
// In decimetres. The thinnest way through each is its y.
namespace Crash {namespace Luggage {
inline void strip(Builder& b,const vector<V>& path,float wide,V side){for(size_t i=1;i<path.size();i++){const V s=norm(side+(path[i]-path[i-1])*.15f)*wide;b.quad(path[i-1]-s,path[i]-s,path[i]+s,path[i-1]+s);b.quad(path[i-1]+s,path[i]+s,path[i]-s,path[i-1]-s);}}
// Rounds of an outline that goes along x: how far out it is in y and z there, and where its middle is.
struct Ring {float x,y,z,mid;};
inline void loft(Builder& b,const vector<Ring>& r,int sides=16,float square=1){
    const auto at=[&](const Ring& q,int k){const float a=k*TAU/sides,c=cosf(a),s=sinf(a);return V{q.x,q.mid+q.y*std::copysign(powf(fabsf(c),square),c),q.z*std::copysign(powf(fabsf(s),square),s)};};
    for(size_t i=1;i<r.size();i++)for(int k=0;k<sides;k++){const V a=at(r[i-1],k),c=at(r[i],k),d=at(r[i],k+1),e=at(r[i-1],k+1);const auto n=[&](V p,const Ring& q){return norm(V{0,(p.y-q.mid)/max(1e-3f,sq(q.y)),p.z/max(1e-3f,sq(q.z))});};
        b.smoothTri(a,c,d,n(a,r[i-1]),n(c,r[i]),n(d,r[i]));b.smoothTri(a,d,e,n(a,r[i-1]),n(d,r[i]),n(e,r[i-1]));}
}
inline V handbag(Builder& b){
    b.mat=STONE;b.id=GREEN;const auto side=[](float z){return mix(.72f,.34f,clamp((1.2f-z)/2.4f));};      // its bottom is at +z
    for(int i=0;i<8;i++)for(int k=0;k<6;k++)for(int e:{-1,1}){const float x0=-1.7f+.425f*i,x1=x0+.425f,z0=-1.2f+.4f*k,z1=z0+.4f;const auto p=[&](float x,float z){return V{x*(1+.05f*z),e*(side(z)+.06f*sinf(2.4f*x+z)),z};};
        if(e>0)b.quad(p(x0,z0),p(x0,z1),p(x1,z1),p(x1,z0));else b.quad(p(x0,z0),p(x1,z0),p(x1,z1),p(x0,z1));}
    for(int e:{-1,1})b.quad({e*1.60f,-.34f,-1.2f},{e*1.60f,.34f,-1.2f},{e*1.80f,.72f,1.2f},{e*1.80f,-.72f,1.2f});
    b.quad({-1.8f,-.72f,1.2f},{1.8f,-.72f,1.2f},{1.8f,.72f,1.2f},{-1.8f,.72f,1.2f});
    b.id=LEATHER;for(int e:{-1,1}){b.tube({{-1.62f,.36f*e,-1.2f},{-1.72f,.55f*e,0},{-1.82f,.73f*e,1.2f},{1.82f,.73f*e,1.2f},{1.72f,.55f*e,0},{1.62f,.36f*e,-1.2f},{-1.62f,.36f*e,-1.2f}},.055f,.055f,5);
        vector<V> loop;for(int i=0;i<=10;i++){const float a=PI*i/10;loop.push_back({-.62f*cosf(a),.36f*e+.10f*sinf(a)*e,-1.15f-1.05f*sinf(a)});}b.tube(loop,.085f,.085f,6);}
    b.quad({-.9f,.40f,-1.22f},{.9f,.40f,-1.22f},{.9f,-.40f,-1.22f},{-.9f,-.40f,-1.22f});
    strip(b,{{-.5f,.62f,-.5f},{0,.72f,-.62f},{.5f,.62f,-.5f}},.16f,{0,0,1});strip(b,{{0,.70f,-.6f},{-.22f,.76f,.05f}},.10f,{1,0,0});strip(b,{{0,.70f,-.6f},{.25f,.76f,0}},.10f,{1,0,0});
    return {1.8f,.72f,1.3f};
}
inline V pearl(int i){const float a=.105f*i;return{1.5f*sinf(a)*(1+.12f*sinf(3*a)),.18f*sinf(2.1f*a),1.15f*cosf(a)-.2f+.012f*i};}      // how the string lies when it tears
inline V bag(Builder& b){
    b.mat=STONE;b.id=BLUE;constexpr int N=12;const auto p=[](int i,int k,float e){const float u=i/float(N)*2-1,v=k/float(N)*2-1,full=(1-u*u*u*u)*(1-v*v*v*v);const float w=.8f+.2f*u;
        return V{2.5f*u,e*.62f*sqrtf(max(0.f,full))+.22f*sinf(2.2f*u+3*v)+.10f*sinf(5*v-2*u),1.9f*v*w+.18f*sinf(3*u)};};
    for(int i=0;i<N;i++)for(int k=0;k<N;k++)for(int e:{-1,1}){const V a=p(i,k,e),c=p(i+1,k,e),d=p(i+1,k+1,e),f=p(i,k+1,e);if(e>0)b.quad(a,f,d,c);else b.quad(a,c,d,f);}
    b.id=STRAP;strip(b,{{-2.4f,.1f,-1.2f},{-2.9f,.5f,-2.0f},{-2.3f,.9f,-2.9f},{-1.0f,1.0f,-3.3f},{.6f,.7f,-3.0f},{1.9f,.4f,-2.4f},{2.5f,.1f,-1.5f}},.13f,{.3f,1,0});
    strip(b,{{2.4f,0,1.2f},{3.1f,.2f,1.9f},{3.0f,.7f,2.8f},{3.9f,1.0f,3.3f},{4.6f,.7f,3.0f}},.13f,{0,1,.4f});strip(b,{{-1.5f,.50f,1.7f},{0,.86f,.4f},{1.6f,.55f,-1.5f}},.17f,{0,0,1});
    return {2.5f,.65f,1.9f};
}
inline void flask(Builder& b){
    b.mat=IRON;b.id=STEEL;loft(b,{{-1.35f,.01f,.01f,0},{-1.35f,.40f,.40f,0},{.62f,.40f,.40f,0},{.80f,.30f,.30f,0},{.86f,.30f,.30f,0}},20);b.id=GLASSY;loft(b,{{-1.05f,.415f,.415f,0},{.40f,.415f,.415f,0}},20);b.id=STEEL;loft(b,{{.86f,.33f,.33f,0},{1.35f,.31f,.31f,0},{1.36f,.01f,.01f,0}},20);
}
inline void bottle(Builder& b){b.mat=IRON;b.id=GLASSY;loft(b,{{-1.3f,.01f,.01f,0},{-1.3f,.36f,.36f,0},{.35f,.37f,.37f,0},{.75f,.17f,.17f,0},{1.35f,.13f,.13f,0},{1.36f,.16f,.16f,0},{1.5f,.16f,.16f,0},{1.5f,.01f,.01f,0}},18);b.id=PAPER;loft(b,{{-.85f,.378f,.378f,0},{.05f,.382f,.382f,0}},18);}
inline V shoe(Builder& b){
    b.mat=IRON;b.id=LEATHER;loft(b,{{-1.45f,.02f,.05f,-.42f},{-1.42f,.10f,.32f,-.42f},{-.7f,.11f,.36f,-.42f},{-.1f,.08f,.34f,-.40f},{.7f,.08f,.50f,-.42f},{1.25f,.08f,.40f,-.42f},{1.5f,.05f,.10f,-.42f}},16,.8f);     // the sole
    b.id=TWEED;loft(b,{{-1.40f,.10f,.20f,-.1f},{-1.36f,.42f,.30f,.02f},{-.95f,.50f,.34f,.10f}},16);loft(b,{{-.25f,.44f,.35f,.02f},{.10f,.36f,.42f,-.05f},{.6f,.27f,.48f,-.13f},{1.1f,.21f,.42f,-.18f},{1.42f,.10f,.16f,-.26f},{1.46f,.02f,.05f,-.28f}},18);
    b.id=SOCKET;b.quad({-.95f,.42f,-.30f},{-.95f,.42f,.30f},{-.2f,.34f,.30f},{-.2f,.34f,-.30f});b.id=TWEED;for(int e:{-1,1})b.quad({-.98f,-.35f,.34f*e},{-.98f,.56f,.31f*e},{-.22f,.42f,.32f*e},{-.22f,-.35f,.36f*e}),b.quad({-.98f,.56f,.31f*e},{-.98f,-.35f,.34f*e},{-.22f,-.35f,.36f*e},{-.22f,.42f,.32f*e});
    b.id=COVER;for(int i=0;i<5;i++){const float x=-.18f+.15f*i;b.tube({{x,.44f-.07f*i,-.15f},{x+.05f,.49f-.07f*i,0},{x,.44f-.07f*i,.15f}},.03f,.03f,4);}
    return {1.5f,.5f,.48f};
}
inline void spoon(Builder& b){b.mat=IRON;b.id=STEEL;loft(b,{{-.98f,.012f,.03f,.06f},{-.90f,.03f,.09f,.05f},{-.3f,.022f,.045f,.0f},{.42f,.022f,.035f,.02f},{.50f,.035f,.10f,.0f},{.70f,.07f,.20f,-.05f},{.90f,.05f,.17f,-.03f},{1.02f,.01f,.03f,.02f}},12);}
inline void fork(Builder& b){b.mat=IRON;b.id=STEEL;loft(b,{{-.98f,.012f,.03f,.05f},{-.90f,.03f,.08f,.05f},{.35f,.022f,.035f,0},{.52f,.025f,.13f,-.03f},{.66f,.02f,.13f,-.03f}},10);for(int i=-1;i<=2;i++)b.tube({{.62f,-.03f,(i-.5f)*.075f},{.85f,-.05f,(i-.5f)*.075f},{1.05f,.02f,(i-.5f)*.07f}},.022f,.012f,4);}
inline V cap(Builder& b){
    b.mat=STONE;b.id=TWEED;b.lathe({{1.12f,-.18f},{1.28f,.02f},{1.18f,.26f},{.72f,.46f},{.001f,.52f}},20);b.lathe({{.001f,-.10f},{1.05f,-.14f},{1.12f,-.18f}},20);
    vector<P> peak;for(int i=0;i<=10;i++){const float a=-1.0f+2.0f*i/10;peak.push_back({.9f*sinf(a)*1.15f,.95f*cosf(a)});}for(int i=1;i<=10;i++){const V a{peak[i-1].x,-.20f,peak[i-1].y},c{peak[i].x,-.20f,peak[i].y},d{peak[i].x*1.05f,-.34f,peak[i].y+.75f},e{peak[i-1].x*1.05f,-.34f,peak[i-1].y+.75f};b.quad(a,e,d,c);b.quad(a,c,d,e);}
    return {1.25f,.42f,1.35f};
}
inline V book(Builder& b){b.mat=STONE;b.id=STRAP;b.box(-1.05f,1.05f,.13f,.18f,-.72f,.72f,.01f);b.box(-1.05f,1.05f,-.18f,-.13f,-.72f,.72f,.01f);b.box(-1.05f,1.05f,-.18f,.18f,.68f,.73f,.01f);b.id=PAPER;b.box(-1.0f,1.0f,-.13f,.13f,-.68f,.68f,.01f);return {1.05f,.19f,.73f};}
inline V paper(Builder& b,float bend){b.mat=STONE;b.id=PAPER;constexpr int N=6;const auto p=[&](int i,int k){const float u=i/float(N)*2-1,v=k/float(N)*2-1;return V{1.45f*u,bend*(u*u+.4f*u*v)-.2f*bend,1.05f*v};};
    for(int i=0;i<N;i++)for(int k=0;k<N;k++){const V a=p(i,k),c=p(i+1,k),d=p(i+1,k+1),e=p(i,k+1);b.quad(a,e,d,c);b.quad(a,c,d,e);}
    return {1.45f,.1f+.5f*fabsf(bend),1.05f};}
// A pipe, a hat with a brim, a camera in its case on a strap, and a life vest, all from the clip as well.
inline V pipe(Builder& b){
    b.mat=STONE;b.id=BROWN;b.tube({{.60f,0,.24f},{.60f,0,.10f},{.61f,0,-.28f}},.17f,.20f,14);b.tube({{.55f,0,.12f},{.2f,0,.09f},{-.12f,0,0}},.10f,.065f,10);
    b.id=SOCKET;b.ball({.61f,0,-.20f},.165f,10);b.tube({{-.14f,0,0},{-.45f,0,-.07f},{-.84f,0,-.05f}},.058f,.04f,8);b.mat=IRON;b.id=STEEL;b.tube({{-.10f,0,.005f},{-.17f,0,-.005f}},.075f,.07f,10);
    return {.85f,.21f,.30f};
}
inline V hat(Builder& b,uint32_t felt=DARK){
    b.mat=STONE;b.id=felt;b.lathe({{1.74f,.0f},{1.70f,.06f},{1.2f,-.06f},{.98f,-.02f},{.93f,.5f},{.80f,.86f},{.52f,.90f},{.001f,.72f}},26,{0,-.45f,0});b.lathe({{.001f,-.10f},{.9f,-.10f},{1.2f,-.12f},{1.74f,.0f}},26,{0,-.45f,0});
    b.id=SOCKET;b.lathe({{1.0f,-.02f},{.965f,.30f},{.93f,.31f}},26,{0,-.45f,0});return {1.74f,.5f,1.74f};
}
inline V camera(Builder& b){
    b.mat=IRON;b.id=LEATHER;b.box(-.72f,.72f,-.34f,.30f,-.46f,.46f,.10f);b.id=SOCKET;b.tube({{0,.28f,.04f},{0,.62f,.04f}},.27f,.25f,16);b.id=STEEL;b.tube({{0,.62f,.04f},{0,.68f,.04f}},.26f,.26f,16);b.id=GLASSY;b.ball({0,.56f,.04f},.17f,12);
    b.id=LEATHER;strip(b,{{-.72f,0,-.2f},{-1.2f,.2f,-.9f},{-1.0f,.5f,-1.9f},{-.1f,.7f,-2.5f},{.9f,.5f,-2.1f},{1.3f,.1f,-1.1f},{.72f,0,-.2f}},.07f,{0,1,0});return {.75f,.5f,.5f};
}
inline V vest(Builder& b){                                              // two lobes and the collar between them
    b.mat=STONE;b.id=YELLOW;for(int e:{-1,1})Hull::cushion(b,{1.25f*e,0,.5f},{1.05f,.42f,2.1f});for(int i=0;i<=8;i++){const float a=PI*i/8;b.ball({1.25f*cosf(a),.02f,-1.5f-.95f*sinf(a)},.46f,10);}
    b.id=PALE;strip(b,{{-2.2f,.2f,.9f},{-1.2f,.48f,1.0f},{0,.30f,1.0f},{1.2f,.48f,1.0f},{2.3f,.2f,.8f},{3.0f,0,1.6f},{3.6f,-.1f,1.5f}},.12f,{0,0,1});return {2.3f,.45f,2.6f};
}
}}
