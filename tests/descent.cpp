#include "bottle.h"
#include <cassert>
#include <cmath>
// The way down, as it is seen from outside: what the searchlight falls on, how
// the city is lit all the way, and the arm that feels the window.
static const World& W=world();
static float apart(V p,const Mesh::Face& q){
    const V w=p-q.a;const float A=dot(q.e,q.e),B=dot(q.e,q.f),C=dot(q.f,q.f),d=dot(w,q.e),e=dot(w,q.f),D=max(1e-9f,A*C-B*B),s=(C*d-B*e)/D,t=(A*e-B*d)/D;
    if(s>=0&&t>=0&&s+t<=1){const V r=w-q.e*s-q.f*t;return sqrtf(dot(r,r));}
    auto side=[&](V o,V u){const V r=p-o-u*clamp(dot(p-o,u)/max(1e-9f,dot(u,u)));return dot(r,r);};
    return sqrtf(min({side(q.a,q.e),side(q.a,q.f),side(q.a+q.e,q.f-q.e)}));
}
// Where a ray from the searchlight first meets the shaft or what stands on it.
static float strikes(V from,V d,const vector<Instance>& also){
    Hit h;h.t=4000;W.rock.cast<false>(from,d,h);
    for(const Instance& i:also){Hit k;k.t=h.t;const V o=from-i.at,a={dot(o,i.x)/dot(i.x,i.x),dot(o,i.y)/dot(i.y,i.y),dot(o,i.z)/dot(i.z,i.z)},b={dot(d,i.x)/dot(i.x,i.x),dot(d,i.y)/dot(i.y,i.y),dot(d,i.z)/dot(i.z,i.z)};
        if(i.mesh->cast<false>(a,b,k))h.t=min(h.t,k.t);}
    return h.t;
}
// In the lock and out over its sill the ball has water all round it: no part of the
// tower or its shaft comes as near as its hull, or as the wheel on its
// hatch. From where it is out, tests/bottle.cpp watches the rest of the way.
static void berth(){
    const int from=39*FPS,to=1043;float stone=1e9f,rock=1e9f,reach=0;
    for(const Mesh::Face& q:W.pod.face)reach=max(reach,q.a.y);
    #pragma omp parallel for schedule(dynamic,1) reduction(min:stone,rock)
    for(int f=from;f<=to;f++){
        const V at=Dive(f/float(FPS)).at;
        for(const Mesh::Face& q:W.tower.face)stone=min(stone,apart(at,q));
        for(const Mesh::Face& q:W.rock.face)rock=min(rock,apart(at,q));
    }
    printf("In the lock and on the way out of it the ball keeps %.1f from the tower and %.1f from its shaft; its hull is %.1f and its hatch stands %.1f.\n",stone,rock,World::HULL,reach);
    assert(Cut(from).gate==0&&Dive::gone(from/float(FPS))==Track::LOCK&&Dive(to/float(FPS)).at.z-World::HULL>World::GATE.z+World::GATE_Z);
    assert(min(stone,rock)>max(World::HULL,reach)+1);
}
// Beside the shaft the light is on its stone, close by, and it sweeps along it.
static void searchlight(){
    int on=0,all=0;float nearest=1e9f;V was;
    for(float t=42.3f;t<45.f;t+=1.f/FPS){
        const Dive d(t);const float s=strikes(d.head,d.beam,{});all++;on+=s<420;nearest=min(nearest,s);
        if(t>42.4f)assert(dot(d.beam,was)>.985f);                  // no jump from one frame to the next
        was=d.beam;
    }
    printf("The searchlight is on the shaft in %d frames of %d, as near as %.0f.\n",on,all,nearest);
    assert(on>all*4/5&&nearest<160);
    // Then it finds the crabs, and stays on them while they move.
    for(float t:{45.7f,45.9f,46.2f,46.5f}){
        const Dive d(t);vector<Instance> there;sights().perched(there,t);assert(there.size()==4);
        // Two and more in the middle of the light, and none outside its pool.
        int lit=0;for(const Instance& i:there){const V q=i.at-d.head;const float c=dot(norm(q),d.beam);lit+=c>cosf(.36f);assert(c>cosf(.60f)&&sqrtf(dot(q,q))<330);}
        assert(lit>=2);
    }
    vector<Instance> a,b;sights().perched(a,45.2f);sights().perched(b,47.8f);
    for(size_t k=0;k<a.size();k++){const V q=b[k].at-a[k].at;assert(sqrtf(dot(q,q))>6);}
    // They cling to it, within a leg's length, and never inside.
    for(const auto* v:{&a,&b})for(const Instance& i:*v){float near=1e9f;for(const Mesh::Face& q:W.rock.face)near=min(near,apart(i.at,q));assert(near>2&&near<17);}
}
// Each plate is lit as it comes down to it, one after the other, and not before.
static void fathoms(){
    const Cut none(int(42.6f*FPS)),one(int(43.9f*FPS)),two(int(46.f*FPS));
    assert(none.mark[0]==0&&none.mark[1]==0&&one.mark[0]>.9f&&one.mark[1]==0&&two.mark[1]>.9f);
    for(int k=0;k<2;k++){
        const Cut c(int((k?44.95f:42.75f)*FPS)+1);const View v=c.view();
        const P ball=v.project(Dive(c.t).at),o=v.project(Sights::PLATE[k]);assert(ball.y<o.y-10&&ball.y>o.y-60&&fabsf(ball.x-o.x)<160);
    }
    // In the picture, large enough to read: capitals of some nine pixels and more.
    const View v=one.view();for(int k=0;k<2;k++){const V o=Sights::PLATE[k];const P p=v.project(o),q=v.project(o+V{0,23.5f,0});assert(p.x>200&&p.x<WIDTH-200&&p.y>one.line+20&&fabsf(q.y-p.y)>9);}
}
// The city that stood in her eye is alight when the lens comes down to it, and stays so.
// Only the four names over it wait: FINLEY until the bathysphere comes by, the others until
// it turns at the statue. They are all lit before the first arch is.
static void reveal(){
    const Cut eye(EDIT[1].from+EDIT[1].count-1),next(WIDE+167);assert(eye.shot==4&&next.shot==6&&eye.city>.9f&&next.city>.65f);
    for(int f=WIDE+145;f<1548;f++){
        const Cut c(f),was(f-1);
        if(c.t>39.5f&&c.t<47.8f)assert(c.neon==0);
        if(c.t>49.4f&&c.t<52.4f)assert(fabsf(c.neon-.246f)<1e-3f);
        if(c.t>Dive::ARCH[0])assert(c.neon==1);
        assert(c.city>.65f&&c.city>=was.city-1e-6f&&c.city-was.city<.02f);        // up, slowly, and never back
    }
    const Cut whole(int(60*FPS));
    assert(whole.neon==1&&whole.city>.99f);
    // Four names, all in the picture, over the roofs and apart from one another.
    // What counts is the plate each name is written on; a crest may stand up beside its neighbour.
    struct Box {P lo{1e9f,1e9f},hi{-1e9f,-1e9f};} box[4];
    for(int k=0;k<4;k++){const auto& s=Sights::SIGNS[k];const P p=whole.town.project(s.at);assert(p.x>70&&p.x<WIDTH-40&&p.y>whole.line+60&&p.y<HEIGHT-30);
        for(const Mesh::Face& q:sights().word[k].face)if(q.a.z>-4&&(s.down||fabsf(q.a.y)<34)){const P o=whole.town.project(s.at+q.a);box[k].lo={min(box[k].lo.x,o.x),min(box[k].lo.y,o.y)};box[k].hi={max(box[k].hi.x,o.x),max(box[k].hi.y,o.y)};}}
    for(int i=0;i<4;i++)for(int j=0;j<i;j++){
        const float across=max(box[i].lo.x,box[j].lo.x)-min(box[i].hi.x,box[j].hi.x),down=max(box[i].lo.y,box[j].lo.y)-min(box[i].hi.y,box[j].hi.y);
        printf("Names %d and %d stand %.0f px apart.\n",j,i,max(across,down));assert(max(across,down)>-14);}
}
// The arches at the end of the line: from the lens they are circles about one point, each
// inside the one before it; the ball goes through the middle of each as it lights; and it
// is in, past the rim, before the sign over the water comes up.
static void entrance(){
    typedef Entrance E;const Track& t=track();
    float widest=0,inner=1e9f;const Cut whole(int(58.4f*FPS));const View v=whole.view();const P eye=v.project(E::RIM);
    for(int k=0;k<E::ARCHES;k++){
        const V o=E::place(0,0,E::AHEAD[k]);const P mid=v.project(o),up=v.project(E::place(0,E::ROUND[k],E::AHEAD[k])),left=v.project(E::place(-E::ROUND[k],0,E::AHEAD[k]));
        const float r=len(up-mid),cap=E::CAP[k]*r/E::ROUND[k];
        printf("%-16s stands %.0f px from the middle in letters of %.1f px, %.1f px off the axis.\n",E::WORDS[k],r,cap,len(mid-eye));
        assert(len(mid-eye)<5&&fabsf(len(left-mid)-r)<3&&cap>8.5f);
        assert(r+cap*E::EDGE<inner+1);inner=r-cap*E::EDGE;widest=max(widest,r+cap*E::EDGE);
        // The ball is in the middle of it on the beat, and just then its words come on; not one frame before the arch in front.
        const Dive d(Dive::ARCH[k]);const V q=d.at-E::RIM;const float ahead=dot(q,E::ahead()),off=sqrtf(max(0.f,dot(q,q)-ahead*ahead));
        printf("  on the beat the ball is %.1f before it and %.1f off the axis.\n",ahead-E::AHEAD[k],off);assert(fabsf(ahead-E::AHEAD[k])<5&&off<7);assert(fabsf(fmodf(Dive::ARCH[k],.75f))<1e-3f);
        const Cut before(int((Dive::ARCH[k]-.2f)*FPS)),lit(int((Dive::ARCH[k]+.3f)*FPS)),late(int(61*FPS));
        assert(before.arch[k]==0&&lit.arch[k]>.9f&&late.arch[k]>.75f);
    }
    assert(eye.x-widest>40&&eye.x+widest<WIDTH-40&&eye.y-widest>whole.line+40&&eye.y+widest<HEIGHT);
    // From the first arch on, the ball touches nothing on its way through.
    float near=1e9f;
    #pragma omp parallel for schedule(dynamic,1) reduction(min:near)
    for(int f=int(54.6f*FPS);f<=int(61.5f*FPS);f++){const V at=Dive(f/float(FPS)).at;for(const Mesh::Face& q:sights().mouth.face)near=min(near,apart(at,q));}
    const V in=Dive(Dive::IN).at-E::RIM;const float past=dot(in,E::ahead());
    // Where the letters of the sign are when it goes in, and when it is hidden by the rim.
    float gone=0;for(float s=Dive::IN;s<64;s+=1.f/FPS){const V q=Dive(s).at-E::RIM;if(-dot(q,E::ahead())>30){gone=s;break;}}
    printf("The ball keeps %.1f from the arches and the rim (its hull is %.1f). It is %.1f from the rim at %.2f and well inside at %.2f, before the sign starts up at 59.5.\n",near,World::HULL,past,Dive::IN,gone);
    assert(near>World::HULL&&fabsf(past)<5&&gone>0&&gone<59.5f);
    (void)t;
}
// The squid comes up out of the haze, holds the ball without ever going through it, and swims off into the
// haze again: it is far out when it is first built and when it is last, and never jumps on the way.
static void touch(){
    typedef Sights S;assert(!S::prowling(S::COMES-.01f)&&!S::prowling(S::GONE+.01f));
    const V off=Dive(S::TOUCH+S::HELD).at,from=S::BELOW;
    const float a=S::TOUCH+S::COMES,b=S::TOUCH+S::GONE;const int N=int((b-a)*FPS);
    vector<V> mid(N);vector<float> close(N);vector<size_t> faces(N);
    #pragma omp parallel for schedule(dynamic,1)
    for(int i=0;i<N;i++){
        const float t=a+(i+.5f)/FPS;Mesh m;const Dive d(t);S::squid(m,d.at,off,from,World::HULL,true,t-S::TOUCH);
        float near=1e9f;V sum;for(const Mesh::Face& q:m.face){near=min(near,apart(d.at,q));sum+=q.a*(1.f/m.face.size());}
        mid[i]=sum;close[i]=near;faces[i]=m.face.size();
    }
    float least=1e9f,held=0,fast=0;
    for(int i=0;i<N;i++){
        const float q=S::COMES+(i+.5f)/FPS;assert(faces[i]>4000&&faces[i]==faces[0]);least=min(least,close[i]);
        if(q>0&&q<S::HELD)held=max(held,close[i]);
        if(i){const V go=mid[i]-mid[i-1];fast=max(fast,sqrtf(dot(go,go)));}
    }
    const V out=mid[N-1]-Dive(b).at;const float away=sqrtf(dot(out,out));
    printf("The squid comes within %.1f of the middle of the ball and stays within %.1f; the hull is %.1f. It moves %.1f in a frame at most and ends %.0f away at a height of %.0f.\n",least,held,World::HULL,fast,away,mid[N-1].y);
    assert(least>World::HULL-1&&held<World::HULL+8&&fast<14&&away>300&&mid[N-1].y<Dive(b).at.y-150);
}
// The second bathysphere keeps clear of the roofs, the bell and the first, and
// the whale is long gone when it comes.
static void rounds(){
    float roof=1e9f,ball=1e9f,free=1e9f;const int N=38;
    #pragma omp parallel for schedule(dynamic,1) reduction(min:roof,ball,free)
    for(int k=0;k<N;k++){
        const float t=55+k*.6f;const Instance i=sights().round(t);
        // The tower close to the lens is built about its own foot and stands at SPIRE.
        for(const Mesh* m:{&town().city,&town().spire,&town().heights,&sights().quarter}){
            const V at=m==&town().spire?i.at-World::SPIRE:i.at;
            for(const Mesh::Face& q:m->face){if(fabsf(q.a.x-at.x)>160||fabsf(q.a.z-at.z)>160)continue;roof=min(roof,apart(at,q));}}
        // Between the stops nothing carries it: there is only water under it and round it.
        if(fabsf(i.at.x-(Sights::FIRST+Sights::LAST)/2)<420)for(const Mesh::Face& q:sights().route.face)free=min(free,apart(i.at,q));
        for(int j=0;j<2;j++){const Instance a=Sights::afar(j,40+k);for(const Mesh* m:{&town().city,&town().heights,&sights().quarter})for(const Mesh::Face& q:m->face)if(fabsf(q.a.x-a.at.x)<90&&fabsf(q.a.z-a.at.z)<90)roof=min(roof,apart(a.at,q));}
        const Cut c(min(COUNT-1,int(t*FPS)));if(c.shot==6)ball=min(ball,len(c.town.project(i.at)-c.view().project(Dive(c.t).at)));
    }
    // In the bottle the rock and the wall are close to the city.
    float rock=1e9f,wall=1e9f,name=1e9f;const float half=54;
    #pragma omp parallel for schedule(dynamic,1) reduction(min:rock,wall,name)
    for(int f=1578;f<COUNT;f+=14){
        const Cut c(f);Plate p(f,160,"build/cache");const Bottle B(p);const Instance i=sights().round(c.t);
        const V g=i.at*B.KC+B.C;wall=min(wall,Flask::room(g)/B.KC);
        for(const Instance& k:B.streets.all)for(const Mesh& m:sights().word)if(k.mesh==&m)for(const Mesh::Face& q:m.face){const V d=(k.grown(q.a)+k.at-i.at);name=min(name,sqrtf(dot(d,d)));}
        for(const Instance& k:B.coast.all)if(k.mesh==&W.rock||k.mesh==&W.tower||k.mesh==&sights().gauge)for(const Mesh::Face& q:k.mesh->face){const V d=((k.out(q.a)+k.at)*B.KT+B.T-g)*(1/B.KC);rock=min(rock,sqrtf(dot(d,d)));}
    }
    printf("The second bathysphere is %.0f from anything of its own line in mid-water, passes %.0f from the nearest roof and %.0f px from the first; in the bottle %.0f from the rock, %.0f from the glass and %.0f from the names.\n",free,roof,ball,rock,wall,name);
    assert(free>60&&roof>World::HULL*1.32f+4&&ball>60&&rock>half+10&&wall>half+10&&name>half+10);
}
// The city follows the owner's map. Whatever is further west or further north on that is
// so here; the ends of the city are where the notes have them; and nobody walks from
// one district to another, for the galleries of glass only join houses of the same one.
static void mapped(){
    typedef Rapture R;
    for(int i=0;i<R::PLACES;i++)for(int k=0;k<R::PLACES;k++){
        const auto &a=R::PLACE[i],&b=R::PLACE[k];const P p=R::at(R::Name(i)),q=R::at(R::Name(k));
        if(a.map.x<b.map.x)assert(p.x<q.x);
        if(a.map.y<b.map.y)assert(p.y<q.y);
    }
    const P express=R::at(R::ATLANTIC_EXPRESS),futuristics=R::at(R::FONTAINE_FUTURISTICS),persephone=R::at(R::PERSEPHONE),store=R::at(R::DEPARTMENT_STORE),garden=R::at(R::ARCADIA);
    for(int i=0;i<R::PLACES;i++){const P p=R::at(R::Name(i));assert(p.x>=express.x&&p.x<=futuristics.x);}
    // The second map: Point Prometheus is the northern end, and the vents of Hephaestus reach
    // further south than anything else that stands here.
    for(int i=0;i<R::PLACES;i++){const P p=R::at(R::Name(i));assert(p.y>=R::at(R::POINT_PROMETHEUS).y&&p.y+(i==R::HEPHAESTUS?0:R::PLACE[i].half)<=R::at(R::HEPHAESTUS).y+190);}
    // It lies on the floor of an old crater. Every place but the volcano stands on that floor, and
    // whoever walks out of the middle, to the west, the north or the south, comes to the wall round it
    // and never to a drop. Only in the east is the wall broken, and there the ground is gone.
    for(int i=0;i<R::PLACES;i++)assert(i==R::HEPHAESTUS||fabsf(R::ground(R::at(R::Name(i))))<25);
    auto far=[](float a){P r={-1e9f,1e9f};for(float q=0;q<2300;q+=10){const float g=R::ground(R::CRATER+P{cosf(a),sinf(a)}*q);r={max(r.x,g),min(r.y,g)};}return r;};
    for(float a=1.2f;a<TAU-.35f;a+=.05f)assert(far(a).y>-130);
    for(float a=2.8f;a<TAU-.35f;a+=.05f)assert(far(a).x>180);
    for(float a:{0.f,.3f,.6f})assert(far(a).y<-900);
    (void)persephone;(void)store;
    assert(R::ground(R::at(R::HEPHAESTUS))>.7f*R::CONE);
    assert(len(R::at(R::FARMERS_MARKET)-garden)<420&&len(R::RANGE-garden)<560&&len(R::at(R::WELCOME_CENTER)-R::at(R::NEPTUNES_BOUNTY))>220);
    int near=0;for(V w:Sights::WEED)for(P p:{garden,R::at(R::FARMERS_MARKET),R::RANGE})if(len(P{w.x,w.y}-p)<R::PLACE[R::ARCADIA].half+90){near++;break;}
    printf("%d of %zu stands of weed grow round Arcadia, the market and the range.\n",near,std::size(Sights::WEED));
    assert(near*2>int(std::size(Sights::WEED)));
    for(const auto& w:R::WALK){const auto &a=R::TOWER[w.from],&b=R::TOWER[w.to];assert(a.part==b.part&&len(a.at-b.at)<240);}
    assert(std::size(R::WALK)<=5);
}
// Once a name is lit it can be read: no weed, no tower and no other name gets in front of
// its letters, neither in the wide picture nor while the lens draws back and the walls come
// in. (tests/bottle.cpp takes over when the bottle holds the real things.) The one thing that
// goes through them is the sign coming up, and she passes behind: see `skyline`.
static void named(){
    typedef Rapture R;
    struct Word {const char* text;const Mesh* mesh;vector<V> at;float from,least=1,when=0;bool place=false;};vector<Word> word;
    auto letters=[](const Mesh& m,V o,auto pick){vector<V> at;for(size_t n=0;n<m.face.size();n++)if(m.skin[n].n[0].z>.8f&&pick(m.skin[n],m.face[n].a))at.push_back(m.face[n].a+(m.face[n].e+m.face[n].f)*(1/3.f)+o+V{0,0,.6f});return at;};
    for(int k=0;k<4;k++)word.push_back({Sights::SIGNS[k].text,&sights().word[k],letters(sights().word[k],Sights::SIGNS[k].at,[](const Mesh::Skin& s,V){return s.mat==NEON&&(s.id/64==0||s.id/64==Sights::IVORY);}),k?55.f:50.f});
    const P n=R::at(R::NEPTUNES_BOUNTY)+P{78,0};const float up=R::ground(n);
    word.push_back({"NEPTUNE'S BOUNTY",nullptr,letters(sights().quarter,{},[&](const Mesh::Skin& s,V a){return s.mat==GLOW&&fabsf(a.x-n.x)<90&&fabsf(a.z-n.y-34)<4&&a.y>up+165&&a.y<up+215;}),39.5f});
    // The names of the places on the map, each looked up where its house stands.
    struct Name {const char* text;R::Name at;float x,half,y0,y1,z;};
    for(const Name& q:{Name{"ATLANTIC EXPRESS",R::ATLANTIC_EXPRESS,-6,70,138,184,62},Name{"MINERVA'S DEN",R::MINERVAS_DEN,0,60,219,257,31},Name{"FONTAINE'S",R::DEPARTMENT_STORE,-10,84,262,290,39},
        Name{"HEPHAESTUS",R::HEPHAESTUS,0,100,122,150,53},Name{"FARMERS MARKET",R::FARMERS_MARKET,0,80,168,218,36},Name{"FUTURISTICS",R::FONTAINE_FUTURISTICS,0,90,240,292,52},Name{"ARCADIA",R::ARCADIA,0,150,162,184,0}}){
        const P at=R::at(q.at);const float floor=R::ground(at);
        word.push_back({q.text,nullptr,letters(sights().quarter,{},[&](const Mesh::Skin& s,V a){return s.mat==GLOW&&fabsf(a.x-at.x-q.x)<q.half&&(q.z?fabsf(a.z-at.y-q.z)<8:a.z>at.y+150)&&a.y>floor+q.y0-26&&a.y<floor+q.y1+26;}),39.5f});word.back().place=true;}
    for(Word& w:word){
        assert(w.at.size()>40);
        #pragma omp parallel for schedule(dynamic,1)
        for(int f=int(w.from*FPS);f<=int((RIDE+DRAW+45.6f)*FPS);f+=6){
            const Cut c(f,true);if(c.pull.traced>=1)continue;
            Scene s;s.all.push_back(Instance::turned(town().city));s.all.push_back(Instance::turned(town().spire,World::SPIRE));sights().far(s.all,town());sights().put(s.all,c.t);
            if(w.place)s.all.erase(std::remove_if(s.all.begin(),s.all.end(),[](const Instance& i){return i.mesh==&W.pod;}),s.all.end());     // the second bathysphere may pass in front of a house
            int seen=0,all=0;for(size_t i=0;i<w.at.size();i+=1+w.at.size()/400){Hit h;h.t=.999f;all++;seen+=!s.nearest(c.town.eye,w.at[i]-c.town.eye,h);}
            #pragma omp critical
            if(float(seen)/all<w.least){w.least=float(seen)/all;w.when=c.t;}
        }
        printf("%-17s %3.0f%% of its letters to be seen at the least, at %.1f.\n",w.text,100*w.least,w.when);
    }
    for(const Word& w:word)assert(w.least>.90f);              // a wire of a mast may slip past
}
// director/check_station.py supplies city-space poses from the actual ride spline.
static void stationClearance(){
    Mesh station;
    Builder builder(station);
    Entrance::build(builder,true,true);
    vector<V> points;
    V p;
    while(scanf("%f%f%f",&p.x,&p.y,&p.z)==3)points.push_back(p-Dive::CITY);
    assert(!points.empty() && !station.face.empty());
    // The poster moves parallel to the face of the door. Its frontmost
    // axial coordinate bounds clearance for every lift setting.
    Mesh panel;
    Builder panelBuilder(panel);
    Entrance::coffeePanel(panelBuilder,true);
    assert(!panel.face.empty());
    auto axial=[](V v){return dot(v-Entrance::RIM,Entrance::ahead());};
    float front=-1e9f;
    for(const auto& f:panel.face)
        front=max({front,axial(f.a),axial(f.a+f.e),axial(f.a+f.f)});
    float panelGap=1e9f;
    for(V point:points)panelGap=min(panelGap,axial(point)-front-World::HULL);
    printf("Moving poster axial gap at least %.3f m\n",panelGap/10);
    assert(panelGap>0);
    float gap=1e9f;
    #pragma omp parallel for reduction(min:gap)
    for(int i=0;i<int(points.size());++i)
        for(const auto& face:station.face)
            gap=min(gap,apart(points[i],face)-World::HULL);
    printf("Station clearance over %zu samples: %.3f m\n",points.size(),gap/10);
    assert(gap>0);
}
int main(int argc,char** argv){
    if(argc==2 && !strcmp(argv[1],"station")){stationClearance();return 0;}
    setvbuf(stdout,nullptr,_IOLBF,0);cloud.data=readData<V>("build/cache/sky.bin",Cloud::W*Cloud::H);
    const struct {const char* name;void (*run)();} all[]={{"berth",berth},{"searchlight",searchlight},{"fathoms",fathoms},{"reveal",reveal},{"entrance",entrance},{"touch",touch},{"rounds",rounds},{"mapped",mapped},{"named",named}};
    for(const auto& q:all){bool on=argc<2;for(int i=1;i<argc;i++)on|=!strcmp(argv[i],q.name);if(on)q.run();}
    puts("The way down is seen from the lock to the city.");
    return 0;
}
