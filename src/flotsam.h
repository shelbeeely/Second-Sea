#pragma once
#include "chop.h"
#include "debris.h"
#include "way.h"
// What floats of DF-0301, the same for every camera. She struck 14 seconds before he wakes (fuel.h) and broke up along her way
// from where his cabin went down to where her tail stands. A 707 carries some 140 seats, and as many passengers with a case
// and what they had in their hands. The jet of Air France that went into the Atlantic in 2009 lay in 600 by 200 metres, and
// the fuel of ours covers 150 by 150: so what is hers lies over 300 by 150 metres, thickest by the tail, in the rows that the
// wind lays it in. All of it is as wide as it is long to the others: it strikes them, the rocks, the ice and Jack.
namespace Crash {
struct Afloat {
    enum Kind {CASE,LINED,SHEET,CUSHION,SEATS,PILLOW,FLOOR,SKINNED,FLAP,TYRE,VEST,HANDBAG,BAG,HAT,CAP,SHOE,BOOK,PAGE,BOTTLE,FLASK,PIPE,CHIP,KINDS};
    // How many of it, how far it reaches, how much larger and smaller there is of it, and how fast the wind drives it.
    struct Sort {int many;float r,least,most,lee;};
    static constexpr Sort SORTS[KINDS]={{190,3.65f,.75f,1.1f,1.5f},{420,1.75f,.8f,2.3f,.8f},{120,5.2f,.6f,1.3f,.6f},{280,2.7f,.95f,1.05f,2},{26,7.2f,1,1,.8f},{70,2.4f,.9f,1.1f,2.5f},{90,8,.4f,1.1f,.8f},{26,18,.6f,1.25f,.6f},{12,12,.7f,1.2f,1},{5,5.9f,1,1,2.5f},{60,2.9f,1,1,2.5f},
        {60,2.2f,.9f,1.1f,1},{50,3.2f,.8f,1,1},{80,1.75f,.95f,1.05f,2},{30,1.4f,1,1,1.5f},{120,1.5f,.8f,1.05f,1.5f},{50,1.3f,.8f,1.2f,.6f},{170,1.8f,.7f,1.1f,.4f},{50,1.5f,.8f,1.1f,1.5f},{16,1.4f,.9f,1.1f,1.5f},{10,.9f,1,1,.6f},{900,1,.35f,1.5f,1}};
    // Those by him, before the lens: some of everything.
    static constexpr Kind BY_HIM[]={CASE,LINED,HAT,LINED,SHEET,CHIP,SHOE,LINED,CASE,PAGE,CUSHION,LINED,SHEET,CHIP,BOOK,LINED,BAG,LINED,CAP,PAGE,HANDBAG,LINED,BOTTLE,PIPE};
    static constexpr int NEAR=96,VARIANTS=8,PACE=48,KEPT=12,LOOKS=PACE/2;static constexpr float BEGINS=-4,ENDS=118,ROOM=24;
    static constexpr int N=[]{int n=NEAR;for(const Sort& s:SORTS)n+=s.many;return n;}();
    struct Thing {P at,move;float yaw,spin,r,k;int kind;uint32_t one;};
    struct Post {P a,b;float r;};
    struct Place {P at;float yaw;};
    vector<Thing> things;vector<Place> track;vector<Post> rocks;int knocks=0;
    // Places are given from his lens as he comes up: to the right, and behind it. This is where that is in the world, and back.
    static V out(V d){return Slick::right()*d.x+V{0,d.y,0}-Slick::ahead()*d.z;}
    static V world(P p){return V{Slick::CAME.x,SEA,Slick::CAME.y}+out({p.x,0,p.y});}
    static P along(P d){const V r=Slick::right(),a=Slick::ahead();return{r.x*d.x+r.z*d.y,-a.x*d.x-a.z*d.y};}
    static P from(V w){return along({w.x-Slick::CAME.x,w.z-Slick::CAME.y});}
    // Where he floats, seen from there, and his box.
    static P him(float t){return{-3+.87f*t,-29-1.4f*t};}
    static P box(float t){return{6+t,-36+1.2f*t};}
    // What moves among it: the wing and the tail, Jack, and behind him the lens that follows.
    static vector<Post> posts(float t){
        const P d=along(Slick::drift(t));vector<Post> all={{P{189,-190}+d,P{94,-230}+d,25},{P{Slick::TAIL.x,-Slick::TAIL.y}+d,P{Slick::TAIL.x,-Slick::TAIL.y}+d,24}};
        if(t<Slick::BEGINS){const P h=him(t),g=box(t);for(const Post& p:{Post{h,h,4.2f},Post{g,g,2.4f},Post{{0,0},{0,0},5}})all.push_back(p);}
        // The way he has just swum is still clear, and the last of it before the shot begins.
        if(const float s=max(0.f,t-Slick::BEGINS);s<Swim::LANDS+.4f){
            using Swim::way;V go=way(s+.3f)-way(s),came=way(.3f)-way(0);go.y=came.y=0;all.push_back({from(way(s)+norm(go)*6),from(way(s)),11});
            for(float ago=0;ago<3;ago+=1)all.push_back({from(way(max(0.f,s-ago))),from(way(max(0.f,s-ago-1))),11});
            if(s<3)all.push_back({from(way(0)),from(way(0)-norm(came)*(75-25*s)),11});}
        return all;
    }
    static P swell(P p,float t){                                       // how the water goes there
        const float a=.052f*p.x+.031f*p.y-1.9f*t,b=.021f*p.x-.066f*p.y-1.5f*t;return{8.f*sinf(a)+4.2f*cosf(b),3.4f*cosf(a)+6.4f*sinf(b)};}
    static P current(float t){return along((Slick::drift(t+.05f)-Slick::drift(t-.05f))/.1f);}
    Afloat(){
        RNG r{301};
        const P o=from({0,0,0});rocks.push_back({o,o,108});for(const auto& f:World::floes()){const P p=from(f.at);rocks.push_back({p,p,48*f.size});}{const P p=from(World::MOORED);rocks.push_back({p,p,35});}
        const auto add=[&](int kind,auto place){
            const Sort& s=SORTS[kind];Thing q{};q.kind=kind;q.k=r(s.least,s.most);q.r=s.r*q.k;q.yaw=r(-PI,PI);q.one=things.size()*7919u;
            for(int k=0;k<400;k++){q.at=place();bool room=true;for(auto& e:things)room&=len(e.at-q.at)>e.r+q.r;for(auto& e:rocks)room&=apart(q.at,e).x>e.r+q.r;for(auto& e:posts(0))room&=apart(q.at,e).x>e.r+q.r;if(room)break;}
            things.push_back(q);};
        for(int i=0;i<NEAR;i++)add(BY_HIM[i%std::size(BY_HIM)],[&]{const float z=r(34,165);return P{z*r(-.86f,.86f),-z};});
        // The rest along her way, the large pieces first. None of it lies where those are.
        const P wake=from({Slick::PLACES[Slick::HIS].at.x,0,Slick::PLACES[Slick::HIS].at.y}),tail{Slick::TAIL.x,-Slick::TAIL.y},go=(tail-wake)/len(tail-wake),wind=along(Chop::WIND);
        const auto bell_=[&]{return 1.73f*(r()+r()+r()+r()-2);};
        for(int kind:{SKINNED,FLAP,SEATS,FLOOR,SHEET,TYRE,CASE,BAG,VEST,CUSHION,HANDBAG,PILLOW,LINED,HAT,PAGE,SHOE,CAP,BOTTLE,FLASK,BOOK,PIPE,CHIP})for(int i=0;i<SORTS[kind].many;i++)add(kind,[&]{
            for(;;){const bool core=r()<.45f;const float u=core?360*bell_()+200:800*bell_()-160,v=(core?210:400)*bell_();      // where she stopped it lies closest
                const P p=tail+go*u+P{-go.y,go.x}*v;
                const float row=fract((wind.x*p.y-wind.y*p.x)/115+.3f*sinf((wind.x*p.x+wind.y*p.y)/240));
                if(r()<.22f+.78f*bell((row-.5f)/.17f)&&len(p)>60&&!(p.y<0&&p.y>-175&&fabsf(p.x)<60-.95f*p.y))return p;}});
        // Looks ahead for what may meet in the next half second, and asks only that.
        vector<P> pairs,walls;vector<int> by(N);for(int i=0;i<N;i++)by[i]=i;float widest=0;for(auto& q:things)widest=max(widest,q.r);
        const int each=PACE/KEPT,steps=int((ENDS-BEGINS)*PACE);const float dt=1.f/PACE;
        for(int s=0;s<=steps;s++){
            const float t=BEGINS+s*dt;if(s%each==0)for(auto& q:things)track.push_back({q.at,q.yaw});
            if(s%LOOKS==0){
                pairs.clear();walls.clear();std::sort(by.begin(),by.end(),[&](int a,int b){return things[a].at.x<things[b].at.x||(things[a].at.x==things[b].at.x&&a<b);});
                for(int a=0;a<N;a++){const Thing& p=things[by[a]];for(int b=a+1;b<N;b++){const Thing& q=things[by[b]];const P d=q.at-p.at;if(d.x>p.r+widest+ROOM)break;if(dot2(d,d)<sq(p.r+q.r+ROOM))pairs.push_back({float(by[a]),float(by[b])});}
                    for(size_t k=0;k<rocks.size();k++)if(len(rocks[k].a-p.at)<rocks[k].r+p.r+ROOM)walls.push_back({float(by[a]),float(k)});}
            }
            const P stream=current(t),blown=along(Chop::WIND);const auto moving=posts(t+dt);
            for(auto& q:things){const P w=swell(q.at,t)+stream+blown*SORTS[q.kind].lee;const float hold=(q.r<2.8f?3.f:1.4f)*dt;q.move=q.move+(w-q.move)*hold;q.spin*=1-.5f*dt;q.at=q.at+q.move*dt;q.yaw+=q.spin*dt;}
            for(int sweep=0;sweep<(t<6?12:6);sweep++){
                for(P k:pairs)meet(things[int(k.x)],things[int(k.y)]);
                for(P k:walls)strikes(things[int(k.x)],rocks[int(k.y)]);
                for(auto& e:moving)for(auto& q:things)strikes(q,e);
            }
        }
    }
    static float dot2(P a,P b){return a.x*b.x+a.y*b.y;}
    static P apart(P p,const Post& o,bool way=false){const P d=o.b-o.a;const float l=dot2(d,d);const P e=p-(o.a+d*(l>0?clamp(dot2(p-o.a,d)/l):0.f));const float far=len(e)+1e-6f;return way?e/far:P{far,0};}
    void strikes(Thing& q,const Post& o){const float far=apart(q.at,o).x,in=o.r+q.r-far;if(in<=0)return;const P n=apart(q.at,o,true);q.at=q.at+n*in;const float v=dot2(q.move,n);if(v<0){q.move=q.move-n*(1.2f*v);knocks+=v<-1;}}
    void meet(Thing& a,Thing& b){
        const P d=a.at-b.at;const float sum_=a.r+b.r,two=dot2(d,d);if(two>=sum_*sum_)return;const float far=sqrtf(two)+1e-6f,in=sum_-far;
        const P n=d/far,side{-n.y,n.x};const float ma=a.r*a.r,mb=b.r*b.r,sum=ma+mb;a.at=a.at+n*(in*mb/sum);b.at=b.at-n*(in*ma/sum);
        const P v=a.move-b.move;const float into=dot2(v,n);if(into>=0)return;
        knocks+=into<-1;a.move=a.move-n*(1.3f*into*mb/sum);b.move=b.move+n*(1.3f*into*ma/sum);
        const float rub=.25f*dot2(v,side);a.spin-=rub/a.r*mb/sum;b.spin-=rub/b.r*ma/sum;                      // a glancing blow turns them
    }
    Place at(int i,float t)const{
        const int last=int(track.size())/N-1;const float f=clamp((t-BEGINS)*KEPT,0.f,last-.001f);const int k=int(f);const Place &a=track[size_t(k)*N+i],&b=track[size_t(k+1)*N+i];
        const P past=t>ENDS?along(Slick::drift(t)-Slick::drift(ENDS)):P{};return{mix(a.at,b.at,f-k)+past,mix(a.yaw,b.yaw,f-k)};}
    // It lies as the water does under it, and rocks a little. `height` is how high that stands at a place.
    template<class Sea> void lies(Builder& b,int i,float t,Sea height)const{
        const Thing& g=things[i];const Place q=at(i,t);const float f=max(.8f,.6f*g.r),foot=max(2.f,g.r),loose=.13f*min(1.f,2.5f/g.r);b.yaw(q.yaw);
        const V x=b.X,z=b.Z;const auto h=[&](V d){return height(P{q.at.x+f*d.x,q.at.y+f*d.z},foot);};
        b.X=norm(x+V{0,(h(x)-h(x*-1))/(2*f)+loose*sinf(3*t+i),0});b.Z=z+V{0,(h(z)-h(z*-1))/(2*f)+loose*sinf(2.3f*t+2*i),0};b.Y=norm(cross(b.Z,b.X));b.Z=cross(b.X,b.Y);
        b.O={q.at.x,height(q.at,foot),q.at.y};b.k=g.k;
    }
    // What it is. The water stands at y = 0.
    static void shape(Builder b,int kind,uint32_t one){
        RNG r{one*31+7};const size_t first=b.m.skin.size();const auto up=[&](float y){b.O=b.to({0,y,0});};
        const auto torn=[&](float x,float z,int n){vector<P> p;for(int e=0;e<4;e++){const P a{e==0||e==3?-x:x,e<2?z:-z},c{e<2?x:-x,e==0||e==3?z:-z};const bool broke=e==int(one%4)||e==int(one/4%4);
            for(int i=0;i<n;i++){const float u=(i+(i&&broke?r(-.3f,.3f):0.f))/n;p.push_back(mix(a,c,u)*(broke&&i?r(.72f,1.f):1.f));}}return p;};
        b.mat=PLATE;
        switch(kind){
        case CASE:{static constexpr Paint DYES[]={BROWN,LEATHER,TWEED,NAVY,STRAP,FAIR,DARK,YELLOW};up(.45f);b.id=DYES[one%8];b.box(-3,3,-1,1,-2,2,.32f);b.id=DARK;b.box(-3.03f,3.03f,-.05f,.05f,-2.03f,2.03f,.02f);b.id=one%2?LEATHER:BROWN;for(float k:{-2.f,2.f})b.box(k-.18f,k+.18f,-1.04f,1.05f,-2.05f,2.05f,.02f);b.id=STEEL;for(float k:{-2.f,2.f})b.box(k-.14f,k+.14f,-.12f,.22f,2.0f,2.10f,.03f);b.id=DARK;b.tube({{-.65f,0,2},{-.65f,0,2.6f},{.65f,0,2.6f},{.65f,0,2}},.12f);break;}
        case LINED:up(.08f);b.id=one%3?LINING:BARE;if(one%2)b.box(-1.4f,1.4f,-.09f,.09f,-.95f,.95f,.04f);                  // or with a window in it
            else{for(int e:{-1,1}){b.box(min(.62f*e,1.5f*e),max(.62f*e,1.5f*e),-.07f,.07f,-1.0f,1.0f,.03f);b.box(-.62f,.62f,-.07f,.07f,min(.72f*e,1.0f*e),max(.72f*e,1.0f*e),.03f);}}break;
        case SHEET:{const float w=2.6f,l=4.4f;const auto arch=[&](float z){return .5f-.5f*sq(z/w);};                     // bent as the cabin was, with its frames on it
            for(int k=0;k<4;k++){const float z0=mix(-w,w,k/4.f),z1=mix(-w,w,(k+1)/4.f),e=.7f*r(),f=.7f*r();b.id=one%3==0?PALE:one%3==1&&k==1?LIVERY:one%3==1&&k==2?LINE:BARE;b.quad({-l+e,arch(z0),z0},{-l+e,arch(z1),z1},{l-f,arch(z1),z1},{l-f,arch(z0),z0});}
            b.id=ASH;for(float x:{-3.f,-.4f,2.3f})b.tube({{x,arch(-w)-.1f,-w-.3f},{x,arch(0)-.1f,0},{x,arch(w)-.1f,w+.4f}},.16f);break;}
        case CUSHION:up(.15f);b.id=CLOTH;Hull::cushion(b,{},{2.3f,.75f,2.1f});if(one%2){b.id=COVER;Hull::cushion(b,{.7f,.03f,0},{1.4f,.80f,1.7f});}break;
        case SEATS:{Builder c=b;c.X=b.Y;c.Y=b.X*-1;c.O=b.to({5.5f,.3f,0});Hull::seats(c,{{},0,0,true});break;}           // three on their frame, on their backs
        case PILLOW:up(.22f);b.id=COVER;Hull::cushion(b,{},{1.6f,.62f,2.2f});break;
        case FLOOR:b.id=one%2?LINING:FAIR;b.prism(torn(5.2f,7.5f,4),-.10f,.14f,.03f);break;                               // a comb between two skins
        case SKINNED:{constexpr float R=18.9f,CELL=2.55f;constexpr int NX=12,NQ=10;vector<V> p;vector<char> has(NX*NQ,1);up(1.9f);
            for(int i=0;i<=NX;i++)for(int k=0;k<=NQ;k++){const bool rim=i==0||k==0||i==NX||k==NQ;const float q=((k-.5f*NQ)*2.4f+(rim?r(-1,1):0))/R;p.push_back({(i-.5f*NX)*CELL+(rim?r(-1.1f,1.1f):0),R*cosf(q)-R+(rim?r(-.5f,.3f):0)+.35f*sinf(.21f*i*CELL+one)*sinf(.5f*k),R*sinf(q)});}
            const auto n=[&](V v){return norm(V{0,v.y+R,v.z});};
            for(int i=0;i<NX;i++)for(int k=0;k<NQ;k++)has[i*NQ+k]=!(((i==0||k==0||i==NX-1||k==NQ-1)&&r()<.40f)||(k==5&&i%2));
            for(int i=0;i<NX;i++)for(int k=0;k<NQ;k++){if(!has[i*NQ+k])continue;const V a=p[i*(NQ+1)+k],c=p[i*(NQ+1)+k+1],d=p[(i+1)*(NQ+1)+k+1],e=p[(i+1)*(NQ+1)+k],in{0,-.22f,0};
                b.id=k<3?BARE:k==3?LINE:k<6?LIVERY:PALE;b.smoothTri(a,c,d,n(a),n(c),n(d));b.smoothTri(a,d,e,n(a),n(d),n(e));b.id=ASH;b.quad(e+in,d+in,c+in,a+in);}
            for(int i=0;i<=NX;i+=2){vector<V> hoop;const float x=(i-.5f*NX)*CELL,l=.66f+r(-.05f,.16f),m=.66f+r(-.05f,.16f);for(int k=0;k<=8;k++){const float q=mix(-l,m,k/8.f);hoop.push_back({x,(R-.7f)*cosf(q)-R,(R-.7f)*sinf(q)});}b.tube(hoop,.34f,.30f,5);}break;}
        case FLAP:b.id=one%2?PALE:BARE;b.prism({{-17,2.6f},{-8,3.6f},{16,4.2f},{17.2f,.6f},{16.4f,-3.6f},{-6,-4.6f},{-15.6f,-4.4f},{-17.8f,-1}},-.55f,.75f,.25f);b.id=ASH;for(float x:{-11.f,0.f,11.f})b.tube({{x,.2f,3},{x+.3f,.3f,5.6f}},.35f,.25f,6);break;
        case TYRE:up(.35f);b.id=SOCKET;b.lathe({{3,-.6f},{3.2f,-1},{4.4f,-1.15f},{5.5f,-.85f},{5.85f,0},{5.5f,.85f},{4.4f,1.15f},{3.2f,1},{3,.6f}},36);b.id=STEEL;b.lathe({{3.05f,.5f},{2.4f,.62f},{1.1f,.2f},{.001f,.25f}},28);break;
        case VEST:up(.12f);Luggage::vest(b);break;
        case HANDBAG:up(.18f);Luggage::handbag(b);break;case BAG:up(.12f);Luggage::bag(b);break;
        case HAT:{static constexpr Paint FELT[]={DARK,ASH,BROWN,NAVY};up(.57f);Luggage::hat(b,FELT[one%4]);break;}
        case CAP:up(.12f);Luggage::cap(b);break;case SHOE:up(.18f);Luggage::shoe(b);break;case BOOK:Luggage::book(b);break;
        case PAGE:up(.06f);Luggage::paper(b,.10f+.12f*r());break;
        case BOTTLE:up(.08f);Luggage::bottle(b);break;case FLASK:up(.06f);Luggage::flask(b);break;case PIPE:Luggage::pipe(b);break;
        default:{static constexpr Paint BITS[]={LINING,PALE,BARE,YELLOW,COVER,BARE,LINING,FAIR};b.id=BITS[one%8];vector<P> p;const int n=5;for(int i=0;i<n;i++){const float a=TAU*(i+r(-.3f,.3f))/n;p.push_back({r(.6f,1.f)*sinf(a),r(.35f,.7f)*cosf(a)});}b.prism(p,-.08f,.10f,.02f);}
        }
        // All of it is painted, for solid.h and crash.h alike.
        for(size_t i=first;i<b.m.skin.size();i++){auto& s=b.m.skin[i];if(s.id<BARE||s.id>=PAINTS)s.id=s.mat==IRON?ASH:s.mat==BRONZE?BROWN:PALE;s.mat=PLATE;}
    }
};
inline const Afloat& floating(){static const Afloat a;return a;}
// Those that a lens can see, in the world. What is nearer than `mine` to where he comes up, crash.h draws itself.
struct Adrift {Instance i;float r;};
template<class Sea> vector<Adrift> adrift(const View& cam,float t,float mine,Sea height){
    static const vector<Mesh> kinds=[]{vector<Mesh> all(Afloat::KINDS*Afloat::VARIANTS);for(size_t i=0;i<all.size();i++){Builder b(all[i]);Afloat::shape(b,i/Afloat::VARIANTS,i%Afloat::VARIANTS);all[i].build();}return all;}();
    vector<Adrift> seen;const Afloat& all=floating();
    for(int i=0;i<Afloat::N;i++){
        const auto& g=all.things[i];const P at=all.at(i,t).at;if(len(at)<mine)continue;
        const V w=Afloat::world(at);const float far=dot(w-cam.eye,cam.fwd);if(far<g.r+4||g.r*cam.F/far<.35f)continue;
        const float x=cam.project(w).x,wide=1.5f*g.r*cam.F/far;if(x<-wide||x>WIDTH+wide)continue;
        Mesh none;Builder b(none);all.lies(b,i,t,[&](P p,float foot){const V q=Afloat::world(p);return height(P{q.x,q.z},foot);});
        Instance o;o.mesh=&kinds[g.kind*Afloat::VARIANTS+g.one%Afloat::VARIANTS];o.x=Afloat::out(b.X)/g.k;o.y=Afloat::out(b.Y)/g.k;o.z=Afloat::out(b.Z)/g.k;o.at=w+V{0,b.O.y,0};seen.push_back({o,1.25f*g.r});
    }
    return seen;
}
}
