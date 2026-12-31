#pragma once
#include "neon.h"
#include "dive.h"
#include "landmarks.h"
#include "entrance.h"
#include "colossus.h"
// What there is to see on the way down: two depth plates on the rock, the crabs,
// a diver, an arm out of the dark, and in the city its landmarks, a colossus,
// four names in neon and a second bathysphere on its rounds. Drawn only in the
// farewell, so the city she passes earlier is left alone.
struct Sights : Letters {
    Mesh gauge,mouth,quarter,north,route,word[4],weed,diver,crab[2];
    // ---- On the rock ------------------------------------------------------
    // The lamps over each plate come on as the bathysphere comes down to it.
    static constexpr V PLATE[2]={{140,-585,202},{140,-662,210}};
    void plates(){
        Builder b(gauge);const char* text[]={"10 FATHOMS","18 FATHOMS"};
        for(int k=0;k<2;k++){
            const V o=PLATE[k];const float w=92,h=18.5f;
            b.mat=GAUGE;b.id=2+k;b.box(o.x-w,o.x+w,o.y-h,o.y+h,o.z-4,o.z,.8f);
            b.mat=BRASS;b.id=0;b.tube({o+V{-w,-h,0},o+V{w,-h,0},o+V{w,h,0},o+V{-w,h,0},o+V{-w,-h,0}},1.7f,1.7f,6);
            b.mat=GAUGE;write(b,text[k],o+V{0,0,2.2f},22.f,1.9f,k,0,false,.21f);
            b.mat=IRON;b.id=0;
            for(float x:{-.8f,-.27f,.27f,.8f}){b.tube({o+V{x*w,h*.6f,-3},o+V{x*w*.7f,h*.6f,-120}},2.2f,2.2f,6);b.tube({o+V{x*w,-h*.6f,-3},o+V{x*w*.7f,h*.6f,-110}},1.5f,1.5f,6);}
            b.tube({o+V{w*.56f,h*.6f,-120},{96,o.y+h*.6f,52}},2.6f,2.6f,6);b.tube({o+V{-w*.56f,h*.6f,-120},o+V{w*.56f,h*.6f,-120}},2.f,2.f,6);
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
        // On the first two rings of the shaft, about Dive::CRABS.
        static const vector<Perch> p={{{-42,-664,122},.35f,.76f},{{-90,-664,79},-.45f,.82f},{{-80,-612,88},.25f,.70f},{{-36,-612,118},-.3f,.62f}};
        return p;}
    // Lit up, they shift sideways, stop, and shift again.
    void perched(vector<Instance>& all,float t)const{
        int k=0;for(const Perch& p:ledge()){
            const float at=45.4f+.13f*(k*5%6),q=t-at,go=ss(0,.35f,q)+ss(.8f,1.1f,q)+ss(1.5f,1.9f,q);
            const bool run=(q>0&&q<.35f)||(q>.8f&&q<1.1f)||(q>1.5f&&q<1.9f);
            Instance i=Instance::turned(crab[run&&fract(q*7)>.5f],p.at+V{(k%2?1:-1)*3.2f*go,4.8f*p.size,1.2f*go},p.turn+.12f*go*(k%2?1:-1));
            for(V* v:{&i.x,&i.y,&i.z})*v=*v*(1/p.size);     // measured in shorter steps, a crab is larger
            all.push_back(i);k++;
        }
    }
    // ---- In open water ----------------------------------------------------
    static constexpr float DIVER=.52f;                      // under three metres to the top of the helmet
    void suit(){
        Builder b(diver);b.mat=GLOW;b.id=3;b.k=DIVER;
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
    // A giant squid, eighteen metres of it with its tentacles. It comes up out of the dark arms first, looks the bathysphere over with
    // its arms about the window, lets go, and is off tail first on a spiral that winds down into the haze. All of
    // it lies along one line in the water: that is why it swirls, and nothing of it is ever lost on the way.
    // `q` counts seconds from the touch. Built afresh for every frame.
    static constexpr float TOUCH=45.75f,HELD=.85f,COMES=-4.2f,GONE=6.6f;
    // From below, on the side the bathysphere leaves behind it, so that nothing of either goes through the other.
    inline static const V BELOW{.512f,-.742f,.432f};
    static bool prowling(float q){return q>COMES&&q<GONE;}
    // It comes to `at` from the side of `from` and lets go at `off`. With `hold` it lies on a hull of that size,
    // without it stays clear with its arms open.
    static void squid(Mesh& m,V at,V off,V from,float hull,bool hold,float q){
        constexpr float STEP=3;constexpr int BACK=50,AHEAD=300;
        const float grip=ss(-.75f,0,q)*ss(HELD+.75f,HELD-.05f,q),free=ss(HELD-.1f,HELD+.9f,q);
        const V home=mix(at,off,free);
        // Where its head is on the line, counted from the middle of what it came for.
        const float come=sq(clamp(-q/-COMES)),away=max(0.f,q-HELD+.1f)/(GONE-HELD),near=hull+(hold?10.f:26.f);
        const float head=near+440*come+840*away*away*(1.55f-.55f*away)+3*sinf(q*7)*free*(1-away);
        // The line: straight at first, then round and round, and down. It winds tighter once it is on its way.
        vector<V> line(BACK+AHEAD+1);
        {const float turn=atan2f(from.z,from.x),dip=asinf(from.y),wind=mix(.35f,1.f,ss(-1.f,.4f,q));V p=home-from*(BACK*STEP);float angle=turn;
        for(int i=0;i<int(line.size());i++){
            const float s=(i-BACK)*STEP;line[i]=p;angle+=STEP*wind/44*ss(hull+30,hull+150,s);
            p+=V{cosf(dip)*cosf(angle),sinf(dip),cosf(dip)*sinf(angle)}*STEP;
        }}
        auto on=[&](float s){const float x=clamp(s/STEP+BACK,0,line.size()-1.001f);const int i=int(x);return mix(line[i],line[i+1],x-i);};
        struct Frame {V o,t,a,b;};
        auto frame=[&](float s){Frame f;f.o=on(s);f.t=norm(on(s+2)-on(s-2));f.a=norm(cross(V{.05f,1,.02f},f.t));f.b=cross(f.t,f.a);return f;};
        auto round=[](const Frame& f,float a){return f.a*cosf(a)+f.b*sinf(a);};
        Builder b(m);b.mat=SKIN;
        // `from` and `to` say where along its body the rows lie, so that what is drawn on it goes with it. `ring`: the last column is the first.
        auto skin=[&](int rows,int cols,const std::function<V(int,int)>& at,float from=1,float to=60,bool ring=true){
            vector<V> p((rows+1)*(cols+1));for(int i=0;i<=rows;i++)for(int j=0;j<=cols;j++)p[i*(cols+1)+j]=at(i,j);
            auto P_=[&](int i,int j){return p[std::clamp(i,0,rows)*(cols+1)+(ring?(j+cols)%cols:std::clamp(j,0,cols))];};
            auto T=[&](int i,int j){return P{mix(from,to,float(i)/rows),float(j)/cols};};
            auto N=[&](int i,int j){const V u=P_(i+1,j)-P_(i-1,j),v=P_(i,j+1)-P_(i,j-1),n=cross(v,u);return n/(sqrtf(dot(n,n))+1e-9f);};
            for(int i=1;i<=rows;i++)for(int j=1;j<=cols;j++){
                b.smoothTri(P_(i-1,j-1),P_(i-1,j),P_(i,j),N(i-1,j-1),N(i-1,j),N(i,j),T(i-1,j-1),T(i-1,j),T(i,j));b.smoothTri(P_(i-1,j-1),P_(i,j),P_(i,j-1),N(i-1,j-1),N(i,j),N(i,j-1),T(i-1,j-1),T(i,j),T(i,j-1));}
        };
        // Mantle and head. It fills and empties: that is what drives it.
        const float breath=1+(.05f+.06f*free*(1-away))*sinf(q*7);constexpr float NECK=10,LONG=52;b.id=0;
        skin(40,20,[&](int i,int j){const float x=i/40.f;const Frame f=frame(head+NECK+x*LONG);
            const float r=10.8f*breath*powf(max(0.f,1-powf(x,1.9f)),.80f)*(1-.16f*expf(-x*14))+.05f;return f.o+round(f,TAU*j/20)*r;});
        skin(14,18,[&](int i,int j){const float x=i/14.f;const Frame f=frame(head-4+x*(NECK+6));
            const float r=7.f*sqrtf(clamp(1-sq(1.12f*x-.45f)))+.2f;return f.o+round(f,TAU*j/18)*r;});
        // Two fins at the end of the mantle, a wave running along each.
        for(int s:{-1,1})for(int face:{-1,1})skin(16,8,[&](int i,int j){
            const float x=i/16.f,v=j/8.f;const Frame f=frame(head+NECK+LONG*(1.02f-.46f*x));const float w=(face*s>0?v:1-v);
            const float r=1.9f+3.8f*x+w*19.5f*sinf(PI*powf(x,.72f)),flap=5.8f*w*w*sinf(q*5.5f-x*4+s*.5f);
            return f.o+f.a*(s*r)+f.b*(flap+face*.45f*(1-w));},80,110,false);
        // An eye on either side, as large as a plate.
        {const Frame f=frame(head+3);for(int s:{-1,1}){b.id=0;b.ball(f.o+f.a*(s*5.6f),3.4f,14);b.id=2;b.ball(f.o+f.a*(s*6.6f),2.8f,14);}}
        // Eight arms, and two tentacles more than twice as long with a club at the end of each.
        for(int k=0;k<10;k++){
            const bool far=k>7;const float angle=far?PI*(k-8)+.35f:TAU*(k+.5f)/8,longer=far?124.f:58.f+6*sinf(k*2.4f);const int n=far?46:28;
            vector<V> path;vector<float> thick;
            const float open=(1-free)*(hold?mix(.55f,.2f,grip):.42f)+free*(.30f*(1-ss(0,.25f,away))+.045f);
            for(int i=0;i<=n;i++){
                const float u=float(i)/n,s=head-2-u*longer;const Frame f=frame(s);
                const float r=far?1.4f*(1-.35f*u)+2.9f*bell((u-.94f)/.045f)*ss(1.02f,.96f,u):2.7f*powf(1-u,.72f)+.28f;
                // Loose, they open like a flower and close behind it like a shuttlecock, twisted round one another.
                const float a=angle+u*(1.6f*free+.5f*sinf(q*1.1f+k))+free*q*1.3f*u,wave=(2.2f+4.5f*u)*u*sinf(u*7-q*4.5f+k*1.7f);
                V p=f.o+round(f,a)*(3.9f+longer*open*u*(1-.35f*u)+wave);
                if(hold&&grip>0){
                    // Holding on, each lies along the round of the hull, and feels its way over it.
                    const Frame h=frame(near);const float down=u*longer/(hull+r)*(far?.62f:.92f)+.10f,b_=angle+.35f*u*sinf(q*1.7f+k*2);
                    p=mix(p,at+(h.t*cosf(down)+round(h,b_)*sinf(down))*(hull+r+.4f+5*sq(1-u)*ss(.3f,0,u)),grip*ss(0,.22f,u));
                }
                const V o=p-at;const float d=sqrtf(dot(o,o)),least=hull+1.25f*r+(.8f+3.4f*free);if(d<least)p=at+o*(least/d);         // it slides off, never through
                path.push_back(p);thick.push_back(r);
            }
            b.id=0;vector<Frame> along(n+1);V ref=frame(head).a;
            for(int i=0;i<=n;i++){Frame& f=along[i];f.o=path[i];f.t=norm(path[min(i+1,n)]-path[max(i-1,0)]);f.a=norm(ref-f.t*dot(ref,f.t));f.b=cross(f.t,f.a);ref=f.a;}
            skin(n,far?16:14,[&](int i,int j){return along[i].o+round(along[i],-TAU*j/(far?16:14))*thick[i];},200.f*(k+1),200.f*(k+1)+longer);
            b.id=1;const V middle=hold&&grip>.5f?at:frame(head-longer*.5f).o;
            // Cups on short stalks, a hard ring in the mouth of each: two rows on an arm, four on a club, the outer ones small.
            static constexpr P CUP[]={{.50f,-.30f},{.84f,.22f},{1.f,.50f},{.98f,.66f},{.80f,.70f},{.64f,.52f},{.32f,.32f},{.02f,.26f}};
            for(float x=far?n*.82f:3.5f;x<n-1;x+=far?.36f:.72f){
                const int i=int(x);const float w=x-i,r=mix(thick[i],thick[i+1],w);const V mid=mix(path[i],path[i+1],w),t=along[i].t;
                V in=middle-mid;in=in-t*dot(in,t);in=in/(sqrtf(dot(in,in))+1e-6f);const V side=cross(t,in);
                for(int row=far?0:1;row<(far?4:3);row++){
                    const float off=far?-.78f+.52f*row:row==1?-.44f:.44f,size=r*(far?(row%3?.235f:.13f):.32f);
                    const V up=in*sqrtf(1-off*off)+side*off,over=cross(t,up),o=mid+up*(r*.97f)+t*((row&1)*(far?.6f:.9f));
                    skin(int(std::size(CUP))-1,far?14:9,[&](int a,int j){const float c=TAU*j/(far?14:9);return o+(over*cosf(c)+t*sinf(c))*(CUP[a].x*size)+up*(CUP[a].y*size);},1,2);
                }
            }
        }
        m.build();
    }
    // ---- In the city ------------------------------------------------------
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
    // stand there at `SIZE`: no sign is as wide as the house that carries it.
    struct Sign {const char* text;V at;float cap,r;bool down;};
    static constexpr Sign SIGNS[4]={
        {"FINLEY",{-838,374,-262},29,2.6f,true},{"BELLA MIA'S",{724,345,-560},31,2.5f,false},
        {"SIR PRIZE",{812,250,-330},30,2.7f,false},{"FLEET HALL",{1026,392,-500},32,2.3f,false}};
    static constexpr float SIZE=.72f;
    enum Gas {OWN,CYAN,GOLD,RED,VIOLET,MINT,IVORY,PINK};           // solid.h has the colours
    enum Enamel {OXBLOOD,ROSE,FAN,NAVY,STEEL,TEAL,SCARLET};
    static vector<P> arc(P o,float rx,float ry,float from,float to,int n){
        vector<P> p;for(int i=0;i<=n;i++){const float a=mix(from,to,float(i)/n);p.push_back({o.x+rx*sinf(a),o.y+ry*cosf(a)});}return p;}       // 0 is up, and round to the right
    static void neon(Mesh* boards, const float* bases=nullptr, bool theater=false){
        for(int k=0;k<4;k++){
            if(theater && k==1)continue; // The director builds the illuminated oval.
            const Sign& s=SIGNS[k];Builder b(boards[k]);
            // Keep the theater frontage below Sir Prize and clear of the walker supports.
            b.k=theater && k==3 ? .44f : SIZE;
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
            bool imported=placeNeon(b,k,k==0?280.f:2*half+36);
            if(imported){
                wide=k==0?30:half+18;
                low=k==0?-140:k==3?-59:-32;
            }else if(k==0){                                    // a blade like a tower of its own, stepped at the crown and down its sides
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
                if(theater){
                    // Two lower shop fronts hang from the same cross rail.
                    b.mat=IRON;b.id=0;
                    for(float x:{-w-77,0.f}){
                        b.box(x-3,x+3,-149,-34,-20,-14);
                        b.box(x-50,x+50,-140,-79,-15,-7,2);
                    }
                    b.mat=GLOW;
                    write(b,"ROBERTSON'S",{-w-77,-97,-5},8,.88f,8,0);
                    write(b,"TOBACCORIA",{-w-77,-119,-5},10,1.f,5,0);
                    write(b,"COCKTAIL",{0,-96,-5},10,.95f,12,0);
                    write(b,"LOUNGE",{0,-119,-5},13,1.1f,8,0);
                    b.id=12;
                    for(float y:{-135.f,-84.f})b.tube({{-48,y,-5},{48,y,-5}},1,1,7);
                    // The smaller red panel hangs beside the auditorium sign.
                    b.mat=IRON;b.id=0;
                    b.box(-w-134,-w-20,-54,4,-14,-6,1);
                    b.box(-w-120,-w+16,-37,-32,-18,-13,.5f);
                    b.mat=BOARD;b.id=OXBLOOD;
                    b.box(-w-128,-w-26,-49,-1,-7,-4,.6f);
                    b.mat=GLOW;
                    write(b,"PHARAOH'S",{-w-77,-15,-2},10,.95f,11,0,false,.16f);
                    write(b,"FORTUNE",{-w-77,-34,-2},11,.95f,11,0,false,.16f);
                    b.id=9;
                    for(float y:{-46.f,-4.f})b.tube({{-w-128,y,-2},{-w-26,y,-2}},.95f,.95f,8);
                }
                low=-59;wide=w-26;
            }
            b.mat=NEON;if(!imported)write(b,s.text,{0,k==2?5.5f:0.f,2.2f},s.cap,s.r,uint32_t((k%2?IVORY*64:0)+k*16),1,s.down,.26f,k==2?11*sq(half/(half+15)):0);
            // District signs stand on ribbed piers. Keep the original film trusses intact.
            const float ground=bases?low-52:-s.at.y/b.k;
            if(bases){
                const float base=bases[k]/b.k;
                b.mat=CONCRETE;b.id=0;
                b.box(-wide-3,wide+3,ground-7,ground,-29,-6,1);
                const int count=s.down?1:3;
                for(int j=0;j<count;j++){
                    const float x=count==1?0:(j-1)*wide*.77f;
                    b.mat=CONCRETE;
                    b.box(x-11,x+11,base,ground-6,-32,-9,1.5f);
                    b.box(x-16,x+16,ground-16,ground-7,-34,-7,1);
                    b.mat=BRONZE;
                    for(int r=-1;r<=1;r++)
                        b.box(x+6*r-1,x+6*r+1,base,ground-16,-10,-7,.4f);
                    for(float y=ground-20;y>base+5;y-=54)
                        b.box(x-12,x+12,y-2,y,-33,-6,.5f);
                }
                b.box(-wide-4,wide+4,ground-5,ground-3,-30,-5,.4f);
            }
            // What holds it up: rails behind it and legs down to the roofs.
            b.mat=IRON;b.id=0;const V o={0,0,-16};
            for(float y:{low+6,low+30})b.tube({o+V{-wide,y,0},o+V{wide,y,0}},1.5f,1.5f,6);
            if(bases){
                // Tie the top rail to the back of the enamel without crossing the face.
                for(int side:{-1,1}){
                    const float x=side*.52f*wide,y=low+30;
                    b.box(x-2,x+2,y-3,y+3,-17,k==3?-7.f:-4.f,.35f);
                }
            }
            const int legs=s.down?2:5;for(int i=0;i<legs;i++){const float x=mix(-wide*.94f,wide*.94f,float(i)/(legs-1));b.tube({o+V{x,low+30,0},o+V{x,ground,0}},1.5f,1.5f,6);
                if(i+1<legs){const float z=mix(-wide*.94f,wide*.94f,float(i+1)/(legs-1));for(float y=low+6;y>ground+40;y-=58){b.tube({o+V{x,y,0},o+V{z,bases?max(ground,y-58):y-58,0}},.8f,.8f,5);b.tube({o+V{z,y,0},o+V{x,bases?max(ground,y-58):y-58,0}},.8f,.8f,5);}}}
        }
    }
    // The air scrapers, their crowns just under the surface, and the northern end of the city.
    void far(vector<Instance>& all,const World& built)const{
        all.push_back(Instance::turned(built.heights));
        Instance n=Instance::turned(north,Rapture::NORTHERN);for(V* v:{&n.x,&n.y,&n.z})*v=*v*(1/Rapture::LARGE);all.push_back(n);
    }
    void stand(vector<Instance>& all)const{all.push_back(Instance::turned(quarter));all.push_back(Instance::turned(route));}
    // The quarter, its names and the other bathysphere.
    void put(vector<Instance>& all,float ride,float now)const{
        stand(all);
        for(int k=0;k<4;k++){
            all.push_back(Instance::turned(word[k],SIGNS[k].at));
        }
        if(ride>30)all.push_back(round(ride));
        for(int k=0;k<2;k++)all.push_back(afar(k,ride));
        for(size_t k=0;k<std::size(WEED);k++){
            const V o=WEED[k];Instance i=Instance::turned(weed,{o.x,Rapture::ground({o.x,o.y})-3,o.y},k*1.7f);const float a=.085f*sinf(now*.8f+k*1.9f)+.04f*sinf(now*1.7f+k),c=cosf(a),q=sinf(a);
            for(V* v:{&i.x,&i.y,&i.z})*v=V{v->x*c+v->y*q,v->y*c-v->x*q,v->z}*(1/o.z);
            all.push_back(i);
        }
    }
    // Other bathyspheres go about the city, as free in the water as ours. This one crosses
    // low over the roofs in front of the great bell, from one stop to another.
    static constexpr float FIRST=-120,LAST=960;              // from one stop to the other
    static V lane(float x,float side=0,float up=0){const float a=PI*(x-FIRST)/(LAST-FIRST);return{x,222+up,-40-16*sinf(a)-side};}
    // Its two stops: a platform under a canopy. The first belongs to the Medical Pavilion,
    // tiled, with a green cross; the other to Fontaine Futuristics, all fins and speed.
    void stops(){
        Builder b(route);constexpr float LOW=-26.6f;
        for(float x:{FIRST,LAST}){
            const bool clinic=x<0;
            const V p=lane(x,0,LOW);const float e=clinic?1:-1,a=p.x-8*e,c=p.x+58*e,lo=min(a,c),hi=max(a,c),mid=(lo+hi)/2,z=p.z-44;
            b.mat=CONCRETE;b.id=773;b.box(lo,hi,p.y-6,p.y-1,z-18,z+20,.8f);b.box(lo+22,hi-22,-6,p.y-6,z-10,z+10,.8f);
            for(float q:{lo+5,hi-5}){b.mat=IRON;b.id=911;b.tube({{q,p.y-1,z+12},{q,p.y+44,z+12}},1.5f,1.5f,6);}
            b.mat=CONCRETE;b.id=773;b.box(lo-6,hi+6,p.y+44,p.y+48,z-20,z+24,1.4f);b.box(lo+2,hi-2,p.y-1,p.y+44,z-18,z-15,.4f);
            b.mat=GLOW;b.id=4;for(float q=lo+12;q<hi;q+=14)b.ball({q,p.y+41.5f,z+14},1.5f,8);
            const V o={mid,p.y+72,z+8};
            if(clinic){
                b.mat=CONCRETE;b.id=773;b.box(lo+4,hi-4,p.y+48,p.y+53,z-14,z+18,1.4f);b.box(mid-15,mid+15,p.y+53,p.y+91,z-6,z+5,1.2f);
                b.mat=GLOW;b.id=Landmarks::MINT;for(float q:{45.6f,50.2f})b.tube({{lo-2,p.y+q,z+(q<48?24.5f:18.5f)},{hi+2,p.y+q,z+(q<48?24.5f:18.5f)}},.8f,.8f,6);
                const float w=4.4f,l=12;const vector<P> cross={{-w,l},{w,l},{w,w},{l,w},{l,-w},{w,-w},{w,-l},{-w,-l},{-w,-w},{-l,-w},{-l,w},{-w,w}};
                vector<V> line;for(size_t k=0;k<=cross.size();k++){const P q=cross[k%cross.size()];line.push_back(o+V{q.x,q.y,-1.5f});}b.tube(line,1.25f,1.25f,7);
            }else{
                // Three fins swept back, a tail that stands up over them, and lines of light along the edges.
                for(int k=0;k<3;k++){const float y=p.y+50+7.5f*k,in=11.f*k;b.mat=CONCRETE;b.id=773;b.slab({{lo-14+in,y},{hi+2-in*.4f,y},{hi-3-in*.4f,y+3.4f},{lo-6+in,y+3.4f}},z-12+3*k,z+20-4*k);
                    b.mat=GLOW;b.id=Landmarks::PALE;b.tube({{lo-13+in,y+.6f,z+20.6f-4*k},{hi+1-in*.4f,y+.6f,z+20.6f-4*k}},.8f,.8f,6);}
                b.mat=CONCRETE;b.id=773;b.slab({{mid-4,p.y+68},{hi-9,p.y+68},{hi-2,p.y+108},{hi-9,p.y+108}},z-3,z+3);
                b.mat=GLOW;b.id=Landmarks::PALE;b.tube({{mid-4,p.y+68,z+3.4f},{hi-9,p.y+108,z+3.4f},{hi-2,p.y+108,z+3.4f}},.9f,.9f,6);
            }
        }
    }
    // Weed, in stands as tall as houses. It grows thick round Arcadia, the market and the
    // range, and thinner by the wharf. Each stand sways from its foot, and none stands in
    // front of a name. The last number is how tall it is.
    static constexpr V WEED[]={{262,-206,1.02f},{208,-262,1.20f},{300,-160,.78f},{352,-138,.66f},{618,-150,.72f},{638,-190,1.0f},{668,-330,1.28f},{830,-262,.80f},{968,-250,1.0f},{986,-170,.80f},{846,-170,.50f},{684,-420,1.05f},{-268,-350,.56f},{-296,-196,.50f}};
    void kelp(){
        Builder b(weed);b.mat=CONCRETE;b.id=781;
        for(int k=0;k<13;k++){
            const float a=k*2.4f,far=5+3.4f*k*.6f,tall=170+92*rnd(hash32(k*31u+5)),lean=.5f+.5f*rnd(hash32(k*17u+3));vector<V> p;const int n=15;
            for(int i=0;i<=n;i++){const float u=float(i)/n;p.push_back({far*sinf(a)+(11*sinf(u*7+k)+20*lean*u)*u,tall*u,far*cosf(a)+9*sinf(u*6.3f+k*2)*u});}
            b.tube(p,1.8f,.5f,5);
            // Broad blades with a wave in them, a pair at every joint.
            for(int i=1;i<n;i++)for(int e:{-1,1}){const V o=p[i],q=o+V{e*(19.f-i*.55f),9,(i%2?7.f:-7.f)},m=(o+q)*.5f+V{0,-3.6f,e*2.f},t=m+V{0,7.6f,0};b.tri(o,m,q);b.tri(o,q,t);b.tri(o,q,m);b.tri(o,t,q);}
        }
    }
    // It leaves its stop as ours comes down.
    Instance round(float ride)const{
        const float x=FIRST+14+36*ramp(50,55,ride);
        Instance i;i.mesh=&world().pod;i.at=lane(x);i.z=norm(lane(x+1)-lane(x-1));i.x=norm(cross(V{0,1,0},i.z));i.y=cross(i.z,i.x);return i;
    }
    // And two far off among the towers, hardly more than their lamps.
    static Instance afar(int k,float ride){
        const V o=k?V{430+11*max(-20.f,ride),348+7*sinf(ride*.31f),-716}:V{-430-8*max(-20.f,ride),380+5*sinf(ride*.27f+2),-620},z={k?1.f:-1.f,0,.10f};
        Instance i;i.mesh=&world().pod;i.at=o;i.z=norm(z);i.x=norm(cross(V{0,1,0},i.z));i.y=cross(i.z,i.x);return i;
    }
    Sights(){
        plates();crabs();suit();statue();stops();kelp();neon(word);
        {Builder b(quarter);Landmarks::all(b);}
        {Builder b(north);Landmarks::prometheus(b);}
        {Builder b(mouth);Entrance::build(b);}
        {Builder b(gauge);Entrance::dock(b);}
        for(Mesh* m:{&gauge,&mouth,&quarter,&north,&route,&word[0],&word[1],&word[2],&word[3],&weed,&diver,&crab[0],&crab[1]})m->build();
    }
};
inline const Sights& sights(){static const Sights s;return s;}
