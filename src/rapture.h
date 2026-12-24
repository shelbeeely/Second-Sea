#pragma once
#include "core.h"
// Where things are. The places of Rapture as the owner's map of the city has them,
// and the ground they stand on. docs/RAPTURE_MAP.md says why each is where it is.
//
// The lens of the farewell looks north, so west is on the left and what is south is
// close by. A place is not put down by hand: it is read off the map, and two rules,
// one across and one along, turn that into the city's own plan. Both only ever rise,
// so whatever is further west or north on the map is so in the picture as well.
// The districts lie close together from north to south, or half of them would be under the
// frame; behind them the houses go on to the northern end.
struct Rapture {
    // The city is compact: three miles to a side, nine square miles, for some eighteen thousand
    // people. MILE is a mile of the plan. What stands on it is drawn larger than life.
    static constexpr float WEST=-1400,EAST=1290,NORTH=-2640,SOUTH=EAST-WEST+NORTH,MILE=(EAST-WEST)/3;
    enum Name {ATLANTIC_EXPRESS,MINERVAS_DEN,DEPARTMENT_STORE,HEPHAESTUS,NEPTUNES_BOUNTY,SMUGGLERS_HIDEOUT,WELCOME_CENTER,
        ARCADIA,FARMERS_MARKET,OLYMPUS_HEIGHTS,FORT_FROLIC,PERSEPHONE,FONTAINE_FUTURISTICS,POINT_PROMETHEUS,PLACES};
    // `map` is in pixels of the owner's image, from its upper left corner. `half` is the
    // room it takes up in the plan.
    struct Place {const char* name;P map;float half;};
    static constexpr Place PLACE[PLACES]={
        {"Atlantic Express",{89,634},92},{"Minerva's Den",{140,723},62},{"Fontaine's Department Store",{162,765},62},{"Hephaestus",{186,727},104},
        {"Neptune's Bounty",{186,547},72},{"Smuggler's Hideout",{266,661},58},{"Welcome Center",{296,431},64},{"Arcadia",{349,547},216},
        {"Farmer's Market",{398,626},58},{"Olympus Heights",{368,285},66},{"Fort Frolic",{470,457},66},{"Persephone",{507,668},58},{"Fontaine Futuristics",{515,540},74},
        {"Point Prometheus",{314,128},126}};
    static constexpr float rule(const P* k,int n,float v){
        int i=1;while(i+1<n&&v>k[i].x)i++;
        return k[i-1].y+(k[i].y-k[i-1].y)*(v-k[i-1].x)/(k[i].x-k[i-1].x);}
    static constexpr float east(float x){constexpr P k[]={{89,-1010},{140,-800},{186,-440},{296,-178},{314,275},{349,477},{398,745},{515,1130}};return rule(k,8,x);}
    static constexpr float south(float y){constexpr P k[]={{128,-2170},{285,-924},{547,-420},{765,-64}};return rule(k,4,y);}
    static constexpr P at(Name n){return{east(PLACE[n].map.x),south(PLACE[n].map.y)};}
    // Not on the map, and placed by what is known of them: the range with the weed about
    // it beside the market, the resort beside Olympus Heights, and the tail of Flight
    // DF-0301 between that and the Welcome Center.
    static constexpr P RANGE={910,-196},ADONIS={398,-905},TAIL={-6,-560};
    // Point Prometheus is the northern end. The glass has no room for that much north, so in
    // the bottle it stands nearer and smaller, on the same line from the lens.
    static constexpr V LENS={40,735,1750},NORTHERN={275,-117,-2170};static constexpr float LARGE=1.22f,NEARER=.7592f;
    static constexpr P KEPT_NORTH={LENS.x+(NORTHERN.x-LENS.x)*NEARER,LENS.z+(NORTHERN.z-LENS.z)*NEARER};

    // The air scrapers: the tallest houses of all. In the open sea their crowns end a few yards
    // under the waves, as the lens sees them; in the bottle they grow as the water over them does.
    struct Scraper {P at;float half,under;};           // `under` is how far below the surface it ends, in pixels
    static constexpr Scraper SCRAPER[]={{{-1296,-950},58,17},{{-1030,-1090},50,40},{{44,-1420},52,22},{{735,-1240},56,15},{{1012,-1720},60,24},{{1080,-1190},50,46},{{1236,-900},54,30},{{-196,-1830},56,30},{{430,-1960},50,52}};
    static constexpr float over(const Scraper& s){return 735-(22+s.under)*(1750-s.at.y)/1500;}

