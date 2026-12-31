#pragma once
#include "fauna.h"
#include "sights.h"
#include <fcntl.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <unistd.h>
#include <filesystem>
// Where the fish are. Nobody leads a school: each fish keeps its distance, turns the way its neighbours turn and does not let itself be left
// behind (Couzin et al. 2002), and it flees from what eats it. All that is laid down is where a school as a whole is bound, in the frame of
// the city, on the clock of the film (`Cut::ride`+92). It is worked out once into build/cache/shoal.bin and is the same for every camera.
namespace Fauna {
struct Way {float t;V at;};
struct School {
    Kind kind;int count;V wide;                                        // half its size: across its way, up, and along it
    float room;                                                        // from one fish to the next, in lengths
    vector<Way> way;int hunts=-1;                                      // the school it is after
    V at(float t)const{V p,v;track(t,p,v);return p;}
    void track(float t,V& p,V& v)const{                                // smooth through all of the points, and where it is bound
        const int n=way.size();int k=0;while(k+2<n&&t>way[k+1].t)k++;
        const auto slope=[&](int i){const int a=max(0,i-1),b=min(n-1,i+1);return (way[b].at-way[a].at)/(way[b].t-way[a].t);};
        const float h=way[k+1].t-way[k].t,x=clamp((t-way[k].t)/h),x2=x*x,x3=x2*x;const V a=way[k].at,b=way[k+1].at,s=slope(k)*h,e=slope(k+1)*h;
        p=a*(2*x3-3*x2+1)+s*(x3-2*x2+x)+b*(3*x2-2*x3)+e*(x3-x2);v=(a*(6*x2-6*x)+s*(3*x2-4*x+1)+b*(6*x-6*x2)+e*(3*x2-2*x))/h;}
};
// How each kind swims, in units and seconds: cruising and fleeing, how fast it turns, and how steeply it cares to climb. Herring cruise at up to
// 1.1 m/s, a basking shark at 0.85 to 1.1 (Sims 2000).
struct Swims {float cruise,burst,turn,climb;};
constexpr Swims SWIMS[KINDS]={{5,32,1.7f,.34f},{7.5f,34,1.3f,.30f},{4,20,.8f,.22f},{2,12,.8f,.18f},{9,14,.20f,.10f}};
inline const vector<School>& schools(){
    static const vector<School> ALL={
        // The great school before the wide lens. It comes in from the right in the wait, goes across, and down to the city as the whale comes.
        {HERRING,3200,{46,30,200},2.1f,{{-14,{600,666,1395}},{0,{490,674,1425}},{14,{370,679,1450}},{26,{250,682,1462}},{44,{90,678,1455}},{62,{-65,660,1400}},{80,{-185,636,1300}},{100,{-240,606,1180}},{122,{-205,578,1060}},{148,{-105,555,960}},{182,{20,535,870}}}},
        // One under Jack as he hangs in the water, which leaves the fire behind.
        {HERRING,900,{25,13,82},2.1f,{{-14,{-478,708,1580}},{4.5f,{-397,690,1450}},{20,{-332,676,1335}},{40,{-215,655,1262}},{62,{-325,645,1190}},{84,{-246,628,1090}},{106,{-335,612,985}},{128,{-232,596,890}},{182,{-330,560,680}}}},
        // One over the roofs, which the craft goes through.
        {HERRING,1300,{28,18,90},2.1f,{{-14,{300,640,560}},{30,{210,620,500}},{55,{110,600,420}},{72,{35,585,330}},{84,{10,572,250}},{98,{40,560,150}},{120,{130,540,60}},{150,{250,520,10}},{182,{330,500,90}}}},
        // Saithe: a few that hunt the great school, and a troop that goes about among the towers.
        {SAITHE,9,{60,34,190},2.5f,{{-14,{600,656,1395}},{0,{490,664,1425}},{14,{370,669,1450}},{26,{250,672,1462}},{44,{90,668,1455}},{62,{-65,650,1400}},{80,{-185,626,1300}},{100,{-240,596,1180}},{122,{-205,568,1060}},{148,{-105,545,960}},{182,{20,525,870}}},0},
        {SAITHE,90,{24,15,55},1.7f,{{-14,{160,400,-10}},{40,{60,385,-20}},{85,{-70,362,-40}},{112,{-125,350,-90}},{128,{-172,330,-160}},{142,{-214,340,-235}},{160,{-213,386,-300}},{182,{-213,414,-345}}}},
        // And one that the craft meets in the street behind the statue.
        {HERRING,900,{34,12,62},2.1f,{{-14,{330,440,-130}},{60,{230,415,-70}},{100,{165,398,-30}},{116,{112,390,-38}},{132,{40,378,-20}},{182,{-60,392,40}}}},
        // Cod keep near the houses and each goes its own way.
        {COD,16,{50,16,45},3.5f,{{-14,{-190,335,-110}},{60,{-172,328,-160}},{110,{-192,324,-190}},{150,{-212,322,-218}},{182,{-222,326,-226}}}},
        {REDFISH,46,{30,24,34},2.2f,{{-14,{-255,300,-560}},{80,{-250,302,-566}},{182,{-240,298,-572}}}},
        // The basking shark comes in from the left, goes through the school and down over the city.
        {BASKING,1,{1,1,1},1,{{-14,{-690,698,1385}},{18,{-330,690,1440}},{34,{-160,688,1492}},{48,{-10,684,1490}},{62,{128,672,1440}},{82,{298,645,1300}},{104,{405,602,1090}},{130,{405,556,840}},{158,{330,520,640}},{182,{190,492,500}}}}};
    return ALL;}
// Drifters. They go where the water goes; their strokes only keep them from sinking.
struct Drift {V at,go;float wide;bool mane;uint32_t seed;};                // where it is at 90 s, units a second, how wide open
inline const vector<Drift>& drifters(){
    static const vector<Drift> ALL=[]{
        vector<Drift> v={{{218,701,1300},{-.55f,.02f,.10f},10.5f,true,1},{{-150,676,1290},{.45f,.03f,.2f},7,true,2},{{470,655,1010},{-.7f,.05f,.1f},11,true,3},{{-330,640,880},{.5f,0,.2f},10,true,4},
            {{-408,642,-449},{.4f,.05f,.3f},9,true,5},{{-144,626,22},{.5f,0,.2f},8,true,6},{{200,482,340},{-.3f,0,.1f},8.5f,true,7},{{309,461,154},{.3f,.03f,-.1f},7.5f,true,8},{{-70,396,-123},{.1f,0,-.2f},8,true,9},{{-256,383,-392},{-.2f,.02f,-.1f},6.5f,true,10},{{560,560,300},{-.5f,0,.1f},13,true,11}};
        // Moon jellies come in swarms.
        struct Swarm {V at,wide,go;int count;};
        for(const Swarm& s:{Swarm{{-90,700,1400},{120,26,130},{.5f,0,.1f},34},Swarm{{352,520,470},{70,40,90},{-.3f,0,-.2f},40},Swarm{{-190,400,-300},{50,60,90},{.1f,0,-.2f},26}}){RNG r{uint32_t(s.count*77)};
            for(int i=0;i<s.count;i++)v.push_back({s.at+V{r(-1,1)*s.wide.x,r(-1,1)*s.wide.y,r(-1,1)*s.wide.z},s.go*r(.6f,1.4f),r(1.6f,3.4f),false,uint32_t(100+v.size())});}
        return v;}();
    return ALL;}
// The bell of a small one closes oftener: every two to four seconds.
inline Jelly drifter(const Drift& d,float t){
    const float every=.9f+.95f*sqrtf(d.wide),phase=rnd(d.seed*13);Jelly j;j.beat=t/every+phase;j.wide=d.wide;j.mane=d.mane;j.seed=d.seed;j.seconds=t;
    const float up=.16f*d.wide,x=fract(j.beat);                                // it shoots up as it closes, and sinks again
    j.at=d.at+d.go*(t-90)+V{.9f*sinf(t*.11f+phase*9),up*(ss(.02f,.55f,x)-x)+1.4f*sinf(t*.07f+phase*20),.9f*cosf(t*.09f+phase*5)};
    j.axis=norm(V{.30f*sinf(phase*40+.05f*t)+d.go.x*.3f,1,.30f*cosf(phase*31+.04f*t)+d.go.z*.3f});return j;}

struct Body {V a,b;float r;V off(V p)const{const V d=b-a;return p-a-d*clamp(dot(p-a,d)/max(1e-6f,dot(d,d)));}};      // what is long and round, and the way from it to p
// Whom the others keep clear of: the shark, and the jellyfish that sting, down to where their threads are few.
inline Body length(V at,V go){const float l=build(BASKING).length;return{at-go*(.55f*l),at+go*(.45f*l),10};}
inline Body stings(const Drift& d,float t){const Jelly j=drifter(d,t);return{j.at-j.axis*(3*d.wide),j.at,1.3f*d.wide};}
struct Shoal {
    static constexpr float FROM=-.5f,TO=181;static constexpr int RATE=6,STEPS=2,KEYS=int((TO-FROM)*RATE)+1,WARM=12;   // it swims for so many seconds before the film begins
    static constexpr float CM=100,STROKE=64;static constexpr uint32_t MADE=0x53484f35;                                // change it with anything here that moves a fish
    struct Key {int16_t x,y,z;uint16_t beat;};                         // from where the school as a whole is
    static size_t fish(){size_t n=0;for(const auto& s:schools())n+=s.count;return n;}
    vector<Key> own;const Key* key=nullptr;vector<size_t> first;
    struct One {V at,go;float pace,beat;};
    static uint32_t made(){                                            // a changed way or a changed count makes it anew
        uint32_t h=MADE;for(const auto& s:schools()){const auto add=[&](float x){uint32_t u;memcpy(&u,&x,4);h=hash32(h^u);};add(s.count);add(s.room);add(s.wide.x);add(s.wide.y);add(s.wide.z);add(s.hunts);for(const auto& w:s.way){add(w.t);add(w.at.x);add(w.at.y);add(w.at.z);}}
        return h;}
    bool open(const std::string& path){
        const int f=::open(path.c_str(),O_RDONLY);if(f<0)return false;const size_t want=8+fish()*KEYS*sizeof(Key);uint32_t was=0;const off_t size=lseek(f,0,SEEK_END);
        if(size==off_t(want)&&pread(f,&was,4,0)==4&&was==made()){void* p=mmap(nullptr,want,PROT_READ,MAP_SHARED,f,0);if(p!=MAP_FAILED)key=(const Key*)((const char*)p+8);}
        ::close(f);return key;}
    explicit Shoal(const std::string& cache){
        first.assign(1,0);for(const auto& s:schools())first.push_back(first.back()+s.count);
        if(cache.empty()){swim();key=own.data();return;}
        const std::string path=cache+"/shoal.bin",part=path+"."+std::to_string(getpid());if(open(path))return;
        const int lock=::open((path+".lock").c_str(),O_CREAT|O_RDWR,0644);if(lock>=0)flock(lock,LOCK_EX);
        struct Done {int f;~Done(){if(f>=0)::close(f);}} done{lock};if(open(path))return;
        fprintf(stderr,"The fish, once: %s\n",path.c_str());swim();key=own.data();
        {std::ofstream f(part,std::ios::binary);const uint32_t head[2]={made(),0};f.write((const char*)head,8);f.write((const char*)own.data(),own.size()*sizeof(Key));if(!f)return;}
        std::error_code failed;std::filesystem::rename(part,path,failed);
    }
    // What stands in their way.
    static Scene walls(){Scene s;s.all.push_back(Instance::turned(town().city));s.all.push_back(Instance::turned(town().spire,World::SPIRE));sights().far(s.all,town());sights().stand(s.all);return s;}
    void swim(){
        const auto& all=schools();const Scene city=walls();const float dt=1.f/(RATE*STEPS);vector<One> begin(first.back());vector<V> wall(begin.size());own.resize(begin.size()*KEYS);const int TOTAL=(WARM*RATE+KEYS-1)*STEPS+1;
        for(size_t s=0;s<all.size();s++){
            const School& q=all[s];RNG r{uint32_t(7717+131*s)};V mid,go;q.track(FROM-WARM,mid,go);const V f=norm(V{go.x,0,go.z}+V{1e-4f,0,0}),a=cross(f,V{0,1,0});
            for(int i=0;i<q.count;i++){V b;do b={r(-1,1),r(-1,1),r(-1,1)};while(dot(b,b)>1);begin[first[s]+i]={mid+a*(b.x*q.wide.x)+V{0,b.y*q.wide.y,0}+f*(b.z*q.wide.z),norm(f+a*r(-.2f,.2f)),SWIMS[q.kind].cruise,r(0,20)};}}
        const size_t shark=first[all.size()-1];vector<One> passes(TOTAL);
        // The shark minds nobody, so it goes first. A school knows it, itself and those that hunt it: each can be worked out by itself.
        const auto run=[&](size_t who){
        vector<size_t> with{who};for(size_t o=0;o<all.size();o++)if(all[o].hunts==int(who))with.push_back(o);
        vector<One> now=begin,next=begin;
        for(int step=0;step<TOTAL;step++){
            const float t=FROM-WARM+step*dt;if(first[who]==shark)passes[step]=now[shark];else now[shark]=passes[step];
            if(const int k=step/STEPS-WARM*RATE;step%STEPS==0&&k>=0)for(size_t s:with){const V mid=all[s].at(t);for(size_t i=first[s];i<first[s+1];i++){
                const V d=(now[i].at-mid)*CM;const auto in=[](float x){return int16_t(std::clamp(lroundf(x),-32767L,32767L));};own[i*KEYS+k]={in(d.x),in(d.y),in(d.z),uint16_t(uint32_t(now[i].beat*STROKE))};}}
            for(size_t s:with){
                const School& q=all[s];const Swims& w=SWIMS[q.kind];const float len=build(q.kind).length,room=q.room*len,reach=1.35f*room;const size_t a0=first[s],n=q.count;
                V mid,go;q.track(t,mid,go);const float pace=clamp(sqrtf(dot(go,go)),.55f*w.cruise,1.7f*w.cruise);const V ahead=norm(go+V{1e-4f,0,0}),across=norm(cross(ahead,V{0,1,0}));
                V lo{1e9f,1e9f,1e9f},hi=lo*-1;for(size_t i=a0;i<a0+n;i++){const V p=now[i].at;lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};}
                vector<Body> shy;if(q.kind!=BASKING){const auto near=[&](Body b){const V m=(b.a+b.b)*.5f,c{clamp(m.x,lo.x,hi.x),clamp(m.y,lo.y,hi.y),clamp(m.z,lo.z,hi.z)};if(dot(m-c,m-c)<sq(90))shy.push_back(b);};near(length(now[shark].at,now[shark].go));for(const Drift& d:drifters())if(d.mane)near(stings(d,t));}
                // Who is near whom.
                const float cell=max(reach,cbrtf((hi.x-lo.x+1)*(hi.y-lo.y+1)*(hi.z-lo.z+1)/200000));const int X=int((hi.x-lo.x)/cell)+1,Y=int((hi.y-lo.y)/cell)+1,Z=int((hi.z-lo.z)/cell)+1;
                const auto in=[&](V p){return (int((p.y-lo.y)/cell)*Z+int((p.z-lo.z)/cell))*X+int((p.x-lo.x)/cell);};
                vector<int> start(size_t(X)*Y*Z+1),order(n);for(size_t i=0;i<n;i++)start[in(now[a0+i].at)+1]++;for(size_t i=1;i<start.size();i++)start[i]+=start[i-1];
                {auto at=start;for(size_t i=0;i<n;i++)order[at[in(now[a0+i].at)]++]=i;}
                for(size_t i=0;i<n;i++){
                    const One me=now[a0+i];const uint32_t h=hash32(uint32_t(a0+i)*7919+17);V apart,with,near_;float crowd=0,quick=0;
                    if(n>1&&q.kind!=BASKING){const int cx=int((me.at.x-lo.x)/cell),cy=int((me.at.y-lo.y)/cell),cz=int((me.at.z-lo.z)/cell);
                        for(int y=max(0,cy-1);y<=min(Y-1,cy+1);y++)for(int z=max(0,cz-1);z<=min(Z-1,cz+1);z++){const size_t row=(size_t(y)*Z+z)*X;
                            for(int k=start[row+max(0,cx-1)];k<start[row+min(X-1,cx+1)+1];k++){if(size_t(order[k])==i)continue;const One& o=now[a0+order[k]];const V d=o.at-me.at;const float l2=dot(d,d);if(l2>reach*reach)continue;
                                const float l=sqrtf(l2)+1e-3f;if(l<room)apart+=d*(-(1/l)*(1-l/room)*(1.2f-l/room));else near_+=d/l;with+=o.go;crowd++;quick+=o.pace;}}}
                    // A school is a ribbon that follows its own way, here wide, there narrow, and never lies still.
                    const float along=dot(me.at-mid,ahead);V line=mid,to;if(n>200){q.track(clamp(t+along/max(1.5f,sqrtf(dot(go,go))),t-26,t+26),line,to);line+=across*(.42f*q.wide.x*sinf(along*.024f-.17f*t+s))+V{0,.45f*q.wide.y*sinf(along*.031f+.21f*t+2*s),0};}
                    const float thick=n>200?.62f+.70f*field.n(along*.021f+7*s,t*.05f)+.35f*field.n(along*.06f-7*s,t*.09f):1;const V off=me.at-line;
                    const float x=dot(off,across)/(q.wide.x*max(.25f,thick)),z=along/q.wide.z,y=off.y/(q.wide.y*max(.25f,thick)),out=sqrtf(x*x+y*y+z*z);
                    const float a=t*(.35f+.3f*rnd(h))+TAU*rnd(h+1),b=t*(.22f+.2f*rnd(h+2))+TAU*rnd(h+3);float fast=mix(pace,w.cruise,.3f)*(.9f+.2f*rnd(h+4))*clamp(1-.45f*z,.6f,1.6f),fear=0;
                    V want=me.go*1.1f+apart*5.5f+V{.30f*sinf(a),.16f*sinf(b),.30f*cosf(a*.83f)};if(crowd>0){want+=norm(with+V{1e-5f,0,0})*(q.kind==HERRING||q.kind==SAITHE?1.5f:.25f)+near_*(.12f/crowd);fast=mix(fast,quick/crowd,.55f);}
                    V aim=mid;
                    if(q.hunts>=0){                                   // it goes round them, and every so often darts in
                        const float turn=9+5*rnd(h+5),at=fract(t/turn+rnd(h+6)),round=t*(.13f+.05f*rnd(h+7))*(h&1?1:-1)+TAU*rnd(h+8);const School& prey=all[q.hunts];
                        if(at<.24f){float best=1e9f;for(size_t k=first[q.hunts];k<first[q.hunts+1];k+=3){const V d=now[k].at-me.at;const float far=dot(d,d)-30*dot(d,me.go);if(far<best){best=far;aim=now[k].at+now[k].go*3;}}want+=norm(aim-me.at)*2.6f;fast=w.burst*(at<.05f?.5f:1.f);fear=.45f;}
                        else{const V to=mid+across*((prey.wide.x+17)*cosf(round))+ahead*((prey.wide.z+22)*sinf(round))+V{0,-9+14*sinf(round*1.7f),0};want+=norm(to-me.at)*1.5f;fast=w.cruise*1.35f;}
                    }else{want+=ahead*.55f;if(out>.7f)want+=norm(mix(line,mid,ss(.8f,1.3f,fabsf(z)))-me.at)*(q.kind==BASKING?1.6f:2.2f*ss(.7f,1.35f,out));}
                    if(q.kind==HERRING){
                        const auto flee=[&](V from,float far,float how){const V d=me.at-from;const float l=sqrtf(dot(d,d))+1e-3f;if(l<far){const float f=how*sq(1-l/far)*2.2f;want+=d*(3.2f*f/l);fear=max(fear,min(1.f,f));}};
                        for(size_t o=0;o<all.size();o++)if(all[o].hunts==int(s))for(size_t k=first[o];k<first[o+1];k++)flee(now[k].at+now[k].go*2,now[k].pace>14?24:14,now[k].pace>14?1.f:.5f);
                    }
                    for(const Body& b:shy){const V d=b.off(me.at);const float l=sqrtf(dot(d,d))+1e-3f,far=b.r+22;if(l<far){const float f=sq(1-max(0.f,l-b.r)/22);want+=d*(6*f/l);if(b.r==10)fear=max(fear,min(1.f,1.4f*f));}}
                    if((step+i)%3==0){                                 // what is before it, and over and under it
                        V& push=wall[a0+i];push={};if(me.at.y<560||q.kind!=HERRING){Hit c;c.t=9*len+10;if(q.kind==BASKING)c.t=130;const float far=c.t;if(city.nearest(me.at,me.go,c)){const auto& I=city.all[c.inst];const auto& f=I.mesh->face[c.tri];V m=norm(I.out(cross(f.e,f.f)));if(dot(m,me.go)>0)m=m*-1;push=(m+cross(V{0,1,0},m)*(h&2?.4f:-.4f))*(4.5f*sq(1-c.t/far)+.6f);}}}
                    want+=wall[a0+i];
                    fast=mix(fast,w.burst,fear*(q.hunts<0));want=norm(want+V{1e-5f,0,0});const float steep=w.climb*(1+1.4f*fear),flat=sqrtf(sq(want.x)+sq(want.z))+1e-4f;if(fabsf(want.y)>steep){const float s=sqrtf(1-steep*steep)/flat;want={want.x*s,want.y>0?steep:-steep,want.z*s};}
                    // It can turn only so fast.
                    const float most=w.turn*(1+4*fear)*dt,c=clamp(dot(want,me.go),-1.f,1.f),angle=acosf(c);One& o=next[a0+i];
                    if(angle>most){V side=want-me.go*c;if(dot(side,side)<1e-6f)side=cross(me.go,V{0,1,0});o.go=norm(me.go*cosf(most)+norm(side)*sinf(most));}else o.go=want;
                    o.pace=me.pace+(fast-me.pace)*min(1.f,dt*(fast>me.pace?1.6f+7*fear:.9f));o.at=me.at+o.go*(o.pace*dt);
                    for(const Body& b:shy){const V d=b.off(o.at);const float l=sqrtf(dot(d,d))+1e-3f;if(l<b.r)o.at+=d*(min(b.r-l,max(0.f,1.1f*w.burst-o.pace)*dt)/l);}
                    o.beat=me.beat+o.pace*dt/(.66f*len);                // a stroke of the tail takes a fish two thirds of its length
                }}
            now.swap(next);
        }};
        run(all.size()-1);
        #pragma omp parallel for schedule(dynamic,1)
        for(size_t s=0;s<all.size()-1;s++)if(all[s].hunts<0)run(s);
    }
    struct Seen {V at,go;float beat,pace,turn;};
    Seen at(int s,int i,float t)const{
        const float x=clamp((t-FROM)*RATE,1,KEYS-3);const int k=int(x);const float u=x-k,u2=u*u,u3=u2*u;const Key* q=key+(first[s]+i)*KEYS+k-1;const School& own=schools()[s];V p[4];
        for(int j=0;j<4;j++)p[j]=own.at(FROM+float(k-1+j)/RATE)+V{float(q[j].x),float(q[j].y),float(q[j].z)}*(1/CM);
        const V a=(p[2]-p[0])*.5f,b=(p[3]-p[1])*.5f;Seen o;o.at=p[1]*(2*u3-3*u2+1)+a*(u3-2*u2+u)+p[2]*(3*u2-2*u3)+b*(u3-u2);
        const V v=a*(1-u)+b*u;o.pace=sqrtf(dot(v,v))*RATE;o.go=o.pace>1e-3f?v*(RATE/o.pace):V{0,0,-1};
        o.beat=(q[1].beat+uint16_t(q[2].beat-q[1].beat)*u)/STROKE;                      // it counts round and round
        const V m=norm(a+V{1e-6f,0,0}),n=norm(b+V{1e-6f,0,0});o.turn=(m.z*n.x-m.x*n.z)*RATE;return o;                                       // radians a second, to its left
    }
};
inline const Shoal& shoal(const std::string& cache){static const Shoal s(cache);return s;}
}
