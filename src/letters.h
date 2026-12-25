#pragma once
#include "model.h"
// Lettering for everything that is written on the way down.
struct Letters {
    // An alphabet of single strokes, as a glass-bender would lay them out. One
    // unit high.
    struct Glyph {float wide;vector<vector<P>> stroke;};
    static Glyph glyph(char ch){
        auto arc=[](P o,float rx,float ry,float from,float to,int n){vector<P> p;for(int i=0;i<=n;i++){const float a=mix(from,to,float(i)/n);p.push_back({o.x+rx*cosf(a),o.y+ry*sinf(a)});}return p;};
        auto join=[](vector<P> a,const vector<P>& b){a.insert(a.end(),b.begin(),b.end());return a;};
        const float q=PI/2;
        switch(ch){
            case 'A':return{.66f,{{{0,0},{.33f,1},{.66f,0}},{{.13f,.36f},{.53f,.36f}}}};
            case 'B':return{.56f,{join(join({{0,0},{0,1},{.28f,1}},arc({.28f,.77f},.24f,.23f,q,-q,8)),{{0,.54f}}),join(arc({.30f,.27f},.26f,.27f,q,-q,8),{{0,0}})}};
            case 'C':return{.70f,{arc({.40f,.5f},.40f,.5f,q*.62f,q*3.38f,16)}};
            case 'D':return{.64f,{join(join({{0,0},{0,1},{.18f,1}},arc({.18f,.5f},.46f,.5f,q,-q,12)),{{0,0}})}};
            case 'E':return{.52f,{{{.52f,1},{0,1},{0,0},{.52f,0}},{{0,.54f},{.42f,.54f}}}};
            case 'F':return{.52f,{{{0,0},{0,1},{.52f,1}},{{0,.54f},{.42f,.54f}}}};
            case 'G':return{.76f,{join(arc({.40f,.5f},.40f,.5f,q*.62f,q*3.98f,18),{{.80f,.46f},{.50f,.46f}})}};
            case 'H':return{.60f,{{{0,0},{0,1}},{{.60f,0},{.60f,1}},{{0,.54f},{.60f,.54f}}}};
            case 'I':return{.02f,{{{0,0},{0,1}}}};
            case 'K':return{.58f,{{{0,0},{0,1}},{{.56f,1},{0,.42f}},{{.17f,.60f},{.58f,0}}}};
            case 'L':return{.50f,{{{0,1},{0,0},{.50f,0}}}};
            case 'M':return{.78f,{{{0,0},{.06f,1},{.39f,.26f},{.72f,1},{.78f,0}}}};
            case 'N':return{.62f,{{{0,0},{0,1},{.62f,0},{.62f,1}}}};
            case 'O':return{.76f,{arc({.38f,.5f},.38f,.5f,q,q+TAU,22)}};
            case 'P':return{.54f,{join(join({{0,0},{0,1},{.28f,1}},arc({.28f,.74f},.26f,.26f,q,-q,8)),{{0,.48f}})}};
            case 'R':return{.58f,{join(join({{0,0},{0,1},{.28f,1}},arc({.28f,.74f},.26f,.26f,q,-q,8)),{{0,.48f}}),{{.26f,.48f},{.58f,0}}}};
            case 'S':return{.54f,{join(arc({.28f,.75f},.25f,.25f,.35f,q*2.9f,10),arc({.27f,.26f},.27f,.26f,q*.95f,-q*1.85f,11))}};
            case 'T':return{.60f,{{{0,1},{.60f,1}},{{.30f,1},{.30f,0}}}};
            case 'U':return{.60f,{join(join({{0,1}},arc({.30f,.30f},.30f,.30f,q*2,q*4,12)),{{.60f,1}})}};
            case 'V':return{.64f,{{{0,1},{.32f,0},{.64f,1}}}};
            case 'W':return{.92f,{{{0,1},{.22f,0},{.46f,.86f},{.70f,0},{.92f,1}}}};
            case 'X':return{.60f,{{{0,0},{.60f,1}},{{0,1},{.60f,0}}}};
            case 'Y':return{.62f,{{{0,1},{.31f,.50f},{.62f,1}},{{.31f,.50f},{.31f,0}}}};
            case 'Z':return{.58f,{{{0,1},{.58f,1},{0,0},{.58f,0}}}};
            case '\'':return{.06f,{{{.06f,1},{.02f,.76f}}}};
            case '0':return{.58f,{arc({.29f,.5f},.29f,.5f,q,q+TAU,20)}};
            case '1':return{.22f,{{{0,.80f},{.22f,1},{.22f,0}}}};
            case '8':return{.56f,{arc({.28f,.76f},.23f,.24f,-q,-q+TAU,16),arc({.28f,.26f},.28f,.26f,q,q+TAU,16)}};
        }
        return{.30f,{}};
    }
    static float width(const char* s,float cap,float gap){float w=0;for(;*s;s++)w+=(glyph(*s).wide+gap)*cap;return w-gap*cap;}
    // A word in bent tube, centred at `o` and facing the lens. `id` counts letters
    // on from the first, for the ones that come on in turn; `step` keeps it still.
    static void write(Builder& b,const char* s,V o,float cap,float r,uint32_t id,int step=1,bool down=false,float gap=.26f,float arch=0){
        const int count=int(strlen(s));const float half=width(s,cap,gap)/2;float x=-half;
        for(int i=0;i<count;i++){
            const Glyph g=glyph(s[i]);b.id=id+i*step;
            const P at=down?P{-g.wide*cap/2,(count-1)*cap*.62f-i*cap*1.24f-cap/2}:P{x,-cap/2-arch*sq((x+g.wide*cap/2)/half)};
            for(const auto& line:g.stroke){vector<V> p;for(P q:line)p.push_back(o+V{at.x+q.x*cap,at.y+q.y*cap,0});for(size_t n=0;n<p.size();n++){if(n)b.tube({p[n-1],p[n]},r,r,8);b.ball(p[n],r,8);}}
            x+=(g.wide+gap)*cap;
        }
    }
    // The same on a round of radius R about `o`, reading clockwise about the top. X and Y
    // span the plane it lies in, and `up` turns the middle of the word away from the top.
    static void round(Builder& b,const char* s,V o,V X,V Y,float R,float cap,float r,float up=0,float gap=.26f,bool under=false){
        const float half=width(s,cap,gap)/2;float x=-half;
        for(;*s;s++){
            const Glyph g=glyph(*s);const float mid=x+g.wide*cap/2,a=up+(under?-1:1)*mid/R;const V out=X*sinf(a)+Y*cosf(a),along=(X*cosf(a)-Y*sinf(a))*(under?-1.f:1.f),high=under?out*-1:out;
            for(const auto& line:g.stroke){vector<V> p;for(P q:line)p.push_back(o+out*R+along*((q.x-g.wide/2)*cap)+high*((q.y-.5f)*cap));
                for(size_t n=0;n<p.size();n++){if(n)b.tube({p[n-1],p[n]},r,r,6);b.ball(p[n],r,6);}}
            x+=(g.wide+gap)*cap;
        }
    }
};