    // Houses that a walkway needs at either end. There are no bridges: people go about in
    // bathyspheres, and on foot only from one house to the next, inside a gallery of glass.
    struct Tower {P at;float half,height;Name part;};
    static constexpr Tower TOWER[]={{{-1206,-440},46,470,ATLANTIC_EXPRESS},{{-1030,-440},42,424,ATLANTIC_EXPRESS},{{-868,-560},40,356,MINERVAS_DEN},{{-706,-560},38,330,MINERVAS_DEN},
        {{842,-560},44,270,FORT_FROLIC},{{990,-560},44,320,FORT_FROLIC},{{474,-924},42,640,OLYMPUS_HEIGHTS},{{662,-924},38,540,OLYMPUS_HEIGHTS}};
    // From house to house, how high up, and how much larger than life.
    struct Walk {int from,to;float up,grow;};
    static constexpr Walk WALK[]={{0,1,330,1.55f},{2,3,252,1.50f},{4,5,196,1.2f},{6,7,418,1.6f}};
    // What is written over the roofs has to be read. Each word by its middle, half its width and
    // its lower edge; `cap` is how high a house may be that stands between one of them and the lens.
    struct Word {V at;float half;};
    static const vector<Word>& words(){static const vector<Word> all={{{-1016,142,at(ATLANTIC_EXPRESS).y+60},76},{{-800,222,at(MINERVAS_DEN).y+31},62},{{at(DEPARTMENT_STORE).x,264,at(DEPARTMENT_STORE).y+27},74},
        {{-440,300,at(HEPHAESTUS).y+53},100},{{at(NEPTUNES_BOUNTY).x+82,180,at(NEPTUNES_BOUNTY).y+34},84},{{745,178,at(FARMERS_MARKET).y+36},70},{{910,186,-170},60},{{398,250,-874},70},
        {{1130,250,at(FONTAINE_FUTURISTICS).y+52},80},{{275,335,-2104},170},{{-838,230,-262},56},{{724,320,-560},150},{{812,200,-330},130},{{1026,340,-500},140},{{at(ARCADIA).x,146,at(ARCADIA).y+190},150},{{-1206,300,-440},50},{{-1030,300,-440},50}};return all;}
    // Two bathyspheres go about among the houses far off (sights.h): the lanes stay free at their height, and
    // the one from stop to stop in front.
    static bool lane(P p,float half,float top){return (top>300&&((p.x>-960-half&&p.x<-440+half&&abs(p.y+620)<half+44)||(p.x>400-half&&p.x<960+half&&abs(p.y+716)<half+44)))||(top>140&&p.x>-160-half&&p.x<1080+half&&abs(p.y+48)<half+62);}
    static float cap(P p,float half){
        float high=1e9f;
        for(const Word& w:words()){if(w.at.z>p.y+half)continue;const float f=(LENS.z-p.y)/(LENS.z-w.at.z);
            if(abs(p.x-LENS.x-(w.at.x-LENS.x)*f)<half*1.2f+w.half*f+6)high=min(high,LENS.y+(w.at.y-LENS.y)*f-12);}
        return high;}
    // Ground that is spoken for, so that no other house is built on it.
    struct Site {P at;float half;};
    static const vector<Site>& sites(){
        static const vector<Site> all=[]{
            vector<Site> v;for(int i=0;i<PLACES;i++)if(i!=ARCADIA&&i!=OLYMPUS_HEIGHTS&&i!=FORT_FROLIC)v.push_back({at(Name(i)),PLACE[i].half});
            for(const Scraper& c:SCRAPER)v.push_back({c.at,c.half+14});
            v.push_back({KEPT_NORTH,100});
            v.push_back({RANGE,52});v.push_back({ADONIS,58});v.push_back({TAIL,58});for(const Tower& t:TOWER)v.push_back({t.at,t.half+4});return v;}();
        return all;}

    // Haze hangs in the avenues between the ranks of houses, lit from the streets. How far
    // north each bank of it is, and how much of what stands behind it it takes away.
    struct Bank {float z,thick;};
    static constexpr Bank HAZE[]={{-395,.17f},{-650,.22f},{-1050,.32f},{-1450,.34f},{-2060,.40f}};

