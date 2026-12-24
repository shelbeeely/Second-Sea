#include "bottle.h"
#include <cassert>
#include <cmath>
// Any moment in time. The film has 24 pictures a second and may be asked for 60 or 120,
// or for several moments while the shutter is open. What is baked is read between its
// pictures, and everything else follows its clock.
static const std::string CACHE="build/cache";
static float far(V a,V b){return sqrtf(dot(a-b,a-b));}
// The pictures at every rate meet the 24 where they fall together, and no shutter,
// however long it is open, reaches the next picture of the clock or another shot.
static void clocks(){
    for(int rate:{24,60,120})for(int n=0;n<FRAMES*rate/FPS;n++){
        const Moment a=Moment::of(n,rate),z=Moment::of(n,rate,.999f);
        assert(a.frame==onClock(n*FPS/rate)&&a.part>=0&&z.part<1&&z.frame==a.frame&&z.part>a.part);
        assert(fabsf((z.part-a.part)*rate/FPS-.4995f)<1e-4f);                 // half a picture, at any rate
        if(n*FPS%rate==0)assert(a.part==0&&Cut(a).t==Cut(a.frame).t&&Cut(a).seed==a.frame);
        assert(Cut(a).shot==Cut(z).shot);
    }
    for(int k=0;k<FRAMES/2;k++)assert(Moment::of(5*k,60).frame==Moment::of(2*k).frame&&Moment::of(5*k,60).part==0);
    // Two moments never share the pattern of their noise.
    for(int f:{60,900})for(int k=1;k<20;k++)assert(Cut({f,k*.05f}).seed!=Cut({f,(k-1)*.05f}).seed&&Cut({f,k*.05f}).seed!=f+1);
}
// The weights: they add up, meet the pictures exactly, follow a curve, and stay in their run.
static void weights(){
    for(auto run:Ocean::BAKED)for(int f:{run[0],run[0]+1,run[0]+40,run[1]-3,run[1]-2,run[1]-1})for(int i=0;i<10;i++){
        const Near n({f,i*.1f},run[0],run[1]);float sum=0,x1=0,x2=0;const float at=f+i*.1f-n.first;
        assert(n.first>=run[0]&&n.first+3<run[1]);
        for(int k=0;k<4;k++){sum+=n.w[k];x1+=n.w[k]*k;x2+=n.w[k]*k*k;if(!i)assert(fabsf(n.w[k]-(n.first+k==f))<1e-5f);}
        assert(fabsf(sum-1)<1e-5f&&fabsf(x1-at)<1e-4f&&fabsf(x2-at*at)<1e-3f);
    }
}
// Leave every other picture of the sea out and draw it from those around it. It has to be a
// good deal nearer to the one that was baked than their plain mean is, also where a run ends.
static void sea(){
    auto off=[](const vector<V>& a,const vector<V>& b,bool slope){double s=0;for(size_t i=0;i<a.size();i++)s+=slope?sq(a[i].x-b[i].x)+sq(a[i].y-b[i].y):sq(a[i].z-b[i].z);return sqrt(s/a.size());};
    for(auto run:Ocean::BAKED){
        const int half=(run[1]-run[0])/2;
        for(int i:{0,1,half/2,half-2,half-1}){
            const Near n({i,.5f},0,half);const int last=min(i,half-2);        // at the very end there is only what came before
            auto read=[&](int f){return Ocean::at(run[0]+f,CACHE);};
            const vector<V> near[4]={read(2*n.first),read(2*n.first+2),read(2*n.first+4),read(2*n.first+6)};
            const vector<V> made=Ocean::blend(near,n.w),baked=read(2*i+1),a=read(2*last),b=read(2*last+2);
            vector<V> line(baked.size());const float x=i-last+.5f;for(size_t k=0;k<line.size();k++)line[k]=a[k]*(1-x)+b[k]*x;
            const double h=off(made,baked,false),hl=off(line,baked,false),s=off(made,baked,true),sl=off(line,baked,true);
            printf("Sea frame %d, left out: height off by %.5f, a straight line by %.5f; slopes by %.5f and %.5f.\n",run[0]+2*i+1,h,hl,s,sl);
            assert(h<.6*hl&&s<.7*sl);
        }
        // Between two whole frames it runs on: no step at either.
        for(int f:{run[0]+30,run[1]-2}){
            const vector<V> a=Ocean::at({f,.98f},CACHE),b=Ocean::at(f+1,CACHE),c=f+2<run[1]?Ocean::at({f+1,.02f},CACHE):Ocean::at({f,.96f},CACHE);
            assert(off(a,b,false)<1.3*off(b,c,false)+1e-5&&off(a,b,true)<1.3*off(b,c,true)+1e-5);
        }
    }
}
// Drops keep to their own paths: from where one is to where the same one is next.
static void rain(){
    using Drops=vector<Plate::Drop>;
    auto read=[](int n){char name[16];snprintf(name,sizeof name,"/rain%03d.bin",n);return readData<Plate::Drop>(CACHE+name);};
    for(int n:{3,120,286}){
        const Drops a=read(n),b=read(n+1);
        const Drops start=Plate::fall(a,b,0),mid=Plate::fall(a,b,.5f),late=Plate::fall(a,b,.52f),end=Plate::fall(a,b,1);
        for(size_t i=0;i<a.size();i++)assert(far(start[i].pos,a[i].pos)<1e-5f&&start[i].radius==a[i].radius);
        // Each drop of the next picture is there when it comes, and few that are not in it.
        size_t j=0,met=0;for(const auto& q:b)for(size_t k=j;k<end.size();k++)if(end[k].radius==q.radius&&far(end[k].pos,q.pos)<1e-4f){met++;j=k+1;break;}
        printf("Rain %d: %zu drops, %zu in the next picture, %zu met and %zu gone.\n",n,a.size(),b.size(),met,end.size()-met);
        assert(met==b.size()&&end.size()-met<400);
        // None jumps to another's place: it goes as fast as it says.
        size_t both=min(mid.size(),late.size());assert(both>=a.size());
        for(size_t i=0;i<a.size();i++){const V went=(late[i].pos-mid[i].pos)*(1/(.02f*.04f));assert(far(went,mid[i].vel)<.06f*far(mid[i].vel,{})+.1f);}
    }
}
// All that is steered by the clock goes on as evenly between the 24 as from one to the next.
static void clockwork(){
    auto state=[](const Cut& c){
        vector<float> v={c.lamp.x,c.lamp.y,c.horizon,c.size*100,c.line,c.skyX,c.skyY,c.moon.y,100*c.yaw,100*c.turn,100*c.city,100*c.glow,100*c.cover,c.town.eye.x,c.town.eye.y,c.town.eye.z};
        if(c.shot==7)v.insert(v.end(),{100*c.pull.eye.x,100*c.pull.eye.y,100*c.pull.eye.z,c.pull.F,100*c.pull.still});
        for(const Whale& w:c.whales)v.insert(v.end(),{w.nose.x,w.nose.y,w.length,100*w.pitch,100*w.phase,100*w.roll,100*w.yaw,100*w.gone});
        return v;};
    for(int rate:{60,120}){
        vector<vector<float>> v;vector<int> shot;
        for(int n=0;n<FRAMES*rate/FPS;n++){const Cut c(Moment::of(n,rate));v.push_back(state(c));shot.push_back(c.shot);}
        for(size_t n=2;n+3<v.size();n++){
            if(shot[n-2]!=shot[n+3])continue;
            for(size_t k=0;k<v[n].size();k++){
                auto step=[&](size_t i){return fabsf(v[i+1][k]-v[i][k]);};
                const float most=max({step(n-2),step(n-1),step(n+1),step(n+2)}),tiny=1e-5f*fabsf(v[n][k]);
                if(step(n)>1.6f*most+.03f+tiny){printf("At %d a second, picture %zu, value %zu: a step of %f beside one of %f\n",rate,n,k,step(n),most);assert(false);}
            }
        }
    }
}
// While the lens rests, the flat picture serves every moment too, at any rate and with an open
// shutter: what comes out is what drawing all of it again would have made.
static void rests(){
    struct Way {Moment at;int many,turn;};
    for(const Way& q:{Way{Moment::of(1390*5/2+1,60),1,0},Way{Moment::of(1490*5+3,120),1,0},Way{Moment::of(1490,24,.5f),2,1}}){
        vector<V> img[2];
        for(int k=0;k<2;k++){
            Bottle::flat=!k;Plate p(q.at,240,CACHE);assert(p.c.pull.rest);p.many=q.many;p.turn=q.turn;if(q.many>1)p.lasts=.5f/(24*q.many);p.bottle();img[k]=p.img;}
        Bottle::flat=true;
        size_t other=0;double sum=0,off=0;for(size_t i=0;i<img[0].size();i++){const V d=img[0][i]-img[1][i];other+=d.x!=0||d.y!=0||d.z!=0;off+=fabsf(luma(d));sum+=luma(img[1][i]);}
        printf("At rest, %d moments: %zu pixels differ from drawing it all, by %.5f of the light.\n",q.many,other,off/sum);
        if(q.many==1)assert(!other);else assert(off<.01*sum);     // a moment of several has fewer rays of its own, the flat picture all of them
    }
}
int main(int argc,char** argv){
    setvbuf(stdout,nullptr,_IOLBF,0);
    world();town();sign();cloud.data=readData<V>("build/cache/sky.bin",Cloud::W*Cloud::H);
    const struct {const char* name;void (*run)();} all[]={{"clocks",clocks},{"weights",weights},{"sea",sea},{"rain",rain},{"clockwork",clockwork},{"rests",rests}};
    for(const auto& q:all){bool on=argc<2;for(int i=1;i<argc;i++)on|=!strcmp(argv[i],q.name);if(on)q.run();}
    puts("Any moment can be drawn, and the ones between belong where they are.");
    return 0;
}
