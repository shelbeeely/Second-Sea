#pragma once
#include "dive.h"
// What there is to see on the way down: two depth plates on the rock, the crabs,
// a diver, an arm out of the dark, and in the city three bridges, the keeper with
// his lantern, four names in neon and a submersible on its rounds. Drawn only in
// the farewell and in the bottle, so the city she passes earlier is left alone.
struct Sights {
    Mesh gauge,quarter,word[4],sub,diver,crab[2];
    // An alphabet of single strokes, as a glass-bender would lay them out. One
    // unit high; only the letters the film needs.
    struct Glyph {float wide;vector<vector<P>> stroke;};
    static Glyph glyph(char ch){
        auto arc=[](P o,float rx,float ry,float from,float to,int n){vector<P> p;for(int i=0;i<=n;i++){const float a=mix(from,to,float(i)/n);p.push_back({o.x+rx*cosf(a),o.y+ry*sinf(a)});}return p;};
        auto join=[](vector<P> a,const vector<P>& b){a.insert(a.end(),b.begin(),b.end());return a;};
        const float q=PI/2;
        switch(ch){
            case 'A':return{.66f,{{{0,0},{.33f,1},{.66f,0}},{{.13f,.36f},{.53f,.36f}}}};
            case 'B':return{.56f,{join(join({{0,0},{0,1},{.28f,1}},arc({.28f,.77f},.24f,.23f,q,-q,8)),{{0,.54f}}),join(arc({.30f,.27f},.26f,.27f,q,-q,8),{{0,0}})}};
            case 'E':return{.52f,{{{.52f,1},{0,1},{0,0},{.52f,0}},{{0,.54f},{.42f,.54f}}}};
            case 'F':return{.52f,{{{0,0},{0,1},{.52f,1}},{{0,.54f},{.42f,.54f}}}};
            case 'H':return{.60f,{{{0,0},{0,1}},{{.60f,0},{.60f,1}},{{0,.54f},{.60f,.54f}}}};
            case 'I':return{.02f,{{{0,0},{0,1}}}};
            case 'L':return{.50f,{{{0,1},{0,0},{.50f,0}}}};
            case 'M':return{.78f,{{{0,0},{.06f,1},{.39f,.26f},{.72f,1},{.78f,0}}}};
            case 'N':return{.62f,{{{0,0},{0,1},{.62f,0},{.62f,1}}}};
            case 'O':return{.76f,{arc({.38f,.5f},.38f,.5f,q,q+TAU,22)}};
            case 'P':return{.54f,{join(join({{0,0},{0,1},{.28f,1}},arc({.28f,.74f},.26f,.26f,q,-q,8)),{{0,.48f}})}};
            case 'R':return{.58f,{join(join({{0,0},{0,1},{.28f,1}},arc({.28f,.74f},.26f,.26f,q,-q,8)),{{0,.48f}}),{{.26f,.48f},{.58f,0}}}};
            case 'S':return{.54f,{join(arc({.28f,.75f},.25f,.25f,.35f,q*2.9f,10),arc({.27f,.26f},.27f,.26f,q*.95f,-q*1.85f,11))}};
            case 'T':return{.60f,{{{0,1},{.60f,1}},{{.30f,1},{.30f,0}}}};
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
    static void write(Builder& b,const char* s,V o,float cap,float r,uint32_t id,int step=1,bool down=false,float gap=.26f){
        const int count=int(strlen(s));float x=-width(s,cap,gap)/2;
        for(int i=0;i<count;i++){
            const Glyph g=glyph(s[i]);b.id=id+i*step;
            const P at=down?P{-g.wide*cap/2,(count-1)*cap*.62f-i*cap*1.24f-cap/2}:P{x,-cap/2};
            for(const auto& line:g.stroke){vector<V> p;for(P q:line)p.push_back(o+V{at.x+q.x*cap,at.y+q.y*cap,0});for(size_t n=0;n<p.size();n++){if(n)b.tube({p[n-1],p[n]},r,r,8);b.ball(p[n],r,8);}}
            x+=(g.wide+gap)*cap;
        }
    }
    // ---- On the rock ------------------------------------------------------
    // The lamps over each plate come on as the bathysphere comes down to it.
    static constexpr V PLATE[2]={{152,-585,202},{158,-662,210}};
    void plates(){
        Builder b(gauge);const char* text[]={"10 FATHOMS","18 FATHOMS"};
        for(int k=0;k<2;k++){
            const V o=PLATE[k];const float w=100,h=19.5f;
            b.mat=GAUGE;b.id=2+k;b.box(o.x-w,o.x+w,o.y-h,o.y+h,o.z-4,o.z,.8f);
            b.mat=BRASS;b.id=0;b.tube({o+V{-w,-h,0},o+V{w,-h,0},o+V{w,h,0},o+V{-w,h,0},o+V{-w,-h,0}},1.7f,1.7f,6);
            b.mat=GAUGE;write(b,text[k],o+V{0,0,2.2f},23.5f,2.0f,k,0,false,.22f);
            b.mat=IRON;b.id=0;
            for(float x:{-.8f,-.27f,.27f,.8f}){b.tube({o+V{x*w,h*.6f,-3},o+V{x*w*.7f,h*.6f,-120}},2.2f,2.2f,6);b.tube({o+V{x*w,-h*.6f,-3},o+V{x*w*.7f,h*.6f,-110}},1.5f,1.5f,6);}
            for(float x:{-.62f,0.f,.62f}){                       // hooded lamps on swan necks
                b.mat=IRON;b.id=0;b.tube({o+V{x*w,h,-2},o+V{x*w,h+9,3},o+V{x*w,h+11,10},o+V{x*w,h+7,14}},1.1f,1.1f,6);
                b.mat=GAUGE;b.id=4+k;b.ball(o+V{x*w,h+5,14.5f},2.5f,8);
            }
        }
    }
    void crabs(){
        for(int pose=0;pose<2;pose++){
            Builder b(crab[pose]);b.mat=HULLRED;b.id=40;
            b.net([](V p){const float shell=sdf::ellipsoid(p-V{0,0,-1},{12.5f,5.6f,9.2f});return sdf::carve(shell,-(p.y+3.2f),1.5f)+.25f*sinf(p.x*1.1f)*sinf(p.z*1.2f);},{-14,-7,-12},{14,7,10},.75f);
            for(int s:{-1,1}){
                for(int i=0;i<4;i++){
                    const float z=5-4.2f*i,lift=(i+pose+(s>0))%2?3.2f:0,reach=1-.10f*abs(i-1.5f),sway=(i+pose)%2?1.8f:-1.8f;
                    b.tube({{s*9.f,0,z},{s*17.f*reach,7+lift,z*1.5f+sway*.4f},{s*22.f*reach,2+lift,z*1.9f+sway*.8f},{s*25.f*reach,-6+lift,z*2.1f+sway}},1.7f,.55f,6);
                }
                // The claws, held out in front.
                const float up=pose?2.5f:0;const V a={s*10.f,0,6},e={s*17.f,2+up,11},w={s*13.f,4+up,17};
                b.tube({a,e,w},1.8f,2.2f,7);
                b.tube({w,w+V{s*1.5f,1,5},w+V{-s*2.5f,1,9}},2.9f,.6f,7);b.tube({w,w+V{-s*3.5f,.5f,3.5f},w+V{-s*4.5f,1,8}},1.9f,.5f,6);
                b.mat=BRASS;b.tube({{s*3.f,4,7},{s*3.8f,8,8.5f}},.6f,.6f,5);b.ball({s*3.8f,8.6f,8.7f},1.3f,8);b.mat=HULLRED;
            }
        }
    }
    struct Perch {V at;float turn,size;};
    static const vector<Perch>& ledge(){
        // Tops of the columns beside the line, about Dive::CRABS.
        static const vector<Perch> p={{{-54,-655,166},.35f,1.05f},{{-117,-689,139},-.45f,1.15f},{{-93,-624,139},.25f,.95f},{{-38,-608,153},-.3f,.85f}};
        return p;}
    // Lit up, they shift sideways, stop, and shift again.
    void perched(vector<Instance>& all,float t)const{
        int k=0;for(const Perch& p:ledge()){
            const float at=47.1f+.13f*(k*5%6),q=t-at,go=ss(0,.35f,q)+ss(.8f,1.1f,q)+ss(1.5f,1.9f,q);
            const bool run=(q>0&&q<.35f)||(q>.8f&&q<1.1f)||(q>1.5f&&q<1.9f);
            Instance i=Instance::turned(crab[run&&fract(q*7)>.5f],p.at+V{(k%2?1:-1)*3.2f*go,4.8f*p.size,1.2f*go},p.turn+.12f*go*(k%2?1:-1));
            for(V* v:{&i.x,&i.y,&i.z})*v=*v*(1/p.size);     // measured in shorter steps, a crab is larger
            all.push_back(i);k++;
        }
    }
    // ---- In open water ----------------------------------------------------
    void suit(){
        Builder b(diver);b.mat=GLOW;b.id=3;
        auto body=[](V p){
            using namespace sdf;
            float d=ellipsoid(p-V{0,30,0},{7.6f,10.5f,6.2f});
            for(int s:{-1,1}){
                d=blend(d,capsule(p,{s*3.6f,22,0},{s*5.f,10,1.5f},3.8f,3.2f),3);d=blend(d,capsule(p,{s*5.f,10,1.5f},{s*5.6f,1,-1},3.2f,2.8f),2);
                d=blend(d,slab(p-V{s*5.8f,-1.2f,1.2f},{2.9f,2,4.6f},1),1.2f);
                d=blend(d,capsule(p,{s*7.f,36,0},{s*13.f,28,1},3,2.5f),2.5f);d=blend(d,capsule(p,{s*13.f,28,1},{s*15.5f,19.5f+4*s,5},2.5f,2.2f),2);
            }
            d=blend(d,slab(p-V{0,31,-7},{4.6f,7,2.6f},1.5f),1.5f);                      // the air on its back
            d=blend(d,sqrtf(dot(p-V{0,46,0},p-V{0,46,0}))-7.2f,1.4f);                   // the helmet
            return min(d,max(abs(p.y-39.6f)-.9f,sqrtf(p.x*p.x+p.z*p.z)-7.4f));};
        b.net(body,{-21,-5,-12},{21,55,11},.62f);
        b.id=2;b.ball({0,46.4f,3.2f},5,14);b.ball({3.6f,33,6.2f},1.4f,8);
        b.id=7;for(int k=0;k<7;k++)b.ball({2+3*sinf(k*2.4f),58+k*8.5f+2*sinf(k*5.f),-4},.8f+.16f*k,7);
    }
    static constexpr float SINKS=47;
    bool sinking(float t)const{return t>SINKS-1&&t<56;}
    Instance sink(float t)const{return Instance::turned(diver,{-538+9*sinf(t*.7f),-470-58*(t-SINKS),70},.35f*sinf(t*.5f),.07f*sinf(t*1.3f));}
    // An arm out of the dark under the line. It feels its way up to the window,
    // draws across the glass and lets go. Built afresh for every frame.
    static constexpr float REACH=57.7f,TOUCH=59.2f,LEAVE=60.7f,GONE=62.2f;
    static bool reaching(float t){return t>REACH&&t<GONE;}
    static void arm(Mesh& m,const Dive& d,float t){
        const float q=ss(REACH,TOUCH,t)*ss(GONE,LEAVE,t),hull=26.2f;
        const V root={128+4*sinf(t),-960,352},rest={138+9*sinf(t*1.7f),-868+7*sinf(t*2.3f),362};
        const float low=-1.15f+.30f*ss(TOUCH,LEAVE,t),high=.75f+.55f*ss(TOUCH-.3f,LEAVE,t);      // where on the round it lies
        vector<V> path;vector<float> r;
        auto cling=[&](float a,float thick){return d.at+(d.z*cosf(a)+d.y*sinf(a))*(hull+thick)+d.x*(3*sinf(a*2+t));};
        const V in=mix(rest,cling(low,3.8f),q),away=norm(d.z*1.0f+V{0,-.8f,0}),bend={26+9*sinf(t*1.3f),96,8};
        const int N=22,K=11;
        for(int i=0;i<N;i++){const float u=float(i)/N,v=1-u;const V a=root,b=root+bend,c=in+away*(52-18*(1-q));
            path.push_back(a*(v*v*v)+b*(3*v*v*u)+c*(3*v*u*u)+in*(u*u*u)+V{3.5f*sinf(u*9-t*3),0,3*cosf(u*7-t*2.4f)}*(4*u*v));}
        for(int i=0;i<=K;i++){const float u=float(i)/K,thick=mix(3.8f,1.0f,u);const V on=cling(mix(low,high,u),thick);
            const float curl=u*4.4f;const V loose=in+V{-11*sinf(curl),13*(1-cosf(curl))*.8f+5*u,4*u};path.push_back(mix(loose,on,q));}
        const int n=int(path.size());for(int i=0;i<n;i++)r.push_back(mix(11.f,.9f,powf(float(i)/(n-1),.85f)));
        for(int i=0;i<n;i++){const V o=path[i]-d.at;const float far=sqrtf(dot(o,o)),least=hull+r[i];if(far<least)path[i]=d.at+o*(least/far);}   // it slides off, never through
        Builder b(m);b.mat=SKIN;b.id=0;
        for(int i=1;i<n;i++)b.tube({path[i-1],path[i]},r[i-1],r[i],10);
        for(int i=1;i<n-1;i++)b.ball(path[i],r[i]*.995f,10);
        b.id=1;for(int i=3;i<n-1;i++){const V along=norm(path[i+1]-path[i-1]);V face=norm(d.at-path[i]);face=norm(face-along*dot(face,along));const V side=cross(along,face);
            for(int s:{-1,1})b.ball(path[i]+face*(r[i]*.80f)+side*(s*r[i]*.42f),r[i]*.34f,7);}
        m.build();
    }
    // ---- In the city ------------------------------------------------------
    static void bridge(Builder& b,V a,V c,float bow,float rise,int n){
        const V along=c-a,side=norm(V{-along.z,0,along.x});
        auto deck=[&](float u,float x,float y){const float f=4*u*(1-u);return mix(a,c,u)+side*(bow*f+x)+V{0,7*f+y,0};};
        auto run=[&](float x,float y,float r){vector<V> p;for(int i=0;i<=n;i++)p.push_back(deck(float(i)/n,x,y));b.tube(p,r,r,6);};
        b.mat=CONCRETE;b.id=771;
        for(int i=0;i<n;i++){const float u=float(i)/n,v=float(i+1)/n;for(int f:{0,1}){const float y=f?0:-4;V p[]={deck(u,-9,y),deck(v,-9,y),deck(v,9,y),deck(u,9,y)};f?b.quad(p[0],p[1],p[2],p[3]):b.quad(p[3],p[2],p[1],p[0]);}}
        for(int s:{-1,1}){
            b.mat=IRON;b.id=0;run(s*9.f,1,2.0f);run(s*9.f,-13,1.8f);
            for(int i=0;i<n;i++)b.tube({deck(float(i)/n,s*9.f,i%2?1.f:-13.f),deck(float(i+1)/n,s*9.f,i%2?-13.f:1.f)},.9f,.9f,5);
            // The arch rides over the deck and carries it.
            vector<V> top;for(int i=0;i<=n;i++){const float u=float(i)/n;top.push_back(deck(u,s*9.f,-6+rise*4*u*(1-u)));}
            b.tube(top,3.2f,3.2f,8);for(int i=2;i<n-1;i++)b.tube({deck(float(i)/n,s*9.f,0),top[i]},.7f,.7f,5);
            b.mat=GLOW;b.id=0;for(int i=1;i<n;i+=2)b.ball(deck(float(i)/n,s*10.f,6),1.9f,8);
        }
        for(V p:{a,c}){                                              // stepped pylons, each with a lamp
            const float h=p.y+rise*.62f;b.mat=CONCRETE;b.id=772;
            b.box(p.x-17,p.x+17,0,h*.72f,p.z-17,p.z+17,1.2f);b.box(p.x-12.5f,p.x+12.5f,h*.72f,h*.90f,p.z-12.5f,p.z+12.5f,1.2f);b.box(p.x-8,p.x+8,h*.90f,h,p.z-8,p.z+8,1);
            b.mat=GLOW;b.id=0;b.ball(p+V{0,h-p.y+6,0},4.2f,10);
        }
    }
    // The keeper: robe like a fluted column, a lantern held up over the roofs.
    void keeper(){
        Builder b(quarter);b.mat=CONCRETE;b.id=780;
        float y=0;for(P s:{P{54,26},P{46,62},P{38,92},P{32,112}}){b.box(World::KEEPER.x-s.x,World::KEEPER.x+s.x,y,s.y,World::KEEPER.z-s.x,World::KEEPER.z+s.x,1.6f);y=s.y;}
        b.O=World::KEEPER+V{0,112,0};b.k=2.25f;b.yaw(-.16f);b.mat=STATUE;b.id=0;
        b.net([](V p){
            using namespace sdf;
            const float turn=atan2f(p.x,p.z),low=ss(66,8,p.y);
            V r=p;const float swell=1+.085f*cosf(turn*13)*low;r.x/=swell;r.z/=swell;
            float d=capsule({r.x*.86f,r.y,r.z},{0,-6,0},{0,58,0},17.5f,9.2f);
            d=blend(d,ellipsoid(p-V{0,68,0},{13,15,8.6f}),7);
            for(int s:{-1,1})d=blend(d,ellipsoid(p-V{s*11.5f,76,-.5f},{5.6f,5,5.4f}),5);
            // The cloak falls behind, wider than the robe.
            const float f=ss(82,0,p.y);d=blend(d,slab({p.x,p.y-38,p.z+7+4*f+1.1f*cosf(p.x*.9f)},{mix(11.5f,25.f,f),42,2.6f},1.8f),4);
            d=blend(d,capsule(p,{0,80,0},{0,87,.6f},4.3f,3.6f),2.5f);
            d=blend(d,ellipsoid(p-V{0,93.5f,1.2f},{5.2f,7,6}),1.6f);
            d=blend(d,ellipsoid(p-V{0,96.5f,-.4f},{6.9f,5.6f,7}),1.2f);                 // a sou'wester
            d=min(d,ellipsoid(p-V{0,94.4f,-1.6f},{8.6f,1.5f,9.4f}));
            d=blend(d,capsule(p,{0,94.6f,6.6f},{0,91.2f,8.6f},.8f,1.3f),.8f);            // nose, brow, beard
            d=blend(d,capsule(p,{-3.2f,95.2f,6.2f},{3.2f,95.2f,6.2f},.9f,.9f),.7f);
            d=blend(d,ellipsoid(p-V{0,86.2f,5.4f},{4.0f,5.6f,3.0f}),1.2f);
            d=blend(d,capsule(p,{12.5f,77,0},{18.5f,90,3},4.6f,3.9f),3);d=blend(d,capsule(p,{18.5f,90,3},{15.5f,108,6},3.8f,2.8f),2.4f);
            d=blend(d,capsule(p,{-12.5f,76,0},{-17,60,4},4.5f,3.8f),3);d=blend(d,capsule(p,{-17,60,4},{-6,54,11.5f},3.7f,2.8f),2.4f);
            return min(d,capsule(p,{-5,66,12.5f},{-5,40,12.5f},2.2f,2.2f));},{-28,-1,-18},{28,114,20},.62f);
        const V l={15.2f,113,6.4f};b.mat=BRASS;b.lathe({{.8f,-3},{4.6f,-2},{4.6f,0},{4.2f,.4f}},12,l);b.lathe({{4.8f,10},{4.8f,11.4f},{1.2f,15.5f},{.6f,18}},12,l);
        for(int k=0;k<6;k++){const float a=TAU*k/6;b.tube({l+V{4.2f*cosf(a),0,4.2f*sinf(a)},l+V{4.2f*cosf(a),10,4.2f*sinf(a)}},.42f,.42f,5);}
        b.mat=GLOW;b.id=1;b.lathe({{.1f,.5f},{3.2f,1.5f},{3.6f,5},{3.0f,9},{.1f,10}},12,l);
    }
    struct Sign {const char* text;V at;float cap,r;bool down;};
    static constexpr Sign SIGNS[4]={
        {"FINLEY",{1022,330,-242},29,2.7f,true},{"BELLA MIA'S",{694,292,-520},31,2.9f,false},
        {"SIR PRIZE",{-30,292,-122},28,2.5f,false},{"FLEET HALL",{-778,318,-34},31,2.7f,false}};
    void neon(){
        int k=0;for(const Sign& s:SIGNS){
            Builder b(word[k]);b.mat=NEON;b.id=0;write(b,s.text,s.at,s.cap,s.r,uint32_t(k*16),1,s.down);
            // What holds it up: rails behind the letters and legs down to the roofs.
            b.mat=IRON;b.id=0;const float w=s.down?s.cap*.52f:width(s.text,s.cap,.26f)/2+8,h=s.down?6*s.cap*.62f+6:s.cap*.5f+7;const V o=s.at-V{0,0,6};
            for(float y:{-h,h})b.tube({o+V{-w,y,0},o+V{w,y,0}},1.5f,1.5f,6);
            if(s.down)for(float x:{-w,w})b.tube({o+V{x,-h,0},o+V{x,h,0}},1.5f,1.5f,6);
            else b.tube({o+V{-w,0,0},o+V{w,0,0}},1.0f,1.0f,6);
            if(s.down)for(float y=-h*.8f;y<=h*.8f;y+=h*.4f)b.tube({o+V{0,y,0},o+V{34,y,-30}},1.4f,1.4f,6);
            else{const int legs=5;for(int i=0;i<legs;i++){const float x=mix(-w*.94f,w*.94f,float(i)/(legs-1));b.tube({o+V{x,h,0},o+V{x,-s.at.y,0}},1.5f,1.5f,6);
                if(i+1<legs){const float z=mix(-w*.94f,w*.94f,float(i+1)/(legs-1));for(float y=-h;y>-s.at.y+40;y-=58){b.tube({o+V{x,y,0},o+V{z,y-58,0}},.8f,.8f,5);b.tube({o+V{z,y,0},o+V{x,y-58,0}},.8f,.8f,5);}}}}
            k++;
        }
    }
    void boat(){
        Builder b(sub);b.X={0,0,1};b.Y={1,0,0};b.Z={0,1,0};          // its long way is +X, nose first
        b.mat=BRONZE;b.id=905;
        b.lathe({{1.5f,-50},{4,-48},{7.5f,-40},{12.5f,-25},{15.6f,-6},{16,8},{15,22},{13.2f,29}},26);
        b.mat=BRASS;b.id=0;for(float x:{-25.f,-6.f,10.f,29.f}){const float r=x<-20?12.9f:x<0?16.1f:x<20?16.3f:13.7f;b.lathe({{r-.8f,x-1.1f},{r,x-1.1f},{r,x+1.1f},{r-.8f,x+1.1f}},26);}
        b.mat=GLOW;b.id=4;b.lathe({{12.6f,29.5f},{11.4f,34},{8.4f,38.4f},{4.4f,41},{.1f,42}},20);
        b.mat=IRON;for(int k=0;k<6;k++){const float a=TAU*k/6;vector<V> p;for(P q:{P{13,29},P{12,34},P{8.9f,38.8f},P{4.6f,41.6f},P{.6f,42.6f}})p.push_back({q.x*cosf(a),q.y,q.x*sinf(a)});b.tube(p,.7f,.7f,5);}
        b.X={1,0,0};b.Y={0,1,0};b.Z={0,0,1};
        b.mat=BRONZE;b.id=905;b.lathe({{7.4f,11},{7,20},{6.4f,24},{3,26},{.2f,26.4f}},18,{1,0,0});
        b.mat=IRON;b.id=0;b.tube({{-3,24,0},{-3,37,0},{1.5f,38.5f,0}},.8f,.8f,6);
        b.mat=GLOW;b.id=4;for(int s:{-1,1}){for(float x:{-17.f,-6.f,5.f,16.f})b.ball({x,2.5f,s*(x<-10?13.2f:15.f)},2.3f,10);b.ball({1.f+3,18,s*6.2f},1.5f,8);}
        b.id=5;b.ball({38,-10,0},2.7f,12);b.id=6;b.ball({-3,38.6f,0},1.3f,8);
        b.mat=BRONZE;b.id=905;b.slab({{-44,0},{-30,3},{-41,21},{-52,23},{-53,3}},-1.1f,1.1f);b.slab({{-44,0},{-53,-3},{-52,-19},{-43,-18},{-31,-3}},-1.1f,1.1f);
        b.Y={0,0,1};b.Z={0,-1,0};for(int s:{-1,1}){vector<P> f={{-42,s*4.f},{-30,s*5.f},{-41,s*22.f},{-51,s*23.f},{-52,s*4.f}};if(s<0)std::reverse(f.begin()+1,f.end());b.slab(f,-1,1);}
        b.Y={0,1,0};b.Z={0,0,1};b.mat=IRON;for(int s:{-1,1})b.tube({{-26,-15,s*7.f},{24,-15.5f,s*7.f}},1.6f,1.6f,7);
        b.mat=BRASS;for(int k=0;k<4;k++){const float a=TAU*k/4+.4f;b.tube({{-52,0,0},{-53.5f,5*cosf(a),5*sinf(a)},{-52.5f,10*cosf(a),10*sinf(a)}},2.2f,1.0f,6);}
    }
    // The quarter, its names and the submersible. The bottle is narrower than the
    // view, so it keeps the two names that fit.
    void put(vector<Instance>& all,float t,bool kept)const{
        all.push_back(Instance::turned(quarter));
        for(int k=0;k<4;k++)if(!kept||k==1||k==2)all.push_back(Instance::turned(word[k]));
        if(t>50)all.push_back(round(t));
    }
    // On its rounds: out from behind the rock, over the roofs, then about the great
    // bell on the side away from the rock, which in the bottle stands close to it.
    // `t` is the film's own clock, the same in the bottle, where it takes its time
    // and so never comes round to the rock again.
    Instance round(float t)const{
        const float R=360,on=t-.7f*ramp(68,71,t),s=100*(on-61.6f),y=420+9*(on-56)+4*sinf(t*.8f);Instance i;i.mesh=&sub;
        const V c={World::HEART.x,y,World::HEART.y};V go;
        if(s<0){i.at=c+V{s,0,R};go={1,0,0};}
        else{const float a=s/R;i.at=c+V{R*sinf(a),0,R*cosf(a)};go={cosf(a),0,-sinf(a)};}
        i.x=norm(go+V{0,.09f,0});i.z=norm(cross(i.x,V{0,1,0}));i.y=cross(i.z,i.x);return i;
    }
    Sights(){
        plates();crabs();suit();boat();keeper();neon();
        Builder b(quarter);
        bridge(b,{-1000,212,-36},{-570,212,-52},34,92,20);
        bridge(b,{694,196,-196},{1046,204,-248},30,84,18);
        bridge(b,{82,212,-846},{-186,220,-694},-26,76,16);
        for(Mesh* m:{&gauge,&quarter,&word[0],&word[1],&word[2],&word[3],&sub,&diver,&crab[0],&crab[1]})m->build();
    }
};
inline const Sights& sights(){static const Sights s;return s;}
