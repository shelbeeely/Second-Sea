#include "pipeline.h"
namespace city {inline float length(V a){return sqrtf(dot(a,a));}}      // from director/world.hpp
#include "../director/cabin.hpp"
#include <cassert>
// Jack in the bathysphere: he stands on what is there, is in nothing that is there, has the lever in his hand, and his eyes
// come to rest where the ride is seen from. All in metres.
using namespace city;
int main(){
    setvbuf(stdout,nullptr,_IOLBF,0);
    auto sill=[](float t){return mix(.12f,Room::SILL,ss(5.1f,6.2f,t));};                      // as in boarding.hpp
    auto room=[&](V p,float t){
        auto s=Room::cabin(p,sill(t),true,Room::lever(t));
        if(t<4.4f){const auto d=Room::dock(p);if(d.d<s.d)s=d;}                                 // it stays behind when the craft goes down
        return s.d;
    };
    const auto& rig=Jack::rig();
    // Which points are boots, by the bones that move them, and which the right hand, which is meant to touch.
    vector<int> boot[2];vector<char> hand(rig.count,0);
    for(unsigned i=0;i<rig.count;i++){
        const int j=rig.vertices[i].joint[0];
        if(j==5||j==6)boot[0].push_back(i);else if(j==9||j==10)boot[1].push_back(i);
        hand[i]=j>=46&&j<=66;
    }
    assert(boot[0].size()>50&&boot[1].size()>50);
    float worst=0,floating=0,slid=0,far=0,quick=0;V last{};vector<V> was;
    for(float t=0;t<13.6f;t+=1/48.f){
        auto p=rig.positions(Jack::Motion::Board,t);vector<float> gap(rig.count);
        #pragma omp parallel for schedule(static,64)
        for(unsigned i=0;i<rig.count;i++){p[i]=p[i]*.1f+Room::MIDDLE;gap[i]=room(p[i],t);}
        for(unsigned i=0;i<rig.count;i++){
            if(hand[i]&&t>2.7f&&t<3.9f)continue;
            if(const float d=gap[i];-d>worst){worst=-d;printf("  %.2f s: %.1f cm into it at %.2f %.2f %.2f\n",t,-100*d,p[i].x,p[i].y,p[i].z);}
        }
        // One boot or the other always bears him, and one that bears him stays where it is.
        float low=1,still=9;
        for(auto& b:boot){float near=1;V d{};for(int i:b)if(gap[i]<near){near=gap[i];if(was.size())d=p[i]-was[i];}
            low=min(low,near);if(near<.02f)still=min(still,sqrtf(d.x*d.x+d.z*d.z)*48);}
        if(still<9&&still>slid){slid=still;printf("  %.2f s: the boot that bears him slides at %.2f m/s\n",t,still);}
        if(low>floating){floating=low;printf("  %.2f s: %.1f cm over the ground\n",t,100*low);}
        const auto e=Room::eyes(t);
        if(t>0)quick=max(quick,length(e.at-last)*48);
        last=e.at;
        if(t>7.6f&&t<9.5f){far=max(far,length(e.at-Room::EYE));assert(e.ahead.z<-.9999f&&fabsf(e.right.y)<.004f);}
        assert(room(e.at,t)>.08f);                                                              // and his head is out of the lintel
        was=p;
    }
    printf("At most %.1f cm in the walls, %.1f cm off the ground, a boot that bears him slides at %.2f m/s; his eyes move at up to %.2f m/s and rest %.1f mm from their place\n",100*worst,100*floating,slid,quick,1000*far);
    // His palm round the knob while he pulls it.
    for(float t:{3.1f,3.3f,3.5f}){
        const auto p=rig.positions(Jack::Motion::Board,t);const float a=Room::lever(t);const V knob{.12f,1.15f+.493f*cosf(a),3.25f-.493f*sinf(a)};
        float near=1;int round=0;for(unsigned i=0;i<rig.count;i++)if(hand[i]){const float d=length(p[i]*.1f+Room::MIDDLE-knob)-.035f;near=min(near,d);round+=d<.03f;}
        printf("%.1f s: the hand is %.1f cm from the knob, %d points of it within 3 cm\n",t,100*near,round);
        assert(near<.01f&&near>-.03f&&round>40);
    }
    // What he sees when he looks down: his boots at the sill, his shadow before the window, and his hands and knees.
    for(auto [t,skin,cloth]:{std::array<float,3>{.95f,0,.01f},{11.f,.03f,.05f}}){
        const auto e=Room::eyes(t);const auto me=Room::jack(t,Jack::View::Own);int flesh=0,suit=0;
        for(int y=0;y<68;y++)for(int x=0;x<160;x++){
            const V d=norm(e.ahead+e.right*((x-79.5f)/34*Room::LENS)+e.up*((33.5f-y)/34*Room::LENS));::Hit h;
            if(me.cast<false>(e.at,d,h)&&h.t<Room::march([&](V p){return Room::cabin(p,sill(t),true,.1f);},e.at,d,6).t)(me.skin[h.tri].mat==SKIN?flesh:suit)++;
        }
        printf("%.1f s: %.1f%% of the picture are his hands, %.1f%% his clothes and boots\n",t,flesh/108.8f,suit/108.8f);
        assert(flesh>=skin*10880&&suit>=cloth*10880);
    }
    const auto e=Room::eyes(5.05f);const auto whole=Room::jack(5.05f,Jack::View::Body);const V lamp{0,2.55f,1.9f};int dark=0,all=0;
    for(int y=0;y<68;y++)for(int x=0;x<160;x++){
        const V d=norm(e.ahead+e.right*((x-79.5f)/34*Room::LENS)+e.up*((33.5f-y)/34*Room::LENS));if(d.y>-.1f)continue;
        const V p=e.at-d*(e.at.y/d.y);if(p.z<.45f||fabsf(p.x)>.9f)continue;
        const V l=lamp-p;all++;dark+=Room::past(whole,p,{0,1,0},norm(l),length(l),.02f)<.5f;
    }
    printf("5.0 s: his shadow is on %d of the %d points of the floor he sees\n",dark,all);
    assert(dark>all/12);
    assert(worst<.035f&&floating<.03f&&slid<.3f&&quick<2.6f&&far<.002f);
}
