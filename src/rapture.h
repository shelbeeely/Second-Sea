#pragma once
#include "core.h"
// Where things are. The places of Rapture as the owner's map of the city has them,
// and the ground they stand on. docs/RAPTURE_MAP.md says why each is where it is.
//
// The lens of the farewell looks north, so west is on the left and what is south is
// close by. A place is not put down by hand: it is read off the map, and two rules,
// one across and one along, turn that into the city's own plan. Both only ever rise,
// so whatever is further west or north on the map is so in the picture as well.
// North to south is pressed together, or half of the city would lie under the frame.
struct Rapture {
    enum Name {ATLANTIC_EXPRESS,MINERVAS_DEN,DEPARTMENT_STORE,HEPHAESTUS,NEPTUNES_BOUNTY,SMUGGLERS_HIDEOUT,WELCOME_CENTER,
        ARCADIA,FARMERS_MARKET,OLYMPUS_HEIGHTS,FORT_FROLIC,PERSEPHONE,FONTAINE_FUTURISTICS,POINT_PROMETHEUS,PLACES};
    // `map` is in pixels of the owner's image, from its upper left corner. `half` is the
    // room it takes up in the plan.
    struct Place {const char* name;P map;float half;};
    static constexpr Place PLACE[PLACES]={
        {"Atlantic Express",{89,634},92},{"Minerva's Den",{140,723},62},{"Fontaine's Department Store",{162,765},62},{"Hephaestus",{186,727},104},
        {"Neptune's Bounty",{186,547},72},{"Smuggler's Hideout",{266,661},58},{"Welcome Center",{296,431},64},{"Arcadia",{349,547},216},
        {"Farmer's Market",{398,626},58},{"Olympus Heights",{368,285},66},{"Fort Frolic",{470,457},66},{"Persephone",{507,668},58},{"Fontaine Futuristics",{515,540},74},
        {"Point Prometheus",{314,128},104}};
    static constexpr float rule(const P* k,int n,float v){
        int i=1;while(i+1<n&&v>k[i].x)i++;
        return k[i-1].y+(k[i].y-k[i-1].y)*(v-k[i-1].x)/(k[i].x-k[i-1].x);}
    static constexpr float east(float x){constexpr P k[]={{89,-1010},{140,-800},{186,-440},{296,-178},{314,275},{349,477},{398,745},{515,1130}};return rule(k,8,x);}
    static constexpr float south(float y){constexpr P k[]={{126,-1230},{547,-420},{765,-64}};return rule(k,3,y);}
    static constexpr P at(Name n){return{east(PLACE[n].map.x),south(PLACE[n].map.y)};}
    // Not on the map, and placed by what is known of them: the range with the weed about
    // it beside the market, the resort beside Olympus Heights, and the tail of Flight
    // DF-0301 between that and the Welcome Center.
    static constexpr P RANGE={910,-196},ADONIS={398,-905},TAIL={-6,-560};

    // Houses that a walkway needs at either end. There are no bridges: people go about in
    // bathyspheres, and on foot only from one house to the next, inside a gallery of glass.
    struct Tower {P at;float half,height;Name part;};
    static constexpr Tower TOWER[]={{{-1206,-440},46,470,ATLANTIC_EXPRESS},{{-1030,-440},42,424,ATLANTIC_EXPRESS},{{-868,-560},40,356,MINERVAS_DEN},{{-706,-560},38,330,MINERVAS_DEN},
        {{842,-560},44,270,FORT_FROLIC},{{990,-560},44,320,FORT_FROLIC},{{474,-924},42,640,OLYMPUS_HEIGHTS},{{662,-924},38,540,OLYMPUS_HEIGHTS}};
    // From house to house, how high up, and how much larger than life.
    struct Walk {int from,to;float up,grow;};
    static constexpr Walk WALK[]={{0,1,330,1.55f},{2,3,252,1.50f},{4,5,196,1.2f},{6,7,418,1.6f}};
    // Ground that is spoken for, so that no other house is built on it.
    struct Site {P at;float half;};
    static const vector<Site>& sites(){
        static const vector<Site> all=[]{
            vector<Site> v;for(int i=0;i<PLACES;i++)if(i!=ARCADIA&&i!=OLYMPUS_HEIGHTS&&i!=FORT_FROLIC)v.push_back({at(Name(i)),PLACE[i].half});
            v.push_back({RANGE,52});v.push_back({ADONIS,58});v.push_back({TAIL,58});for(const Tower& t:TOWER)v.push_back({t.at,t.half+4});return v;}();
        return all;}

    // Haze hangs in the avenues between the ranks of houses, lit from the streets. How far
    // north each bank of it is, and how much of what stands behind it it takes away.
    struct Bank {float z,thick;};
    static constexpr Bank HAZE[]={{-395,.17f},{-690,.24f},{-1060,.36f},{-1560,.44f}};

    // The lighthouse stands on the bare top of a volcano on the Reykjanes Ridge. Its foot
    // runs out into a shelf of the same black rock, and on that the city was anchored. A
    // younger cone in the south still smoulders; Hephaestus lives off it. South and east
    // the shelf breaks off, and the trench there glows.
    static constexpr P SUMMIT={-578,-900};
    static constexpr float CONE=200,SHELF_EAST=1222,SHELF_SOUTH=52;
    static float ground(P p){
        const float n=field.f(p.x*.3f,p.y*.3f),fine=field.f(p.x*1.1f+70,p.y*1.1f),lane=ss(60,150,abs(p.x-477));
        float h=-6+18*lane*n;
        const float r=len(p-SUMMIT),a=atan2f(p.y-SUMMIT.y,p.x-SUMMIT.x),rib=1+.13f*sinf(3*a+1)+.10f*field.f(180*cosf(a)+31,180*sinf(a));
        const float foot=clamp(1-r/(680*rib));h+=foot*foot*(330+230*foot)+foot*(46*n+26*fine);
        const float v=len(p-at(HEPHAESTUS)),k=ss(204,66,v+22*n);h+=CONE*k+ss(0,.5f,k)*ss(1,.7f,k)*22*fine;
        // Two edges, rough where they break.
        const float over=max(ss(SHELF_EAST,SHELF_EAST+130,p.x+34*n+16*fine),ss(SHELF_SOUTH,SHELF_SOUTH+130,p.y+34*n+16*fine));
        return h-900*over;
    }
};
