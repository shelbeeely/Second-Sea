#pragma once
#include "dive.h"
#include "colossus.h"
// What there is to see on the way down: two depth plates on the rock, the crabs,
// a diver, an arm out of the dark, and in the city three bridges, a colossus,
// four names in neon and a second bathysphere on its rounds. Drawn only in the
// farewell and in the bottle, so the city she passes earlier is left alone.
struct Sights {
    Mesh gauge,quarter,route,word[4],weed,diver,crab[2];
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
    static void write(Builder& b,const char* s,V o,float cap,float r,uint32_t id,int step=1,bool down=false,float gap=.26f,float arch=0){
        const int count=int(strlen(s));const float half=width(s,cap,gap)/2;float x=-half;
        for(int i=0;i<count;i++){
            const Glyph g=glyph(s[i]);b.id=id+i*step;
            const P at=down?P{-g.wide*cap/2,(count-1)*cap*.62f-i*cap*1.24f-cap/2}:P{x,-cap/2-arch*sq((x+g.wide*cap/2)/half)};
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
    // The colossus: a slim figure drawn up to its full height, arms raised and hands
    // joined overhead, before a fan of bronze that springs from its feet. The figure
    // is not ours: see colossus.h.
    void figure(Builder& b){
        const int n=int(std::size(colossus::face));auto at=[](int i){const auto& p=colossus::corner[i];return V{p[0]*.01f,p[1]*.01f,p[2]*.01f};};
        vector<V> flat(n);vector<vector<int>> round(std::size(colossus::corner));
        for(int k=0;k<n;k++){const auto& f=colossus::face[k];const V a=at(f[0]);flat[k]=cross(at(f[1])-a,at(f[2])-a);for(int c:f)round[c].push_back(k);}
        // Shaded smooth where it is rounded, and with an edge where it has one.
        for(int k=0;k<n;k++){
            const auto& f=colossus::face[k];V soft[3];
            for(int c=0;c<3;c++){V s;for(int o:round[f[c]])if(dot(norm(flat[o]),norm(flat[k]))>.74f)s+=flat[o];soft[c]=norm(s);}
            b.smoothTri(at(f[0]),at(f[1]),at(f[2]),soft[0],soft[1],soft[2]);
        }
    }
    void statue(){
        Builder b(quarter);b.mat=CONCRETE;b.id=780;const V at=World::COLOSSUS;
        float y=0;for(P s:{P{64,26},P{54,58},P{45,84},P{37,World::PLINTH}}){b.box(at.x-s.x,at.x+s.x,y,s.y,at.z-s.x,at.z+s.x,1.6f);y=s.y;}
        b.O=at+V{0,World::PLINTH,0};b.k=1.66f;b.yaw(-.13f);b.mat=STATUE;b.id=1;figure(b);b.k=3.3f;
        // The fan: three blades to a side, straight up at first and then thrown wide, each with a lit edge.
        for(int s:{-1,1})for(int k=0;k<3;k++){
            const float x=5.2f+2.7f*k,z=-5.2f-1.0f*k,bend=47.f-6*k,out=9.5f+7.5f*k,up=25.f-7*k;const V dir=norm(V{out,up,0});vector<V> edge;
            auto put=[&](P a,P c,P e,P g){vector<P> f={{s*a.x,a.y},{s*c.x,c.y},{s*e.x,e.y},{s*g.x,g.y}};if(s<0)std::reverse(f.begin(),f.end());b.mat=STATUE;b.id=0;b.slab(f,z-.8f,z);};
            const float w=1.0f+.3f*k;const P n={dir.y*w,-dir.x*w},tip={x+out,bend+up},knee={x,bend};
            put({x-w,0},{x+w,0},{x+w,bend-1},{x-w,bend+1});put({knee.x-w,knee.y+1},{knee.x+w,knee.y-1},tip+n*1.9f,tip-n*1.9f);
            b.mat=GLOW;b.id=0;b.tube({{s*x,1,z+.2f},{s*x,bend,z+.2f},{s*tip.x,tip.y,z+.2f}},.30f,.42f,6);
        }
        b.O={};b.k=1;b.yaw(0);b.mat=GLOW;b.id=0;for(int e:{-1,1})b.ball(at+V{e*30.f,World::PLINTH+3,30},4,10);    // the lamps at its feet
    }
    // Four names, each on a front of its own. They are built about their middle, and
    // `aside` is how far they move over on the roofs when they grow in the bottle.
    struct Sign {const char* text;V at;float cap,r;bool down;float aside;};
    static constexpr Sign SIGNS[4]={
        {"FINLEY",{1014,344,-236},29,2.6f,true,-40},{"BELLA MIA'S",{716,330,-520},31,2.5f,false,-16},
        {"SIR PRIZE",{-34,296,-122},30,2.7f,false,-92},{"FLEET HALL",{-731,352,30},32,2.3f,false,36}};
    static constexpr float GROWN=1.42f;
    enum Gas {OWN,CYAN,GOLD,RED,VIOLET,MINT,IVORY,PINK};           // solid.h has the colours
    enum Enamel {OXBLOOD,ROSE,FAN,NAVY,STEEL,TEAL,SCARLET};
    static vector<P> arc(P o,float rx,float ry,float from,float to,int n){
        vector<P> p;for(int i=0;i<=n;i++){const float a=mix(from,to,float(i)/n);p.push_back({o.x+rx*sinf(a),o.y+ry*cosf(a)});}return p;}       // 0 is up, and round to the right
    void neon(){
        for(int k=0;k<4;k++){
            const Sign& s=SIGNS[k];Builder b(word[k]);
            // A tube bent through these points; the lower the slot the sooner it lights.
            auto tube=[&](const vector<P>& p,Gas gas,int slot,float r,float z){
                b.mat=NEON;b.id=gas*64+k*16+slot;
                for(size_t i=0;i<p.size();i++){if(i)b.tube({{p[i-1].x,p[i-1].y,z},{p[i].x,p[i].y,z}},r,r,7);b.ball({p[i].x,p[i].y,z},r,7);}};
            auto both=[&](vector<P> p,Gas gas,int slot,float r,float z){tube(p,gas,slot,r,z);for(P& q:p)q.x=-q.x;tube(p,gas,slot,r,z);};
            auto board=[&](const vector<P>& p,Enamel e,float z){b.mat=BOARD;b.id=k*16+e;b.slab(p,z-2.5f,z);};
            // A strip between two curves over the same stretch.
            auto strip=[&](float x0,float x1,int n,auto low,auto high,Enamel e,float z){
                b.mat=BOARD;b.id=k*16+e;
                for(int i=0;i<n;i++){const float u=mix(x0,x1,float(i)/n),v=mix(x0,x1,float(i+1)/n);
                    b.quad({u,low(u),z},{v,low(v),z},{v,high(v),z},{u,high(u),z});b.quad({v,low(v),z-2.5f},{u,low(u),z-2.5f},{u,high(u),z-2.5f},{v,high(v),z-2.5f});
                    b.quad({u,high(u),z},{v,high(v),z},{v,high(v),z-2.5f},{u,high(u),z-2.5f});b.quad({v,low(v),z},{u,low(u),z},{u,low(u),z-2.5f},{v,low(v),z-2.5f});}};
            auto closed=[](vector<P> p){p.push_back(p[0]);return p;};
            auto rounded=[&](float w,float lo,float hi,float r){                      // a plate with round corners
                vector<P> p;for(int c=0;c<4;c++){const P o={c<2?w-r:r-w,c==0||c==3?hi-r:lo+r};const vector<P> q=arc(o,r,r,c*PI/2,(c+1)*PI/2,5);p.insert(p.end(),q.begin(),q.end());}
                std::reverse(p.begin(),p.end());return p;};
            const float half=s.down?s.cap*.5f:width(s.text,s.cap,.26f)/2;
            float low=-30,wide=half;
            if(k==0){                                    // a blade like a tower of its own, stepped at the crown and down its sides
                board({{-25,-121},{25,-121},{25,116},{-25,116}},OXBLOOD,-3);board({{-17,116},{17,116},{17,131},{-17,131}},OXBLOOD,-3);board({{-9,131},{9,131},{9,144},{-9,144}},OXBLOOD,-3);
                board({{-35,-121},{35,-121},{35,64},{-35,64}},OXBLOOD,-7);board({{-44,-121},{44,-121},{44,8},{-44,8}},OXBLOOD,-11);
                both({{0,144},{9,144},{9,131},{17,131},{17,116},{25,116},{25,-121}},GOLD,1,1.5f,-1.5f);
                both({{30,64},{35,64},{35,-121}},RED,4,1.3f,-5);both({{39.5f,8},{44,8},{44,-121}},GOLD,7,1.3f,-9);
                for(int i=0;i<3;i++)tube({{-46.f+9*i,-127.f-7*i},{46.f-9*i,-127.f-7*i}},i==1?RED:GOLD,9+i,1.4f,-3);
                tube({{0,144},{0,162}},GOLD,0,1.2f,-3);for(int i=-2;i<=2;i++)tube({P{0,162}+rot(P{0,5},i*.62f),P{0,162}+rot(P{0,i?14.f:18.f},i*.62f)},RED,0,1.1f,-3);
                low=-141;wide=30;
            }else if(k==1){                              // a cartouche of lit glass before an open fan
                const P hinge={0,-30};const int ribs=9;const float R=106,open=1.12f;
                for(int i=0;i<ribs;i++){                  // its leaves, each with a round end
                    const float a=mix(-open,open,float(i)/ribs),c=mix(-open,open,float(i+1)/ribs),m=.5f*(a+c),w=R*sinf((c-a)/2);const P tip=hinge+P{sinf(m),cosf(m)}*(R*cosf((c-a)/2));
                    vector<P> leaf={hinge},edge;for(int j=0;j<=6;j++){const float u=PI*j/6;edge.push_back(tip+rot(P{-cosf(u)*w,sinf(u)*w*.72f},-m));}
                    leaf.insert(leaf.end(),edge.rbegin(),edge.rend());board(leaf,FAN,-12);tube(edge,PINK,10,1.3f,-10);
                }
                for(int i=0;i<=ribs;i++){const float a=mix(-open,open,float(i)/ribs);tube({hinge+P{sinf(a),cosf(a)}*40,hinge+P{sinf(a),cosf(a)}*R},VIOLET,8,1.2f,-10);}
                vector<P> round=arc({},half+24,33,TAU,0,40);round.pop_back();board(round,ROSE,-3);
                tube(arc({},half+24,33,0,TAU,40),VIOLET,1,2.3f,-1.5f);tube(arc({},half+17,27.5f,0,TAU,40),PINK,4,1.0f,-1);
                for(int i=0;i<3;i++){vector<P> fold=arc({0,-14},half*(.86f-.21f*i),36+9.5f*i,PI*.5f+.75f,PI*1.5f-.75f,14);tube(fold,i%2?PINK:VIOLET,9+i,1.4f,-6);}
                low=-34;
            }else if(k==2){                              // three banners one behind the other, and a helm over them
                const float w=half+15;auto bow=[&](float x){return -11*sq(x/w);};
                for(int i=2;i>=0;i--){
                    const float side=w-13*i,up=27+13.5f*i,z=-3-4.f*i;const auto high=[&](float x){return up+bow(x);};const auto under=[&](float x){return (i?0.f:-28.f)+bow(x);};
                    strip(-side,side,16,under,high,NAVY,z);
                    vector<P> line;for(int j=0;j<=16;j++){const float x=mix(-side,side,j/16.f);line.push_back({x,high(x)});}
                    if(!i)for(int j=16;j>=0;j--){const float x=mix(-side,side,j/16.f);line.push_back({x,under(x)});}
                    else{line.insert(line.begin(),{-side,27.f+13.5f*(i-1)+bow(side)});line.push_back({side,27.f+13.5f*(i-1)+bow(side)});}
                    tube(i?line:closed(line),MINT,1+3*i,i?1.5f:1.9f,z+1.5f);
                }
                for(int e:{-1,1}){                       // its ends hang down behind, notched
                    vector<P> t={{e*(w-20),-20},{e*(w+13),-26},{e*(w+7),-41},{e*(w+15),-57},{e*(w-18),-49}};if(e<0)std::reverse(t.begin(),t.end());
                    board(t,NAVY,-9);tube({{e*(w-1),-22},{e*(w+13),-26},{e*(w+7),-41},{e*(w+15),-57},{e*(w-18),-49},{e*(w-20),-32}},MINT,9,1.4f,-7.5f);
                }
                const float y=57;board({{0,y-8},{17,y+2},{19,y+27},{13,y+43},{-13,y+43},{-19,y+27},{-17,y+2}},STEEL,-5);
                both({{0,y-8},{17,y+2},{19,y+27},{13,y+43},{0,y+43}},GOLD,10,1.5f,-3.5f);
                tube({{0,y-6},{0,y+22}},GOLD,11,1.3f,-3.5f);both({{4,y+25},{15,y+27}},IVORY,12,1.7f,-3);
                for(int i=0;i<3;i++)tube(arc({19.f+3*i,y+44},19.f+3*i,15.f+8*i,-PI/2,.35f+.12f*i,8),RED,13+i%2,1.5f,-5);
                low=-30;wide=w;
            }else{                                       // a marquee with the wind in it, the sun coming up behind
                const float w=half+20;
                board(rounded(w,-29,29,16),TEAL,-3);board(rounded(w-26,-59,-25,9),TEAL,-6);
                vector<P> sun=arc({0,24},50,50,PI/2,-PI/2,18);board(sun,TEAL,-9);board({{-76,20},{76,20},{76,41},{-76,41}},TEAL,-7);
                tube(closed(rounded(w,-29,29,16)),CYAN,1,1.9f,-1.5f);
                both({{0,41},{0,41},{76,41},{76,31}},CYAN,4,1.4f,-5);
                tube(arc({0,41},33,33,-PI/2,PI/2,16),GOLD,6,1.6f,-7);tube(arc({0,41},14,14,-PI/2,PI/2,10),RED,5,1.6f,-7);
                for(int i=-3;i<=3;i++){const P d={sinf(i*.44f),cosf(i*.44f)};tube({P{0,41}+d*18,P{0,41}+d*29},GOLD,7,1.2f,-7);tube({P{0,41}+d*38,P{0,41}+d*(i%2?50.f:60.f)},RED,8,1.3f,-7);}
                for(int i=0;i<3;i++){const float x=w+30-19*i,yy=-37-8.f*i;tube({{-x,yy},{x,yy}},CYAN,9+i,1.6f,-3.5f);for(int e:{-1,1}){b.ball({e*x,yy,-3.5f},2.8f,8);}}
                for(int e:{-1,1})for(int i=0;i<3;i++)tube({{e*(w+6),12.f-9*i},{e*(w+34-8*i),12.f-9*i}},i==1?GOLD:RED,12,1.4f,-3);
                b.mat=BOARD;b.id=k*16+SCARLET;const uint32_t red=b.id;b.Z={0,0,.35f};write(b,s.text,{0,0,-2},s.cap,5.6f,red,0);b.Z={0,0,1};
                low=-59;wide=w-26;
            }
            b.mat=NEON;write(b,s.text,{0,k==2?5.5f:0.f,2.2f},s.cap,s.r,uint32_t((k%2?IVORY*64:0)+k*16),1,s.down,.26f,k==2?11*sq(half/(half+15)):0);
            // What holds it up: rails behind it and legs down to the roofs.
            b.mat=IRON;b.id=0;const V o={0,0,-16};
            for(float y:{low+6,low+30})b.tube({o+V{-wide,y,0},o+V{wide,y,0}},1.5f,1.5f,6);
            const int legs=s.down?2:5;for(int i=0;i<legs;i++){const float x=mix(-wide*.94f,wide*.94f,float(i)/(legs-1));b.tube({o+V{x,low+30,0},o+V{x,-s.at.y,0}},1.5f,1.5f,6);
                if(i+1<legs){const float z=mix(-wide*.94f,wide*.94f,float(i+1)/(legs-1));for(float y=low+6;y>-s.at.y+40;y-=58){b.tube({o+V{x,y,0},o+V{z,y-58,0}},.8f,.8f,5);b.tube({o+V{z,y,0},o+V{x,y-58,0}},.8f,.8f,5);}}}
        }
    }
    // The quarter, its names and the other bathysphere. In the bottle the names grow on
    // the roofs as the lens draws off, or nobody could read them at the end.
    void put(vector<Instance>& all,float t,float grow=1)const{
        all.push_back(Instance::turned(quarter));all.push_back(Instance::turned(route));
        for(int k=0;k<4;k++){
            const Sign& s=SIGNS[k];const float f=(grow-1)/(GROWN-1);Instance i=Instance::turned(word[k],s.at+V{s.aside*f,.13f*s.at.y*f,0});
            for(V* v:{&i.x,&i.y,&i.z})*v=*v*(1/grow);
            all.push_back(i);
        }
        if(t>50)all.push_back(round(t));
        for(size_t k=0;k<std::size(WEED);k++){
            Instance i=Instance::turned(weed,{WEED[k].x,-4,WEED[k].y},k*1.7f);const float a=.085f*sinf(t*.8f+k*1.9f)+.04f*sinf(t*1.7f+k),c=cosf(a),q=sinf(a);
            for(V* v:{&i.x,&i.y,&i.z})*v={v->x*c+v->y*q,v->y*c-v->x*q,v->z};
            all.push_back(i);
        }
    }
    // The city has lines of its own, with stops, and other bathyspheres on them,
    // built like ours. This one runs over the low roofs in front of the great bell.
    static constexpr float FIRST=-250,LAST=905;              // from one stop to the other
    static constexpr float JOIN=FIRST+14+75*9.5f;            // where it is when the picture turns out to be a bottle
    static V lane(float x,float side=0,float up=0){const float a=PI*(x-FIRST)/(LAST-FIRST);return{x,250+up,-40-16*sinf(a)-side};}
    void railway(){
        Builder b(route);constexpr float LOW=-26.6f;
        auto along=[&](float z,float y,float r,int sides){vector<V> p;for(int k=0;k<=70;k++)p.push_back(lane(mix(FIRST,LAST,k/70.f),z,LOW+y));b.tube(p,r,r,sides);};
        b.mat=BRASS;b.id=910;for(int k:{-1,1})along(k*9.f,-1.3f,1.35f,6);
        b.mat=IRON;b.id=911;for(int k:{-1,1})along(k*9.f,-4.6f,1.6f,6);along(0,-13,1.7f,6);
        int n=0;for(float x=FIRST;x<LAST-13;x+=13,n++){
            b.mat=IRON;b.id=911;b.tube({lane(x,-12,LOW-3),lane(x,12,LOW-3)},1.1f,1.1f,5);
            for(int k:{-1,1}){b.tube({lane(x,k*9.f,LOW-4.2f),lane(x+6.5f,0,LOW-13)},.8f,.8f,4);b.tube({lane(x+6.5f,0,LOW-13),lane(x+13,k*9.f,LOW-4.2f)},.8f,.8f,4);}
            if(n%6==3){const V p=lane(x,-13.5f,LOW-1.5f);b.tube({lane(x,-11,LOW-3),p},.9f,.9f,4);b.mat=GLOW;b.id=4;b.ball(p+V{0,1.2f,0},1.7f,8);}
        }
        // Piers, where there is room for them between the houses.
        float last=-1e9f;for(float x=FIRST+12;x<=LAST-6;x+=6){
            if(x-last<130)continue;
            const V p=lane(x);bool room=true;for(const World::Block& k:World::plan())if(k.id&&len(P{p.x,p.z}-k.at)<k.half*1.15f+22)room=false;
            if(!room)continue;
            last=x;b.mat=IRON;b.id=911;const float top=p.y+LOW-13;
            auto leg=[&](int k,float y){return V{p.x,y,p.z+k*(8+14*(top-y)/200)};};
            for(int k:{-1,1})b.tube({lane(x,-k*9.f,LOW-4.5f),leg(k,top-4),leg(k,-6)},1.8f,2.6f,6);
            for(float y=top-8;y>30;y-=40)for(int k:{-1,1})b.tube({leg(k,y),leg(-k,y-40)},.9f,.9f,4);
        }
        // A stop at either end: a platform behind the line under a rounded canopy, and
        // over it the sign of the line, a dark disc in a ring of light.
        for(float x:{FIRST,LAST}){
            const V p=lane(x,0,LOW);const float e=x<0?1:-1,a=p.x-8*e,c=p.x+58*e,lo=min(a,c),hi=max(a,c),z=p.z-44;
            b.mat=CONCRETE;b.id=773;b.box(lo,hi,p.y-6,p.y-1,z-18,z+20,.8f);b.box(lo+22,hi-22,-6,p.y-6,z-10,z+10,.8f);
            for(float q:{lo+5,hi-5}){b.mat=IRON;b.id=911;b.tube({{q,p.y-1,z+12},{q,p.y+44,z+12}},1.5f,1.5f,6);}
            b.mat=CONCRETE;b.id=773;b.box(lo-6,hi+6,p.y+44,p.y+48,z-20,z+24,1.4f);b.box(lo+4,hi-4,p.y+48,p.y+52,z-14,z+18,1.4f);
            b.box(lo+2,hi-2,p.y-1,p.y+44,z-18,z-15,.4f);b.mat=GLOW;b.id=4;for(float q=lo+12;q<hi;q+=14)b.ball({q,p.y+41.5f,z+14},1.5f,8);
            const V o={(lo+hi)/2,p.y+72,z+8};b.mat=IRON;b.id=911;b.tube({o+V{0,-20,0},o+V{0,-14,0}},1.6f,1.6f,6);
            vector<V> ring;for(int k=0;k<=36;k++)ring.push_back(o+V{14*sinf(TAU*k/36),14*cosf(TAU*k/36),0});
            b.O=o;b.Y={0,0,1};b.X={1,0,0};b.Z={0,-1,0};b.lathe({{0,-2},{12.4f,-2},{12.4f,1},{0,1}},32);b.O={};b.yaw(0);
            b.mat=GLOW;b.id=4;b.tube(ring,1.5f,1.5f,7);
        }
    }
    // Weed, in clumps that sway from the foot.
    static constexpr P WEED[]={{-352,-60},{-300,-150},{-238,-40},{-420,-170},{-150,-30},{640,-40},{720,-96},{1010,-60}};
    void kelp(){
        Builder b(weed);b.mat=CONCRETE;b.id=780;
        for(int k=0;k<11;k++){
            const float a=k*2.4f,far=5+3.1f*k,tall=96+58*rnd(hash32(k*31u+5)),lean=.5f+.5f*rnd(hash32(k*17u+3));vector<V> p;
            for(int i=0;i<=9;i++){const float u=i/9.f;p.push_back({far*sinf(a)+(9*sinf(u*5+k)+16*lean*u)*u,tall*u,far*cosf(a)+7*sinf(u*4.3f+k*2)*u});}
            b.tube(p,1.7f,.4f,5);
            for(int i=1;i<9;i++)for(int e:{-1,1}){const V o=p[i],q=o+V{e*(13.f-i*.5f),11,(i%2?5.f:-5.f)},m=(o+q)*.5f+V{0,-2.6f,0},t=m+V{0,5.2f,0};b.tri(o,m,q);b.tri(o,q,t);b.tri(o,q,m);b.tri(o,t,q);}
        }
    }
    // It leaves its stop as ours comes down, and in the bottle draws slowly up to the other.
    // `t` is the film's own clock, the same in the bottle.
    Instance round(float t)const{
        const float x=t<64.5f?FIRST+14+75*ramp(54,56,t):JOIN+(LAST-24-JOIN)*(1-expf((64.5f-t)*75/(LAST-24-JOIN)));
        Instance i;i.mesh=&world().pod;i.at=lane(x);i.z=norm(lane(x+1)-lane(x-1));i.x=norm(cross(V{0,1,0},i.z));i.y=cross(i.z,i.x);return i;
    }
    Sights(){
        plates();crabs();suit();statue();railway();kelp();neon();
        Builder b(quarter);
        bridge(b,{-1000,212,-36},{-570,212,-52},34,92,20);
        bridge(b,{694,196,-196},{1046,204,-248},30,84,18);
        bridge(b,{82,212,-846},{-186,220,-694},-26,76,16);
        for(Mesh* m:{&gauge,&quarter,&route,&word[0],&word[1],&word[2],&word[3],&weed,&diver,&crab[0],&crab[1]})m->build();
    }
};
inline const Sights& sights(){static const Sights s;return s;}
