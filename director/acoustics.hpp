#pragma once
#include "production.hpp"

namespace city {
// Return geometry, not mix coefficients. Film positions are decimetres.
inline const char *surface(Mat m) {
    switch (m) {
    case PANE: case WINDOW: case LENS: case GLASSHOUSE: case CLEARDOME:
    case FACADE_GLASS: case ARCADE_GLASS: case PORTHOLE: return "glass";
    case IRON: case BRASS: case BRONZE: case PLATE: case DOOR: case HULLRED:
    case TUBE: case CAGE: return "metal";
    case GARDEN: case SKIN: return "soft";
    case BASALT: case SEABED: return "rock";
    default: return "stone";
    }
}

inline J paths(const Scene &city, V eye, V source) {
    J walls=J::array(), echoes=J::array();
    V delta=source-eye;
    const float distance=length(delta);
    if (distance>.5f) {
        const V d=delta/distance;
        float at=.25f;
        for(int j=0;j<8 && at<distance-.25f;j++){
            Hit h; h.t=distance-at-.25f;
            if(!city.nearest(eye+d*at,d,h)) break;
            const auto &obj=city.all[h.inst];
            walls.push_back(surface(obj.mesh->skin[h.tri].mat));
            at+=h.t+.4f;
        }
    }
    // Search for a clear two-segment detour past an obstructing edge.
    float detour=0;
    if (!walls.empty()) {
        V d=delta/distance;
        V side=norm(cross(abs(d.y)<.99f ? V{0,1,0}:V{1,0,0},d));
        V up=cross(side,d);
        Hit first;
        if(city.nearest(eye,d,first)) {
            V edge=eye+d*min(distance-.25f,first.t);
            for(float offset:{3.f,10.f,30.f,65.f}) {
                for(V axis:{side,side*(-1),up,up*(-1)}) {
                    V mid=edge+axis*offset, a=mid-eye,b=mid-source;
                    if(!city.blocked(eye,norm(a),length(a)) && !city.blocked(source,norm(b),length(b))){
                        detour=(length(a)+length(b))*.1f;
                        break;
                    }
                }
                if(detour) break;
            }
        }
    }
    // Fixed directions keep the impulse response coherent between samples.
    // Only count a diffuse bounce when both legs are visible.
    for(int i=0;i<32;i++){
        const float y=1-(2*i+1)/32.f, r=sqrtf(1-y*y), a=i*2.399963f;
        const V ray={r*cosf(a),y,r*sinf(a)};
        Hit h; h.t=750;
        if(!city.nearest(eye,ray,h)||h.t<.5f) continue;
        const V p=eye+ray*(h.t-.4f), to=source-p;
        const float leg=length(to);
        const auto &obj=city.all[h.inst];
        const bool visible=leg<.5f || !city.blocked(p,to/leg,leg-.4f);
        echoes.push_back({i,h.t*.1f,(leg+h.t-.4f)*.1f,surface(obj.mesh->skin[h.tri].mat),visible});
    }
    return {{"source",xyz(source)},{"walls",walls},{"detour",detour},{"echoes",echoes}};
}

inline J acoustics(const Production &prod, const J &req,const J &pose,float t) {
    Scene scene;
    addBuildings(scene,t,t+107);
    prod.populate(scene);
    if(!prod.station.face.empty()) scene.all.push_back(::Instance::turned(prod.station,Dive::CITY));
    ::Mesh debris;
    if(prod.ride.contains("flight")){
        const auto &f=prod.ride.at("flight");
        float sinks=f.at("sinks"), strikes=f.at("strikes"), lands=f.at("lands");
        auto view=prod.scenes(t);
        ::flight().put(scene.all,debris,t-sinks,strikes-sinks,view && view->value("passed",false),t-lands);
    }
    const J &craft=pose.at("vehicle");
    V hull=vec(craft.at("position"));
    V bow=norm(vec(craft.at("target"))-hull);
    const J &sound=req.at("sound");
    const string name=sound.at("anchor");
    V source;
    if(name=="station") source=Entrance::RIM+Dive::CITY;
    else if(name=="motor") source=hull-bow*22;
    else if(name=="window") source=hull+bow*24;
    else if(name=="passing") source=sights().round(t).at;
    else if(name=="impact") source=::Flight::HIT;
    else if(name=="rest") source=::Flight::REST;
    else if(name=="arch"){
        int i=sound.at("index");
        require(i>=0 && i<Entrance::ARCHES,"invalid arch");
        source=Entrance::place(0,Entrance::ROUND[i]-4,Entrance::AHEAD[i])+Dive::CITY;
    }
    else if(name=="crabs") source=Dive::CRABS+Dive::CITY;
    else if(name=="bell") source=::World::MOORED+Dive::CITY+V{0,30,0};
    else if(name=="ice") source=V{-::World::TERRACE,SEA,34}+Dive::CITY;                  // where the berg knocks against the tower
    else if(name=="wreck") source=Wreck::at(Wreck::FIELDS[1].right,Wreck::FIELDS[1].behind)+Dive::CITY+V{0,60,0};      // the flames, not the water
    else if(name=="mother"||name=="calf"){
        const Cut cut(onClock(int(std::round(pose.at("sourceFrame").get<double>()))),-1,t+107);
        const size_t i=name=="calf";
        require(i<cut.whales.size(),"she is not here yet");
        source=Swimmer::anchor(cut.whales[i]);
    } else {
        require(name=="point","unknown sound anchor");
        source=vec(sound.at("position"));
    }
    J heard=paths(scene,vec(pose.at("position")),source);
    heard["dry"]=source.y>SEA+Dive::CITY.y-1;                                              // it sounds in the air, not in the water
    return heard;
}
}