inline void World::portal(Builder& b){
    const float w=STAIR,sill=-352;
    b.mat=STONE;b.id=248;
    b.box(-w,w,sill,LINTEL,20,57,.6f);b.box(-w-2,w+2,sill,sill+4,20,66,.6f);
    b.box(-w-1.5f,w+1.5f,LINTEL,LINTEL+13,20,65,.7f);b.box(-w+2,w-2,LINTEL+13,PORTAL-3,20,64,.7f);b.box(-w+14,w-14,PORTAL-3,PORTAL,20,62,.6f);
    for(int e:{-1,1})for(int k=0;k<3;k++){const float x=e*(14.6f+1.9f*k);b.box(x-.6f,x+.6f,sill+4,LINTEL,57,59.4f-.6f*k,.2f);}
    // The door lies upright, so the lathe turns about the way out.
    const V Y=b.Y,Z=b.Z;const float R=12.4f;b.O={0,sill+4+R,0};b.Y=Z;b.Z=Y*-1;
    b.mat=BRASS;b.id=796;b.lathe({{R+2.2f,57},{R+2.2f,60.2f},{R+1.2f,61},{R-.2f,61},{R-.8f,59.4f}},48);
    b.id=797;b.lathe({{R-.6f,58.4f},{R-1.6f,59.6f},{R-3.6f,59.6f},{R-4.2f,58.8f},{5.6f,60.f},{5.0f,61.2f},{4.4f,61.4f},{0,61.4f}},48);
    b.Y=Y;b.Z=Z;
    for(int k=0;k<12;k++){const float a=TAU*(k+.5f)/12;const V u={sinf(a),cosf(a),0};b.mat=BRASS;b.id=797;b.tube({u*5.4f+V{0,0,60.2f},u*(R-3.4f)+V{0,0,59.8f}},.62f,.5f,6);b.id=796;b.ball(u*(R+.7f)+V{0,0,61},.6f,8);}
    b.O={};
    b.mat=BRASS;Letters::write(b,"R",{0,sill+4+R,61.8f},5.4f,.62f,796,0);
    b.mat=PORTHOLE;b.id=1;for(int e:{-1,1})b.ball({e*15.4f,LINTEL-5,61},1.5f,12);
    b.mat=STONE;b.id=248;for(int e:{-1,1})b.box(e*25.5f-7,e*25.5f+7,sill,sill+4.2f,57,68,.4f);
    b.mat=BRASS;b.id=796;for(int e:{-1,1}){b.O={e*25.5f,LINTEL-46,60.6f};b.net(bearer,{-8,-.6f,-4},{8,46.6f,5},.36f);}
    b.O={};
    // A sun comes up over the welcome, and its middle ray points up the shaft.
    b.mat=BRONZE;b.id=0;{vector<P> fan={{0,PORTAL}};for(int k=0;k<=24;k++){const float a=PI*k/24;fan.push_back({15.5f*cosf(a),PORTAL+15.5f*sinf(a)});}b.slab(fan,30,55);}
    b.mat=BRASS;b.id=796;{vector<V> rim;for(int k=0;k<=24;k++){const float a=PI*k/24;rim.push_back({15.8f*cosf(a),PORTAL+15.8f*sinf(a),55});}b.tube(rim,1.f,1.f,8);}
    for(int k=0;k<9;k++){const float a=PI*(k+.5f)/9,g=.085f,l=k==4?20.f:14.6f;b.id=k%2?797:796;b.slab({{3.4f*cosf(a),PORTAL+3.4f*sinf(a)},{l*cosf(a-g),PORTAL+l*sinf(a-g)},{l*cosf(a+g),PORTAL+l*sinf(a+g)}},54,56.4f);}
    b.id=797;b.slab({{0,PORTAL},{4,PORTAL},{2.9f,PORTAL+2.9f},{0,PORTAL+4},{-2.9f,PORTAL+2.9f},{-4,PORTAL}},54,57.2f);
    b.id=796;
    Letters::write(b,"WELCOME TO",{0,LINTEL+19.2f,64.6f},6.8f,.8f,796,0,false,.20f);
    Letters::write(b,"RAPTURE",{0,LINTEL+6.7f,65.6f},9.6f,1.1f,796,0,false,.30f);
}
