#pragma once
#include "model.h"
// The skin of the bathysphere, the same in the shaft and before the city: plates of bronze, lapped and riveted, that have been
// under water for years. `q` is measured from the middle of the craft, and `see` is what one sample covers there.
namespace Shell {
constexpr float R=World::HULL;
struct At {float seam,rivet,high;};
inline At at(V q,float see){
    constexpr float EDGE[]={0,.46f,.88f,1.30f};constexpr int MANY[]={9,7,4};      // three courses above the flange and three below
    const float l=sqrtf(dot(q,q)),lat=asinf(clamp(q.y/l,-1.f,1.f)),lon=atan2f(q.x,q.z),a=min(abs(lat),1.29f);const int k=a<EDGE[1]?0:a<EDGE[2]?1:2;
    const float round=TAU*R*cosf(a),u=(lon/TAU+.5f)*MANY[k]+.5f*(k&1)+(lat<0?.25f:0.f),du=(.5f-abs(fract(u)-.5f))*round/MANY[k];
    const float below=k?(a-EDGE[k])*R:99,above=(EDGE[k+1]-a)*R,dv=min(below,above);
    At s;s.seam=min(du,dv);
    // One row of rivets on either side of every seam.
    const bool up=du<dv;const float around=TAU*R*cosf(below<above?EDGE[k]:EDGE[k+1]),count=floorf(around/2.1f);
    const float w=up?(fract(a*R/2.1f)-.5f)*2.1f:(fract((lon/TAU+.5f)*count)-.5f)*2.1f,r=(w*w+sq(s.seam-1.15f))/sq(.44f);
    const float fine=ss(.45f,.12f,see);
    s.rivet=r<1?sqrtf(1-r)*fine:0;
    // The upper plate lies over the lower one, and the edge that is caulked stands open a little.
    s.high=fine*(.26f*s.rivet-.20f*expf(-sq(s.seam/.17f))+.09f*ss(2.3f,2.1f,s.seam))+.30f*noise3(q*.16f)+.045f*ss(1.2f,.3f,see)*noise3(q*.95f)+.012f*fine*noise3(q*4.1f);
    return s;
}
inline V out(V q,float see){
    const float e=max(.05f,.6f*see);const V n=norm(q),x=norm(cross(abs(n.y)<.95f?V{0,1,0}:V{1,0,0},n)),y=cross(n,x);
    const float h=at(q,see).high;
    return norm(n-x*((at(q+x*e,see).high-h)/e)-y*((at(q+y*e,see).high-h)/e));
}
// Its colour, and how far it is still bare metal.
inline V colour(V q,float see,float& bare){
    const At s=at(q,see);const float lon=atan2f(q.x,q.z)*R;
    const float age=fbm3(q*.11f+V{5,2,8},4),fine=fbm3(q*1.1f,3),run=fbm3(V{lon*.75f,q.y*.055f,3},3),spot=fbm3(q*2.6f+V{1,7,2},3);
    const float green=clamp(ss(-.16f,.34f,age+.55f*run+.25f*fine)+.35f*ss(1.6f,.2f,s.seam));
    V c=mix(V{.200f,.122f,.062f}*(1+.7f*fine),mix(V{.052f,.125f,.110f},V{.155f,.300f,.265f},ss(-.15f,.35f,run+.6f*spot)),green);
    c=mix(c,V{.058f,.040f,.026f},.65f*ss(.10f,.42f,run-.5f*age)*ss(5.f,1.f,s.seam));       // what has run down from the seams
    c=mix(c,V{.40f,.42f,.36f},.55f*ss(.26f,.42f,spot+.25f*age)*ss(-6.f,14.f,q.y));           // lime, above all on top
    c=c*(1-.62f*expf(-sq(s.seam/.20f)))*(1-.30f*ss(1.f,.55f,abs(s.seam-1.15f)/.8f)*(s.rivet<=0))*(1+.55f*s.rivet);
    bare=.62f*(1-green)+.30f*s.rivet;
    return c;
}
}
