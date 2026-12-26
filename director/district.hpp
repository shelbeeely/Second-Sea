#pragma once
#include "animals.hpp"

namespace city {
// City coordinates, ten units per metre. The ride crosses under the middle bays.
inline void buildArcade(Builder &b, V a, V end) {
    const float span = length(end - a);
    require(span > 120 && abs(a.y - end.y) < .01f, "arcade needs a level span over 12 m");
    b.O = a;
    b.X = norm(end - a);
    b.Z = cross(b.X, b.Y);
    const int bays = max(4, int(round(span / 32)));
    const float step = span / bays;
    b.mat = IRON;
    b.box(0, span, -10, -7, -12, 12);
    for (int e : {-1, 1}) {
        const float z = 10.f * e;
        for (float y : {-12.f, -5.f, 4.f})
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
            hoop.push_back({x,4+10*sinf(u),-10*cosf(u)});
        }
        hoop.push_back({x,-11,10});
        b.mat = IRON;
        b.tube(hoop,width,width,8);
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
            float y = 4+sqrtf(100-z*z);
            b.tube({{x,y,z},{x+step,y,z}},.65f,.65f,6);
        }
        b.mat = GLOW;
        b.id = 9;
        b.ball({x+.5f*step,10,0},1.05f,8);
        b.id = 0;
    }
    b.O = {};
    b.yaw(0);
}

// Reuse the city's stepped tower generator so distant floors share the same scale.
inline void buildDistrict(Builder &b, const J &district) {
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
