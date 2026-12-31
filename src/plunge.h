#pragma once
#include "dive.h"
#include "jack.h"
#include "slick.h"
// The beginning, after the trailer of the rebuilt BioShock (the owner, 2026-12-30). Jack is in the cabin of DF-0301, or in
// the piece of it that is left: torn open in front, full of water, its open end up at the burning surface. It slides away
// down round him, he turns over before the fire, and then the city is under him and he goes up.
// He is in one place for all three films, in one pose. In decimetres from the still surface over him: x to the right, y up
// and -z ahead, as the lens at the water line looks.
namespace Crash {
constexpr float YAW=-.197f;                                            // which way that is, in the lighthouse's own frame
constexpr P AT{183.0f,2549.8f};                                        // and where. That lens is 19 metres from him
constexpr V SPLIT{-57,-3.3f,190};
inline V wayOut(V d){const V r=Slick::right(YAW),f=Slick::ahead(YAW);return{r.x*d.x-f.x*d.z,d.y,r.z*d.x-f.z*d.z};}
inline V placed(V p){const V w=wayOut(p);return{AT.x+w.x,SEA+p.y,AT.y+w.z};}
inline V wayIn(V d){const V r=Slick::right(YAW),f=Slick::ahead(YAW);return{dot(d,r),d.y,-dot(d,f)};}
inline V within(V w){return wayIn({w.x-AT.x,w.y-SEA,w.z-AT.y});}

// A smooth way through some values: {seconds, value}.
template<size_t N> float keyed(const P(&k)[N],float t){
    if(t<=k[0].x)return k[0].y;
    if(t>=k[N-1].x)return k[N-1].y;
    size_t i=0;while(t>=k[i+1].x)i++;
    const auto slope=[&](size_t n){if(n==0||n==N-1)return 0.f;const float a=(k[n].y-k[n-1].y)/(k[n].x-k[n-1].x),b=(k[n+1].y-k[n].y)/(k[n+1].x-k[n].x);return a*b<=0?0.f:2*a*b/(a+b);};
    const float h=k[i+1].x-k[i].x,u=(t-k[i].x)/h,v=1-u;return v*v*((1+2*u)*k[i].y+u*h*slope(i))+u*u*((1+2*v)*k[i+1].y-v*h*slope(i+1));
}
// A lens. To the left and up count as more.
struct Sight {
    V eye,right,up,ahead;
    Sight(V at,float yaw,float pitch,float roll):eye(at){
        ahead={-sinf(yaw)*cosf(pitch),sinf(pitch),-cosf(yaw)*cosf(pitch)};const V r{cosf(yaw),0,-sinf(yaw)},u=cross(r,ahead);
        right=r*cosf(roll)+u*sinf(roll);up=u*cosf(roll)-r*sinf(roll);
    }
    Sight(V at,V to,V over):eye(at){ahead=norm(to);right=norm(cross(ahead,over));up=cross(right,ahead);}
    V out(V q)const{return right*q.x+up*q.y-ahead*q.z;}               // from the lens's own axes
};

// The cabin: where the middle of its torn end is, which way it points and which way is up in it.
constexpr float TILT=.56f,HEAD=-.34f;                                  // it leans back by 32 degrees and points a little to the right
constexpr float SEATED=5.8f,BEFORE=48;                                 // he floats over the backs of the seats, so far from that end
constexpr V HANGS{0,-42,0};
struct Section {V at,x,y,z;V out(V q)const{return at+x*q.x+y*q.y+z*q.z;}V in(V p)const{const V d=p-at;return{dot(d,x),dot(d,y),dot(d,z)};}};
inline float slid(float t){t=max(0.f,t);return 3*t+38*(t-(1-expf(-.75f*t))/.75f);}       // the water lets it go no faster than 4.1 m/s
inline Section slides(float t){
    const float lean=TILT+.05f*ss(2,5,t),turn=HEAD+.012f*sinf(1.7f*t);const Sight s({},turn,lean,.05f*sinf(1.1f*t)+.25f*ss(2.2f,6,t)),was({},HEAD,TILT,0);
    return {HANGS+was.ahead*(BEFORE-slid(t))-was.up*SEATED,s.ahead,s.up,s.right};
}
// Then the opening is over, but the cabin and the ten people in it are still there. It stops sliding, levels out and glides
// down to Rapture, rocking as a sheet of paper does in air, and comes to rest on the sand before the city, 74 metres down,
// its open end towards the towers. {second of the film, value}, in the city's own frame.
constexpr float LEVELS=6.2f,LANDS=52;
inline Section glides(float t){
    static constexpr P EAST[]={{6,-458},{11,-520},{17,-505},{26,-420},{36,-300},{45,-185},{LANDS,-128}},HIGH[]={{6,675},{11,572},{17,480},{26,350},{36,205},{45,84},{LANDS-1,7},{LANDS+.7f,4.5f},{LANDS+2,5}},
        SOUTH[]={{6,1755},{11,1868},{17,1840},{26,1615},{36,1300},{45,1035},{LANDS,930}};
    static constexpr P TURN[]={{6,.55f},{13,.40f},{20,.66f},{28,.30f},{37,.50f},{45,.20f},{LANDS,.13f}},PITCH[]={{6,.60f},{11,.42f},{17,-.13f},{24,.20f},{32,-.16f},{40,.17f},{47,-.02f},{LANDS,.11f},{LANDS+1.5f,.09f}},
        ROLL[]={{6,.37f},{12,.10f},{19,-.20f},{27,.16f},{35,-.13f},{43,.08f},{LANDS,-.16f}};
    const float h=keyed(TURN,t),p=keyed(PITCH,t),r=keyed(ROLL,t);
    const V x{sinf(h)*cosf(p),sinf(p),-cosf(h)*cosf(p)},side{cosf(h),0,sinf(h)},over=cross(side,x),up=over*cosf(r)+side*sinf(r);
    const V at=V{keyed(EAST,t),keyed(HIGH,t),keyed(SOUTH,t)}-Dive::CITY;const V a=wayIn(x),b=wayIn(up);return {within(at),a,b,cross(a,b)};
}
inline Section section(float t){
    if(t<=LEVELS)return slides(t);
    if(t>=LEVELS+5)return glides(t);
    const Section a=slides(t),b=glides(t);const float u=ss(LEVELS,LEVELS+5,t);const V x=norm(mix(a.x,b.x,u)),z=norm(cross(x,mix(a.y,b.y,u)));
    return {mix(a.at,b.at,u),x,cross(z,x),z};
}
// The same in the city's frame.
inline Section moored(float t){const Section s=section(t);return {placed(s.at)+Dive::CITY,wayOut(s.x),wayOut(s.y),wayOut(s.z)};}

// He bends his neck to see what is before him, along his own body.
constexpr Jack::Look BELOW{{0,-.9925f,.122f},.85f};
inline Jack::Rig::Eyes sees(float t){return Jack::gaze(Jack::rig(),Jack::Motion::Recovery,t,BELOW,.80f);}
// Through his eyes. He looks up the cabin at the fire, then turns over and looks down, and swims up. Then his head is out.
inline Sight eyes(float t){
    constexpr P PITCH[]={{0,.50f},{1.1f,.58f},{2.1f,.66f},{2.8f,.70f},{4.05f,-.27f},{5,-.30f},{6,-.25f}};
    constexpr P TURN[]={{0,-.40f},{1.0f,-.28f},{2.1f,-.38f},{2.8f,-.36f},{4.05f,.17f},{6,.12f}};
    constexpr P ROLL[]={{0,.30f},{1.1f,.06f},{2.1f,-.12f},{2.8f,-.30f},{4.05f,.10f},{6,-.03f}};
    const Sight cabin({},HEAD,TILT,0);
    const V at=HANGS+cabin.ahead*(6*ss(0,2.4f,t))-cabin.right*(.55f*(1-ss(0,.7f,t)))+V{-4*ss(2.2f,4.8f,t)+.5f*sinf(1.3f*t),.6f*sinf(1.9f*t)+33*ss(3.2f,6.3f,t)+14*ss(6.3f,7.8f,t),-16*ss(2.4f,6,t)};
    return Sight(at,keyed(TURN,t),keyed(PITCH,t),keyed(ROLL,t));
}
// His body, which hangs on them. Every film draws this one.
inline void body(Builder& b,float t){const Sight l=eyes(t);Jack::behind(b,sees(t));for(V* v:{&b.X,&b.Y,&b.Z,&b.O})*v=l.out(*v);b.O+=l.eye;}
// The lens behind him: in the cabin over the seats, then lower than he is, so that he is dark before the fire, then over the city.
inline Sight after(float t){
    constexpr P PITCH[]={{0,.52f},{1.8f,.58f},{2.7f,.80f},{3.1f,.66f},{4.2f,-.26f},{6,-.20f}};
    constexpr P TURN[]={{0,-.31f},{1.8f,-.36f},{2.8f,-.34f},{4.2f,.14f},{6,.135f}};
    constexpr P ROLL[]={{0,-.22f},{1.5f,.08f},{2.8f,.50f},{4.2f,-.06f},{6,0}};
    const Sight c({},HEAD,TILT,0),me=eyes(t);
    const V in=me.eye-c.ahead*26+c.up*1.5f,low=me.eye+V{-3,-17,18},over=me.eye+V{-4,min(5.f,-6.5f-me.eye.y),44};
    const V at=mix(mix(in,low,ss(2.1f,2.95f,t)),over+V{0,.4f*sinf(.9f*t),0},ss(2.95f,4.3f,t));
    return Sight(at,keyed(TURN,t),keyed(PITCH,t),keyed(ROLL,t));
}
}
