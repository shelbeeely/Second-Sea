#pragma once
#include "luggage.h"
// One of the four JT3D of a 707 with its pylon, and the piece of the wing it was on. x goes from its nose to its tail; it is
// 3.7 m long and 1.4 m through. In decimetres.
namespace Crash {namespace Engine {
constexpr float FRONT=-17,BACK=19.5f,REAR=7.5f,UNDER=11.5f;           // where the rear mount is, and how far the middle of it is under the wing
inline void shape(Builder& b){
    using Luggage::loft;b.mat=PLATE;b.id=PALE;
    loft(b,{{-11.4f,5.75f,5.75f,0},{-14.6f,5.55f,5.55f,0},{-16.6f,5.85f,5.85f,0},{-17,6.25f,6.25f,0},{-16.7f,6.65f,6.65f,0},{-14.5f,7.0f,7.0f,0},{-9,7.1f,7.1f,0},{-5,6.75f,6.75f,0},{-5,5.7f,5.7f,0},{1,5.6f,5.6f,0},{8,4.8f,4.8f,0},{14,3.7f,3.7f,0},{17,3.25f,3.25f,0},{17,2.95f,2.95f,0},{13,3.1f,3.1f,0}},40);
    loft(b,{{13,2.3f,2.3f,0},{16,1.9f,1.9f,0},{19.5f,.1f,.1f,0}},20);
    b.mat=IRON;b.id=0;                                                 // the laps of the cowling, and the hinges and latches along it.
    for(const P q:{P{-13.2f,7.06f},P{-9,7.12f},P{-5.1f,6.80f},P{1,5.65f},P{8,4.85f},P{13.9f,3.75f}}){vector<V> ring;for(int i=0;i<=40;i++)ring.push_back({q.x,q.y*cosf(i*TAU/40),q.y*sinf(i*TAU/40)});b.tube(ring,.09f,.09f,4);}
    for(float a:{2.2f,4.1f,PI})b.tube({{-13,7.12f*cosf(a),7.12f*sinf(a)},{-9,7.2f*cosf(a),7.2f*sinf(a)},{-5.2f,6.85f*cosf(a),6.85f*sinf(a)}},.12f,.12f,4);
    for(int i=0;i<5;i++)b.box(-4+2.3f*i,-3+2.3f*i,-5.95f+.12f*i,-5.5f+.12f*i,-.5f,.5f,.05f);
    // One half of the cowling behind the fan is off. Its pipes lie bare, and some hang loose.
    for(int i=0;i<7;i++){const float a=1.95f+.19f*i;vector<V> pipe;for(int k=0;k<=10;k++){const float x=-4.4f+1.55f*k,r=6.0f-.16f*max(0.f,x)-.3f*(k>8)+.25f*sinf(1.1f*k+2*i);pipe.push_back({x,r*cosf(a+.05f*sinf(k+i)),r*sinf(a+.05f*sinf(k+i))});}b.tube(pipe,.20f+.05f*(i%3),.18f,6);}
    for(int i=0;i<4;i++){const float z=2.2f-1.3f*i;b.tube({{3+1.3f*i,5.0f,z*.6f},{4.2f+1.3f*i,7.1f,z},{6.8f+1.2f*i,8.2f-.3f*i,z*1.3f},{10.5f+i,7.6f-.5f*i,z*1.7f}},.38f,.30f,7);}
    // What is left of the pylon: two spars, and the skin torn between them.
    b.tube({{-7,6.6f,0},{-5.5f,9.2f,.2f},{-2.5f,11.6f,1.1f}},.55f,.40f,6);b.tube({{REAR-3,5.0f,0},{REAR,9.0f,0},{REAR+1.4f,10.6f,-.5f}},.60f,.45f,6);
    b.mat=PLATE;for(int e:{-1,1}){const vector<P> skin{{-7,6.5f},{5,5.0f},{REAR,8.6f},{4.6f,8.1f},{3.4f,10.0f},{.6f,8.8f},{-1.4f,10.9f},{-4.4f,9.0f}};for(size_t i=2;i<skin.size();i++)b.tri({skin[0].x,skin[0].y,.5f*e},{skin[i-1].x,skin[i-1].y,(.5f+.12f*(i%2))*e},{skin[i].x,skin[i].y,(.5f+.25f*(i%3))*e});}
    b.mat=IRON;for(int i=0;i<6;i++)b.tube({{-4+1.6f*i,8.4f,.3f*(i%3-1)},{-4.6f+1.9f*i,10.3f,.5f*(i%3-1)},{-3.6f+2.1f*i+(i%2),11.6f-.4f*(i%3),1.3f*(i%3-1)}},.10f,.07f,4);
}
// The fan turns by itself as the water runs through it.
inline void fan(Builder& b,float a){
    b.mat=IRON;Luggage::loft(b,{{-14.2f,.05f,.05f,0},{-13.8f,.9f,.9f,0},{-12.6f,1.7f,1.7f,0},{-11.6f,1.9f,1.9f,0}},18);
    b.mat=DOOR;Luggage::loft(b,{{-11.2f,.05f,.05f,0},{-11.2f,5.75f,5.75f,0}},24);b.mat=IRON;
    for(int i=0;i<30;i++){const float q=a+i*TAU/30;V was[2];for(int k=0;k<=4;k++){const float r=mix(1.8f,5.6f,k/4.f),turn=mix(.45f,1.05f,k/4.f),w=.52f;const V out{0,cosf(q),sinf(q)},side{0,-sinf(q),cosf(q)};
        const V p=out*r+V{-12.1f,0,0},h=V{cosf(turn),0,0}*w+side*(sinf(turn)*w);if(k)b.quad(was[0],p-h,p+h,was[1]);was[0]=p-h;was[1]=p+h;}}
}
// The wing over it: skin, two spars and the ribs between them, torn all round. y=0 is its underside.
constexpr V WING{25,1.6f,13};                                          // half its size
inline void wing(Builder& b){
    b.mat=PLATE;RNG r{707};constexpr int NX=12,NZ=8;const auto p=[&](int i,int k,float y){const uint32_t id=hash32(i*31+k*7+5);const bool rim=i==0||k==0||i==NX||k==NZ;return V{(i/float(NX)*2-1)*WING.x+(rim?5*(rnd(id)-.5f):0),y+(rim?1.1f*(rnd(id+1)-.5f):0),(k/float(NZ)*2-1)*WING.z+(rim?4*(rnd(id+2)-.5f):0)};};
    const auto is=[&](int i,int k){return i>=0&&k>=0&&i<NX&&k<NZ&&!((i==0||k==0||i==NX-1||k==NZ-1)&&rnd(hash32(i*13+k*57))<.38f);};
    for(int i=0;i<NX;i++)for(int k=0;k<NZ;k++)if(is(i,k)){b.quad(p(i,k,0),p(i+1,k,0),p(i+1,k+1,0),p(i,k+1,0));if(rnd(hash32(i*17+k*41))<.8f)b.quad(p(i,k,3.2f),p(i,k+1,3.2f),p(i+1,k+1,3.2f),p(i+1,k,3.2f));}
    b.mat=IRON;for(int k=2;k<NZ;k+=2)b.box(-WING.x+4,WING.x-3,-.10f,.02f,(k/float(NZ)*2-1)*WING.z-.14f,(k/float(NZ)*2-1)*WING.z+.14f,.01f);      // the laps of the skin
    for(int i=0;i<9;i++){const float x=-22+5.4f*i;b.tube({{x,1.5f,WING.z-1},{x+r(-1,1),.6f,WING.z+r(1,4)},{x+r(-2,2),r(-2,1),WING.z+r(3,8)}},.22f,.08f,4);}
    for(float z:{-7.f,6.f})b.box(-WING.x-3,WING.x+1,0,3.2f,z-.35f,z+.35f,.05f);
    for(int i=0;i<=NX;i+=2){const float x=(i/float(NX)*2-1)*WING.x;b.box(x-.25f,x+.25f,.1f,3.1f,-WING.z+2+r(0,4),WING.z-1-r(0,5),.03f);}
    for(float x:{-6.5f,REAR})b.tube({{x,.2f,0},{x+.4f,-1.6f,.2f},{x+1.1f,-2.6f,-.5f}},.6f,.35f,6);
}
}}