    // The city is founded on solid rock, in and round what is left of an old volcano on the
    // Reykjanes Ridge: a broken ring of crags. The lighthouse stands on the highest of them,
    // which is all that comes out of the sea. A younger cone in the south still smoulders, and
    // Hephaestus lives off it. South and east the shelf breaks off into the abyss.
    static constexpr P CRATER={-60,-1130};static constexpr float RING=600;
    // Fire still runs in channels from the old crater: to the turbines of Hephaestus and on
    // over the brink; east to the abyss; north; and one down the western flank.
    static constexpr P CHANNEL[][2]={{{-60,-1130},{-232,-985}},{{-232,-985},{-345,-770}},{{-345,-770},{-545,-560}},{{-545,-560},{-540,-330}},{{-540,-330},{-452,-190}},{{-478,-60},{-520,120}},
        {{-60,-1130},{180,-1060}},{{180,-1060},{330,-1150}},{{330,-1150},{800,-1090}},{{800,-1090},{1010,-860}},{{1010,-860},{1330,-740}},{{-60,-1130},{-90,-1560}},{{-90,-1560},{150,-2060}},
        {{-668,-838},{-800,-700}},{{-800,-700},{-912,-610}},{{-912,-610},{-985,-400}},{{-985,-400},{-960,120}}};
    static float lava(P p){float d=1e9f;for(const auto& c:CHANNEL){const P u=c[1]-c[0],v=p-c[0];d=min(d,len(v-u*clamp((u.x*v.x+u.y*v.y)/(u.x*u.x+u.y*u.y))));}return d;}
    // The ring, a crag here and a gap there. It leaves room for whatever has a place of its own.
    static float crags(P p,float n,float fine){
        const P d=p-CRATER;const float r=len(d);if(r<RING*.6f||r>RING*1.6f)return 0;
        const float a=atan2f(d.x,d.y),far=r-RING*(1+.07f*sinf(2*a+1)+.10f*n),stand=ss(-.30f,.30f,field.f(170*cosf(a)+940,170*sinf(a)+30))*ss(.55f,1.15f,abs(a));       // open to the south
        float high=(300+150*fine+90*n)*stand*expf(-sq(far/(far>0?120.f:78.f)))*ss(24,90,lava(p));
        for(const Site& s:sites()){const float q=max(abs(p.x-s.at.x),abs(p.y-s.at.y));high*=ss(s.half*.9f,s.half+110,q);}
        return high;
    }
    static constexpr P SUMMIT={-578,-900};
    static constexpr float CONE=200,SHELF_EAST=1222,SHELF_SOUTH=52;
    static float ground(P p){
        const float n=field.f(p.x*.3f,p.y*.3f),fine=field.f(p.x*1.1f+70,p.y*1.1f),lane=ss(60,150,abs(p.x-477));
        float h=-6+18*lane*n;
        const float r=len(p-SUMMIT),a=atan2f(p.y-SUMMIT.y,p.x-SUMMIT.x),rib=1+.13f*sinf(3*a+1)+.10f*field.f(180*cosf(a)+31,180*sinf(a));
        const float foot=clamp(1-r/(680*rib));h+=foot*foot*(330+230*foot)+foot*(46*n+26*fine);
        // West and north of the lighthouse the flank of the old cone still stands, scored by its gullies.
        const float side=ss(-.05f,.55f,(-(p.x-SUMMIT.x)*.93f-(p.y-SUMMIT.y)*.37f)/max(r,1.f)),gully=1-.16f*powf(abs(sinf(a*9+2.4f*n)),3);
        h=max(h,side*(gully*980*expf(-max(r,120.f)/300)-70+40*fine));
        h+=crags(p,n,fine)-9*ss(26,6,lava(p));
        const float v=len(p-at(HEPHAESTUS)),k=ss(204,66,v+22*n);h+=CONE*k+ss(0,.5f,k)*ss(1,.7f,k)*22*fine;
        // Two edges, rough where they break.
        const float over=max(ss(SHELF_EAST,SHELF_EAST+130,p.x+34*n+16*fine),ss(SHELF_SOUTH,SHELF_SOUTH+130,p.y+34*n+16*fine));
        return h-900*over;
    }
};
