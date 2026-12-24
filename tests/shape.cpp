#include "bottle.h"
#include <cassert>
#include <cstdio>
// The phone's frame and its light. The frame is the film's own with a strip more above and
// below, and what is to be read there keeps clear of what the phone's screen hides.
constexpr int LAST=Cut::marks[7];
static void frame(){
    struct Size {int w,h;};
    Canvas::pixel=false;
    for(Size q:{Size{1920,816},{2560,1088},{480,204}}){const Canvas a(q.w);assert(a.h==q.h&&a.upper==0&&a.lower==HEIGHT&&a.row(100)==100*a.s);}
    Canvas::pixel=true;
    for(Size q:{Size{4848,2160},{3636,1620},{2424,1080},{1212,540},{808,360},{404,180}}){
        const Canvas a(q.w);assert(a.h==q.h&&fabsf(a.upper+19.72f)<.3f*a.px+.01f&&fabsf(a.lower-a.upper-a.h*a.px)<1e-3f&&fabsf(a.upper+a.lower-HEIGHT)<1e-3f);
        assert(fabsf(a.row(a.upper))<1e-3f&&fabsf(a.row(a.lower)-a.h)<2e-2f);
    }
    // Whatever is drawn by way of the canvas lands in the same place. At 480 the phone has five rows more at either end.
    auto draw=[](bool phone){
        Canvas::pixel=phone;Canvas a(480);
        a.box(0,a.upper,WIDTH,a.lower,[](V& p,float x,float y){p=V{x,y,x+y}*1e-3f;});
        a.line({300,20},{900,790},9,{1,.5f,.2f});a.disc({1200,400},90,60,{0,1,1});a.poly({{1400,-60},{1800,300},{1500,900}},{1,0,1});a.glow({700,60},200,120,{2,1,1});
        return a;};
    const Canvas film=draw(false),phone=draw(true);Pyramid a,b;a.build(film.img,film.w,film.h,film.s,2);b.build(phone.img,phone.w,phone.h,phone.s,2,phone.upper);
    float most=0;auto off=[&](V p,V q){most=max({most,fabsf(p.x-q.x),fabsf(p.y-q.y),fabsf(p.z-q.z)});};
    for(int j=0;j<film.h;j++)for(int i=0;i<film.w;i++)off(film.img[size_t(j)*film.w+i],phone.img[size_t(j+5)*film.w+i]);
    for(float x=30;x<WIDTH-30;x+=37)for(float y=30;y<HEIGHT-30;y+=23){off(film.sample(x,y),phone.sample(x,y));off(a.tap(0,x,y),b.tap(0,x,y));}
    printf("In the shared middle the two shapes differ by at most %.5f.\n",most);
    assert(most<2e-3f);
    Canvas::pixel=false;
}
// In units of the film: corners rounded by up to 130 of the screen's 2424 pixels, and the camera
// in the middle of a short side, up to 140 pixels in. The phone may be held either way round.
static bool hidden(P q){
    const float x=min(q.x,WIDTH-q.x),y=min(q.y+19.72f,HEIGHT+19.72f-q.y),R=103;
    if(x<0||y<0)return false;                                                           // out of the picture
    return(x<111&&fabsf(q.y-HEIGHT*.5f)<36)||(x<R&&y<R&&len(P{R-x,R-y})>R);
}
static void clear(){
    assert(hidden({5,408})&&hidden({1900,-10})&&hidden({10,830})&&!hidden({960,408})&&!hidden({60,300}));
    int seen=0,bad=0;
    auto look=[&](const char* what,int f,P p){
        if(p.x<0||p.x>WIDTH||p.y<-19.72f||p.y>HEIGHT+19.72f)return;
        seen++;if(hidden(p)&&bad++<20)printf("Clock frame %d: %s at %.0f,%.0f is hidden.\n",f,what,p.x,p.y);};
    // All that shines as letters do: neon, the pale and amber names, the depth plates, the words on the arches.
    // The one green name is far off on the right, and green lamps on the left are no letters.
    auto names=[&](int f,const Instance& i,auto project){
        for(size_t k=0;k<i.mesh->face.size();k++){
            const Mesh::Skin& s=i.mesh->skin[k];const bool mint=s.mat==GLOW&&s.id==Landmarks::MINT;
            if(!(s.mat==NEON||s.mat==GAUGE||(s.mat==ARCH&&s.id<Entrance::ARCHES)||mint||(s.mat==GLOW&&(s.id==Landmarks::PALE||s.id==Landmarks::AMBER))))continue;
            const P p=project(i.grown(i.mesh->face[k].a)+i.at);if(!mint||p.x>WIDTH/2)look("a letter",f,p);
        }};
    const Sign& S=sign();typedef Hoist H;
    for(int f=GAPS[1]+SKIPPED;f<LAST;f+=12){
        const Cut c(f);const View v=c.view();
        Scene city;city.all.push_back(Instance::turned(town().city));sights().put(city.all,c.t);
        for(const Instance& i:city.all)names(f,i,[&](V p){return c.town.project(p);});
        for(const Mesh* m:{&sights().gauge,&sights().mouth})names(f,Instance::turned(*m),[&](V p){return v.project(p);});
        look("the lamp",f,c.lamp);look("the bathysphere",f,v.project(Dive(c.t).at));
        if(c.late>=H::FROM)for(const Sign::Glyph& g:S.glyph)for(float x:{g.lo.x,g.hi.x})for(float y:{-80.f,80.f})
            look("the title",f,{H::X+x*H::K,c.horizon+(H::EYE-y-H::lift(c.late))*H::K});
    }
    for(int f=LAST;f<COUNT;f+=48){
        const Cut c(f);const View v=c.view();Plate plate(f,160,"build/cache");const Bottle b(plate);
        for(const Instance& i:b.streets.all)names(f,i,[&](V p){return v.project(p*b.KC+b.C);});
        for(const Instance& i:b.coast.all)if(i.mesh==&sights().gauge||i.mesh==&sights().mouth)names(f,i,[&](V p){return v.project(p*b.KT+b.T);});
        for(const Sign::Glyph& g:S.glyph)for(float x:{g.lo.x,g.hi.x})for(float y:{-80.f,80.f})look("the title",f,v.project(c.pull.sign+V{x,y+H::lift(c.late)-H::LOW*c.pull.hung,0}*c.pull.KS));
        look("the lamp",f,c.lamp);
        for(float x:{-1.5f,0.f,1.5f})for(float y:{-.8f,.8f})look("the badge",f,v.project({x,Flask::BAND+y,Flask::NECK}));
    }
    for(int f=0;f<Cut::marks[2];f+=6)look("the lamp",f,Cut(f).lamp);
    for(int first:{Cut::marks[2],GAPS[0]+SKIPPED})for(int f=first;f<(first==Cut::marks[2]?GAPS[0]:GAPS[1]);f+=12){Plate p(f,160,"build/cache");Rorqual a(p,p.c.whales[0]);a.run();look("her eye",f,a.orbit);}
    printf("Of %d points to be read or looked at, %d are hidden by the corners or the camera.\n",seen,bad);
    assert(seen>100000&&!bad);
}
// The phone's lights are brighter, and the dark round them stays as it is.
static void light(){
    assert(gain.glow==1&&gain.metal==1&&gain.spark==1);
    for(float g:{PHONE.glow,PHONE.metal,PHONE.spark})assert(g>=1.15f&&g<=1.5f);
    auto tones=[](int f){
        Plate p(f,480,"build/cache");if(p.c.shot==6)p.split();else p.scene();
        vector<float> v;for(const V& q:p.img)v.push_back(luma(q));std::sort(v.begin(),v.end());return v;};
    for(int f:{40,1420,1534}){                                       // the lamp on the water; the city; the city under the sign
        const vector<float> a=tones(f);gain=PHONE;const vector<float> b=tones(f);gain=Gain{};
        const size_t n=a.size();auto part=[&](const vector<float>& v,float from,float to){double s=0;for(size_t k=size_t(from*n);k<size_t(to*n);k++)s+=v[k];return s;};
        const double high=part(b,.99f,1)/part(a,.99f,1),low=part(b,0,.25f)/part(a,0,.25f);
        printf("Clock frame %d: the brightest hundredth gains %.0f%%, the darkest quarter %.0f%%.\n",f,100*(high-1),100*(low-1));
        assert(high>1.03&&high<1.5&&high>low);
    }
}
// Name one or more of the checks to run only those.
int main(int argc,char** argv){
    setvbuf(stdout,nullptr,_IOLBF,0);
    world();town();kept();sights();sign();cloud.data=readData<V>("build/cache/sky.bin",Cloud::W*Cloud::H);
    const struct {const char* name;void (*run)();} all[]={{"frame",frame},{"clear",clear},{"light",light}};
    for(const auto& q:all){bool on=argc<2;for(int i=1;i<argc;i++)on|=!strcmp(argv[i],q.name);if(on)q.run();}
    puts("The phone sees all of it, and a little more.");
    return 0;
}
