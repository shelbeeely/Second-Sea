#pragma once
#include "animals.hpp"

namespace city {
// City coordinates, ten units per metre. The ride crosses under the middle bays.
inline void buildArcade(Builder &b, V a, V end, bool gallery=false) {
    const float span = length(end - a);
    require(span > 120 && abs(a.y - end.y) < .01f, "arcade needs a level span over 12 m");
    b.O = a;
    b.X = norm(end - a);
    b.Z = cross(b.X, b.Y);
    const int bays = max(4, int(round(span / (gallery ? 19.f : 32.f))));
    const float step = span / bays;
    // Raise the spring line above the deck without lowering the underside.
    const float rise = gallery ? 10.f : 0.f;
    b.mat = IRON;
    b.box(0, span, -10, -7, -12, 12);
    for (int e : {-1, 1}) {
        const float z = 10.f * e;
        for (float y : {-12.f, -5.f, 4.f+rise})
            b.box(0, span, y-1, y+1, z-1, z+1);
        b.mat = BRASS;
        b.tube({{0,0,z},{span,0,z}}, .48f, .48f, 7);
        b.mat = IRON;
    }
    for (int i = 0; i <= bays; ++i) {
        const float x = step * i;
        const bool pier = i % 4 == 0 || i == bays;
        const float width = pier ? 1.8f : .85f;
        vector<V> hoop{{x,-11,-10}};
        for (int j=0; j<=12; ++j) {
            float u = PI*j/12;
            hoop.push_back({x,4+rise+10*sinf(u),-10*cosf(u)});
        }
        hoop.push_back({x,-11,10});
        b.mat = IRON;
        b.tube(hoop,width,width,8);
        if (gallery) {
            for (float z : {-10.f,10.f}) {
                b.mat=BRONZE;
                for (float dir : {-1.f,1.f}) {
                    if (x+dir*6<0 || x+dir*6>span) continue;
                    b.tube({{x,7,z},{x+dir*2,12,z},{x+dir*6,14,z}},.9f,.7f,6);
                }
                b.box(x-1.6f,x+1.6f,-7,-2,z-1.5f,z+1.5f,.25f);
            }
            b.mat=IRON;
        }
        if (pier) {
            b.box(x-3,x+3,-15,-9,-13,13);
            // Leave the flight corridor clear of all diagonal members.
            if (abs(x - span*.5f) > step*2) for (int e : {-1,1}) {
                if (x + e*step < 0 || x + e*step > span) continue;
                b.tube({{x,-46,0},{x+e*step,-12,0}},2.6f,1.6f,8);
            }
        }
        if (i == bays) continue;
        b.mat = ARCADE_GLASS;
        const V along{step,0,0};
        for (size_t j=1; j<hoop.size(); ++j) {
            V left=hoop[j-1], right=hoop[j];
            b.quad(left, right, right+along, left+along);
        }
        b.mat = BRONZE;
        for (float z : {-7.f,0.f,7.f}) {
            float y = 4+rise+sqrtf(100-z*z);
            b.tube({{x,y,z},{x+step,y,z}},.65f,.65f,6);
        }
        b.mat = GLOW;
        b.id = 9;
        b.ball({x+.5f*step,10+rise,0},1.05f,8);
        b.id = 0;
    }
    if (gallery && span>300) {
        // Paired curved girders carry the central bays into the flanking towers.
        // Keep the open center clear for the descent.
        for (float side : {-1.f,1.f}) for (float z : {-8.f,8.f}) {
            vector<V> rib;
            for(int k=0;k<=20;k++){
                const float t=k/20.f;
                const float x=span*.5f+side*(52+88*t);
                const float y=-11-64*t*t;
                rib.push_back({x,y,z});
                if(k%4==0 && k>0) {
                    b.mat=IRON;
                    b.tube({{x,y,z},{x,-10,z}},1.1f,1.1f,8);
                }
            }
            b.mat=IRON;
            b.tube(rib,2.5f,3.6f,10);
            for(auto &v:rib)v.z+=z*.38f;
            b.mat=BRONZE;
            b.tube(rib,.62f,.62f,6);
        }
        // Quiet strip lights under the handrail leave the glass clear.
        b.mat=GLOW;b.id=9;
        for(int i=0;i<bays;i++)
            b.tube({{i*step+4,-5,11.1f},{(i+1)*step-4,-5,11.1f}},.27f,.27f,6);
        b.id=0;
    }
    b.O = {};
    b.yaw(0);
}

inline void bellaFace(Builder &b) {
    if(placeNeon(b,1,106))return;
    auto oval=[](float w,float h,float z){
        vector<V> loop;
        for(int i=0;i<=48;i++)loop.push_back({w*cosf(TAU*i/48),h*sinf(TAU*i/48),z});
        return loop;
    };
    auto front=oval(53,24,0),back=oval(53,24,-6);
    b.mat=BRONZE;
    for(int i=0;i<48;i++){
        b.mat=GLOW;b.id=9;
        b.tri({0,0,0},front[i],front[i+1]);
        b.mat=BRONZE;b.id=0;
        b.tri({0,0,-6},back[i+1],back[i]);
        b.quad(front[i],back[i],back[i+1],front[i+1]);
    }
    b.mat=GLOW;b.id=9;
    b.tube(front,1.1f,1.1f,8);
    b.tube(oval(50,17,1),.55f,.55f,6);
    b.mat=IRON;
    Letters::write(b,"BELLA MIA'S",{0,1,2},9.8f,1.05f,0,0,false,.19f);
    b.mat=GLOW;b.id=11;
    for(float side:{-1.f,1.f})for(int j=0;j<3;j++){
        const float x=30-6*j,y=side*(22+4*j);
        b.tube({{-x,y,0},{x,y,0}},1.f,1.f,7);
    }
    for(float y:{-10.f,10.f})b.tube({{-25,y,1},{25,y,1}},.55f,.55f,6);
}

// A second, smaller fascia faces the incoming walkway. The hotel blade
// around the corner stays on its own mast throughout the ride.
inline void theaterFronts(Builder &b, float artYaw) {
    b.O={-161,410,-294};
    b.mat=IRON;
    for(float y:{-6.f,6.f})b.box(-2,8,y-1,y+1,-12,-2);
    b.k=.52f;
    bellaFace(b);
    b.k=1;

    // The art dealer projects over the street in front of the walking figure.
    b.O={-315,360,-283};b.yaw(artYaw*PI/180);b.k=.82f;
    // Keep the steelwork attached to the fixed backing as the blade turns.
    const V right=b.X;
    b.X=right*cosf(.18f)+V{0,sinf(.18f),0};
    b.Y=V{0,cosf(.18f),0}-right*sinf(.18f);
    b.mat=IRON;b.id=0;
    for(float x:{-15.f,10.f}){
        V foot=V{-282+x,360,-350}-b.O;
        V anchor=V{dot(foot,b.X),dot(foot,b.Y),dot(foot,b.Z)}/b.k;
        b.tube({{x,0,-3},{x,0,-10},anchor},1.35f,1.35f,7);
    }
    if(placeNeon(b,4,60)){b.k=1;b.O={};b.yaw(0);return;}
    b.box(-30,30,-17,17,-5,-1,1);
    b.mat=GLOW;
    Letters::write(b,"COLLECTION",{0,6,0},6.1f,.55f,21,0,false,.20f);
    Letters::write(b,"FINE ART",{0,-9,0},4.9f,.44f,21,0);
    for(int side:{-1,1}){
        b.id=side>0 ? 11 : 13;
        b.tube({{-30,side*2.f,0},{-29,side*16.f,0},{29,side*16.f,0},{30,side*2.f,0}},.65f,.65f,7);
        b.tube({{-28,side*18.f,0},{0,side*27.f,0},{28,side*18.f,0}},.7f,.7f,7);
    }
    b.id=13;b.tube({{-29,-2,0},{29,-2,0}},.52f,.52f,7);
    b.k=1;b.O={};b.yaw(0);b.id=0;b.mat=STONE;
}

// An oval projecting sign with separate glass tubes, fascia and steel outriggers.
inline void theaterMarquee(Builder &b, float foundation) {
    // Local frame of the second mounted sign in the ride configuration.
    b.mat=IRON;
    for(float y:{-10.f,10.f})
        b.tube({{0,y,-4},{0,y,-32}},2,2,8);
    b.box(-3,3,foundation,45,-35,-29,.5f);
    b.tube({{0,-38,-32},{0,-10,-5}},1.6f,1.6f,8);
    // Vertical hotel blade, bracketed to the same mast as the oval.
    b.box(-3,3,44,134,-35,-29,.5f);
    for(float y:{48.f,123.f})b.tube({{0,y,-32},{-24,y,-9}},1.6f,1.6f,8);
    b.box(-34,-14,30,136,-12,-6,.7f);
    b.mat=BRASS;
    for(float x:{-33.f,-15.f})b.box(x-1,x+1,30,136,-7,-5,.4f);
    b.mat=GLOW;
    if(!placeNeon(b,10,96,{-24,83,-4}))Letters::write(b,"HOTEL",{-24,83,-4},14,1.1f,14,0,true);
    bellaFace(b);
    b.O={};b.yaw(0);b.id=0;b.mat=STONE;
}

// Reuse the city's stepped tower generator so distant floors share the same scale.
inline void buildDistrict(Builder &b, const J &district, bool signs=true, bool rock=true) {
    if (district.value("reveal",false)) {

        // A broken rock shoulder on the left of the descending vehicle.
        // It is only as large as a passenger sees it. From outside it would float.
        b.mat=BASALT;b.id=47100;
        if(rock)b.net([](V p){
            V q=p-V{121,539,548};
            float edge=max({abs(q.x)-98,abs(q.y)-107,abs(q.z)-80});
            return edge+10*fbm3(p*.044f,4)+3*fbm3(p*.19f,3);
        },{7,418,451},{235,660,642},4);
        // The approach rises over the cornice. The wall hides the lock from below.
        b.mat=CONCRETE;
        b.box(-245,-94,-70,324,-316,-302,2);
        b.mat=BRONZE;
        b.box(-246,-93,321,325,-318,-301,.7f);
        for(int x=-241;x<-99;x+=13)
            b.box(x-1,x+1,0,322,-303,-300,.45f);
        // Fluted right abutment above the parapet, clear of the central approach.
        b.mat=CONCRETE;
        b.box(-165,-94,324,483,-334,-305,1.5f);
        b.mat=BRONZE;
        for(int x=-160;x<-94;x+=11)
            b.box(x-1,x+1,324,484,-307,-304,.35f);
        // Recessed light wells between the bronze flutes of the east abutment.
        for(int col=0;col<6;col++)for(int row=0;row<6;row++){
            const float x=-154.5f+11*col,y=340.f+24*row;
            b.mat=IRON;
            b.box(x-4,x+4,y-9,y+9,-306,-304,.3f);
            const uint32_t seed=hash32(311+row*17+col);
            if(rnd(seed)<.53f){
                b.mat=GLOW;b.id=rnd(seed+1)<.6f ? 14 : 9;
                for(float dx:{-1.5f,1.5f})
                    b.box(x+dx-1,x+dx+1,y-7,y+7,-304.2f,-303.6f);
            }
        }
        b.id=0;
        const float artYaw=district.value("collectionYaw",48.f);
        require(artYaw>=-40 && artYaw<=60,"invalid Collection sign yaw");
        if (signs) {
            theaterFronts(b,artYaw);
            // A projecting marquee with a walking figure in warm glass tubing.
            b.mat=IRON;
            b.O={-184,94,-127};b.k=.72f;
            if(!placeNeon(b,5,110,{-141,380,-302})){
                b.box(-175,-107,324,437,-315,-304,1);
                b.mat=NEON;b.id=6*64;
                auto line=[&](vector<V> path){ b.tube(path,.94f,.94f,8); };
                line({{-168,335,-302},{-144,375,-302},{-117,341,-302},{-124,337,-302},
                      {-145,361,-302},{-161,331,-302},{-168,335,-302}});
                line({{-145,375,-302},{-138,403,-302},{-130,400,-302},{-136,365,-302}});
                line({{-166,380,-302},{-155,400,-302},{-137,402,-302},{-121,387,-302},{-110,404,-302}});
                vector<V> head;
                for(int i=0;i<=24;i++)head.push_back({-132+8*cosf(TAU*i/24),416+8*sinf(TAU*i/24),-302});
                line(head);
                // Brim, cuff and jacket lapels.
                line({{-145,421,-302},{-120,421,-302}});
                line({{-140,422,-302},{-138,429,-302},{-126,429,-302},{-124,422,-302}});
                line({{-150,400,-302},{-143,385,-302},{-136,402,-302}});
                line({{-163,386,-302},{-158,383,-302}});
                line({{-116,400,-302},{-110,396,-302}});
            }
            b.mat=IRON;
            b.box(-174,-108,319,325,-315,-304,1);
            b.k=1;b.O={};
            b.mat=IRON;b.id=0;
            for(int x : {-266,-258}){
                b.box(x-2,x+2,-70,327,-355,-349,.35f);
                b.tube({{float(x),242,-352},{float(x),303,-347}},1.3f,1.3f,6);
            }
            // Cantilever the far end over the street to clear Fleet Hall below.
            b.tube({{-266,272,-352},{-304,296,-352}},1.6f,1.6f,8);
        }
        b.mat=STONE;
    }
    uint32_t id = 47120;
    for (const auto &tower : district.at("towers")) {
        V base = vec(tower.at("base"));
        float width = tower.at("halfWidth"), height = tower.at("height");
        require(width >= 12 && width <= 180 && height > 100 && height <= 1400,
                "invalid district tower dimensions");
        b.O = {0,base.y,0};
        ::World::deco(b,{base.x,base.z},width,height,id,1);
        // Paired lift shafts rise above the stepped parapet.
        if (tower.value("liftPair", false)) {
            for (int side : {-1,1}) {
                V foot{base.x + side*width*.36f, height*.77f, base.z};
                float radius = width*.135f;
                ::World::pipe(b, foot, radius, height*.215f, id+8+side, 16, false);
                b.mat = BRASS;
                for (float level : {.83f,.89f,.95f}) {
                    vector<V> collar;
                    for (int j=0; j<=16; ++j)
                        collar.push_back({foot.x+radius*cosf(TAU*j/16), height*level,
                                          foot.z+radius*sinf(TAU*j/16)});
                    b.tube(collar,.65f,.65f,6);
                }
            }
        }
        id += 17;
    }
    b.O = {};
    const auto &towers = district.at("towers");
    if (!district.contains("links")) return;
    const auto &links = district.at("links");
    require(links.is_array(), "district links must be an array");
    for (const auto &link : links) {
        float y = link.at("elevation");
        auto landing = [&](const char *key) {
            const auto &i = link.at(key);
            require(i.is_number_unsigned() && i.get<size_t>() < towers.size(), "invalid tower index");
            const auto &tower = towers.at(i.get<size_t>());
            V base = vec(tower.at("base"));
            require(y >= base.y + 50 && y + 18 < base.y + .94f*tower.at("height").get<float>(),
                    "landing outside tower body");
            return V{base.x, y, base.z};
        };
        V start = landing("from"), end = landing("to");
        require(length(end-start)>120 && length(end-start)<2000, "invalid link length");
        if (link.value("service",false))
            ::World::transit(b,start,end,804);
        else
            buildArcade(b,start,end);
    }
}
} // namespace city
