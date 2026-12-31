#pragma once
#include "luggage.h"
// One of the four Pratt & Whitney JT3D of a 707 with its pylon, and the piece of the wing it was on. It is a JT3C, the slim
// tube behind, with a fan of two stages before it (3.5 m long and 1.37 m wide without its cowling: EP 0761947). The cowl of the
// fan is short, and the air of the fan leaves by the step behind it. x goes from nose to tail. In decimetres.
namespace Crash {namespace Engine {
constexpr float FRONT=-17,BACK=19.5f,REAR=7.5f,UNDER=11.5f;           // where the rear mount is, and how far the middle of it is under the wing
inline void shape(Builder& b){
    using Luggage::loft;b.mat=PLATE;b.id=PALE;
    b.id=POLISH;loft(b,{{-14.6f,6.15f,6.15f,0},{-15.8f,6.26f,6.26f,0},{-16.6f,6.45f,6.45f,0},{-16.93f,6.67f,6.67f,0},{-17,6.9f,6.9f,0},{-16.93f,7.12f,7.12f,0},{-16.7f,7.32f,7.32f,0},{-15.8f,7.56f,7.56f,0},{-14.5f,7.72f,7.72f,0}},56);     // its bare lip
    b.id=PALE;loft(b,{{-9.4f,6.4f,6.4f,0},{-12.8f,6.4f,6.4f,0},{-14.6f,6.15f,6.15f,0}},48);loft(b,{{-14.5f,7.72f,7.72f,0},{-10,7.9f,7.9f,0},{-7,7.7f,7.7f,0},{-5,7.3f,7.3f,0},{-5,5.7f,5.7f,0},{1,5.6f,5.6f,0},{8,4.8f,4.8f,0},{14,3.7f,3.7f,0},{17,3.25f,3.25f,0},{17,2.95f,2.95f,0},{13,3.1f,3.1f,0}},40);
    loft(b,{{13,2.3f,2.3f,0},{16,1.9f,1.9f,0},{19.5f,.1f,.1f,0}},20);
    b.mat=IRON;b.id=0;                                                 // the laps of the cowling, and the hinges and latches along it.
    for(const P q:{P{-14.5f,7.75f},P{-12.2f,7.85f},P{-9,7.89f},P{-5.1f,7.36f},P{1,5.65f},P{8,4.85f},P{13.9f,3.75f}}){vector<V> ring;for(int i=0;i<=40;i++)ring.push_back({q.x,q.y*cosf(i*TAU/40),q.y*sinf(i*TAU/40)});b.tube(ring,.09f,.09f,4);}
    for(float a:{2.2f,4.1f,PI})b.tube({{-12.2f,7.88f*cosf(a),7.88f*sinf(a)},{-9,7.95f*cosf(a),7.95f*sinf(a)},{-5.2f,7.4f*cosf(a),7.4f*sinf(a)}},.12f,.12f,4);
    for(int i=0;i<16;i++){const float a=i*TAU/16;b.tube({{-14.4f,7.75f*cosf(a),7.75f*sinf(a)},{-12.2f,7.86f*cosf(a),7.86f*sinf(a)}},.09f,.09f,4);}      // the doors that let it breathe at take-off
    // The vanes before the fan stand still, and hold the bullet in the middle.
    b.id=POLISH;loft(b,{{-15.1f,.05f,.05f,0},{-15.0f,.55f,.55f,0},{-14.7f,1.05f,1.05f,0},{-14.1f,1.55f,1.55f,0},{-13.2f,1.9f,1.9f,0},{-12.7f,1.95f,1.95f,0}},28);
    for(int i=0;i<23;i++){const V out{0,cosf(i*TAU/23),sinf(i*TAU/23)},side=cross(V{1,0,0},out);const auto at=[&](float x,float r,float s){return out*r+side*s+V{x,0,0};};
        for(int e:{-1,1}){b.quad(at(-14.05f,1.5f,0),at(-14.05f,6.25f,0),at(-13.6f,6.3f,.11f*e),at(-13.6f,1.75f,.11f*e));b.quad(at(-13.6f,1.75f,.11f*e),at(-13.6f,6.3f,.11f*e),at(-12.75f,6.4f,.02f*e),at(-12.75f,1.95f,.02f*e));}}
    b.id=0;
    for(int i=0;i<5;i++)b.box(-4+2.3f*i,-3+2.3f*i,-5.95f+.12f*i,-5.5f+.12f*i,-.5f,.5f,.05f);
    // One half of the cowling behind the fan is off. Its pipes lie bare, and some hang loose.
    for(int i=0;i<7;i++){const float a=1.95f+.19f*i;vector<V> pipe;for(int k=0;k<=10;k++){const float x=-4.4f+1.55f*k,r=6.0f-.16f*max(0.f,x)-.3f*(k>8)+.25f*sinf(1.1f*k+2*i);pipe.push_back({x,r*cosf(a+.05f*sinf(k+i)),r*sinf(a+.05f*sinf(k+i))});}b.tube(pipe,.20f+.05f*(i%3),.18f,6);}
    for(int i=0;i<4;i++){const float z=2.2f-1.3f*i;b.tube({{3+1.3f*i,5.0f,z*.6f},{4.2f+1.3f*i,7.1f,z},{6.8f+1.2f*i,8.2f-.3f*i,z*1.3f},{10.5f+i,7.6f-.5f*i,z*1.7f}},.38f,.30f,7);}
    // What is left of the pylon: two spars, and the skin torn between them.
    b.tube({{-7,7.5f,0},{-5.5f,9.4f,.2f},{-2.5f,11.6f,1.1f}},.55f,.40f,6);b.tube({{REAR-3,5.0f,0},{REAR,9.0f,0},{REAR+1.4f,10.6f,-.5f}},.60f,.45f,6);
    b.mat=PLATE;for(int e:{-1,1}){const vector<P> skin{{-7,7.4f},{5,5.0f},{REAR,8.6f},{4.6f,8.1f},{3.4f,10.0f},{.6f,8.8f},{-1.4f,10.9f},{-4.4f,9.0f}};for(size_t i=2;i<skin.size();i++)b.tri({skin[0].x,skin[0].y,.5f*e},{skin[i-1].x,skin[i-1].y,(.5f+.12f*(i%2))*e},{skin[i].x,skin[i].y,(.5f+.25f*(i%3))*e});}
    b.mat=IRON;for(int i=0;i<6;i++)b.tube({{-4+1.6f*i,8.4f,.3f*(i%3-1)},{-4.6f+1.9f*i,10.3f,.5f*(i%3-1)},{-3.6f+2.1f*i+(i%2),11.6f-.4f*(i%3),1.3f*(i%3-1)}},.10f,.07f,4);
}
// Behind them both stages of the fan, 35 blades and 32, turn by themselves as the water runs through.
inline void fan(Builder& b,float a){
    b.id=0;b.mat=DOOR;Luggage::loft(b,{{-9.5f,.05f,.05f,0},{-9.5f,6.4f,6.4f,0}},24);b.mat=IRON;b.id=POLISH;Luggage::loft(b,{{-12.7f,1.95f,1.95f,0},{-9.6f,2.7f,2.7f,0}},24);
    for(int stage=0;stage<2;stage++)for(int n=stage?32:35,i=0;i<n;i++){const float q=a+i*TAU/n;V was[2];for(int k=0;k<=4;k++){const float r=mix(stage?2.3f:1.9f,6.3f,k/4.f),turn=mix(.45f,1.05f,k/4.f),w=.50f;const V out{0,cosf(q),sinf(q)},side{0,-sinf(q),cosf(q)};
        const V p=out*r+V{stage?-10.3f:-11.9f,0,0},h=V{cosf(turn),0,0}*w+side*(sinf(turn)*w);if(k)b.quad(was[0],p-h,p+h,was[1]);was[0]=p-h;was[1]=p+h;}}
}
// The wing over it: skin, two spars and the ribs between them, torn all round. y=0 is its underside.
constexpr V WING{13,1.6f,7.5f};                                          // half its size
inline void wing(Builder& b){
    b.mat=PLATE;RNG r{707};constexpr int NX=8,NZ=6;const auto p=[&](int i,int k,float y){const uint32_t id=hash32(i*31+k*7+5);const bool rim=i==0||k==0||i==NX||k==NZ;return V{(i/float(NX)*2-1)*WING.x+(rim?3.6f*(rnd(id)-.5f):0),y+(rim?1.1f*(rnd(id+1)-.5f):0),(k/float(NZ)*2-1)*WING.z+(rim?3*(rnd(id+2)-.5f):0)};};
    const auto is=[&](int i,int k){return i>=0&&k>=0&&i<NX&&k<NZ&&!((i==0||k==0||i==NX-1||k==NZ-1)&&rnd(hash32(i*13+k*57))<.38f);};
    for(int i=0;i<NX;i++)for(int k=0;k<NZ;k++)if(is(i,k)){b.quad(p(i,k,0),p(i+1,k,0),p(i+1,k+1,0),p(i,k+1,0));if(rnd(hash32(i*17+k*41))<.8f)b.quad(p(i,k,3.2f),p(i,k+1,3.2f),p(i+1,k+1,3.2f),p(i+1,k,3.2f));}
    b.mat=IRON;for(int k=2;k<NZ;k+=2)b.box(-WING.x+3,WING.x-2.5f,-.10f,.02f,(k/float(NZ)*2-1)*WING.z-.14f,(k/float(NZ)*2-1)*WING.z+.14f,.01f);      // the laps of the skin
    for(int i=0;i<9;i++){const float x=-WING.x+2+(2*WING.x-4)*i/8;b.tube({{x,1.5f,WING.z-1},{x+r(-1,1),.6f,WING.z+r(1,4)},{x+r(-2,2),r(-2,1),WING.z+r(3,8)}},.22f,.08f,4);}
    for(float z:{-4.5f,4.f})b.box(-WING.x-3,WING.x+2,0,3.2f,z-.35f,z+.35f,.05f);
    for(int i=0;i<=NX;i+=2){const float x=(i/float(NX)*2-1)*WING.x;b.box(x-.25f,x+.25f,.1f,3.1f,-WING.z+1+r(0,2),WING.z-1-r(0,3),.03f);}
    for(float x:{-6.5f,REAR})b.tube({{x,.2f,0},{x+.4f,-1.6f,.2f},{x+1.1f,-2.6f,-.5f}},.6f,.35f,6);
}
}}
